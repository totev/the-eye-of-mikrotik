#include "api_codec.h"
#include "mikrotik_api.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "esp_log.h"
#include "esp_tls.h"
#include "tls_policy.h"

static const char *TAG = "router_dash_api";

#define WORD_MAX_LEN 128
#define SENTENCE_MAX_WORDS 16

typedef struct {
  esp_tls_t *tls;
  uint8_t buf[512];
  size_t buf_len;
  size_t buf_pos;
} api_conn_t;

static esp_err_t api_read_exact(api_conn_t *conn, uint8_t *dst, size_t len) {
  while (len > 0) {
    if (conn->buf_pos >= conn->buf_len) {
      int got = esp_tls_conn_read(conn->tls, conn->buf, sizeof(conn->buf));
      if (got <= 0) {
        return ESP_FAIL; /* timeout or disconnect */
      }
      conn->buf_len = (size_t)got;
      conn->buf_pos = 0;
    }
    size_t avail = conn->buf_len - conn->buf_pos;
    size_t take = avail < len ? avail : len;
    memcpy(dst, conn->buf + conn->buf_pos, take);
    conn->buf_pos += take;
    dst += take;
    len -= take;
  }
  return ESP_OK;
}

/* Read one length-prefixed word. Returns ESP_OK, ESP_FAIL on disconnect,
 * or ESP_ERR_INVALID_SIZE if the word exceeds WORD_MAX_LEN. */
static esp_err_t api_read_word(api_conn_t *conn, char *dst, size_t dst_size) {
  uint8_t first;
  esp_err_t err = api_read_exact(conn, &first, 1);
  if (err != ESP_OK) {
    return err;
  }
  if (first == 0) {
    dst[0] = '\0';
    return ESP_OK; /* zero-length word: sentence terminator */
  }

  size_t len = 0;
  uint8_t extra[4] = {0};
  size_t extra_len = 0;
  if (first < 0x80) {
    extra_len = 0;
  } else if ((first & 0xC0) == 0x80) {
    extra_len = 1;
  } else if ((first & 0xE0) == 0xC0) {
    extra_len = 2;
  } else if ((first & 0xF0) == 0xE0) {
    extra_len = 3;
  } else if (first == 0xF0) {
    extra_len = 4;
  } else {
    ESP_LOGE(TAG, "unknown control byte 0x%02x", first);
    return ESP_FAIL;
  }
  if (extra_len > 0) {
    esp_err_t read_err = api_read_exact(conn, extra, extra_len);
    if (read_err != ESP_OK) {
      return read_err;
    }
  }
  if (!api_decode_length(first, extra, extra_len, &len)) {
    ESP_LOGE(TAG, "invalid length prefix 0x%02x", first);
    return ESP_FAIL;
  }

  if (len >= dst_size) {
    return ESP_ERR_INVALID_SIZE;
  }
  err = api_read_exact(conn, (uint8_t *)dst, len);
  if (err != ESP_OK) {
    return err;
  }
  dst[len] = '\0';
  return ESP_OK;
}

/* Read one full sentence (words up to the zero-length terminator). */
static esp_err_t api_read_sentence(api_conn_t *conn, char words[][WORD_MAX_LEN],
                                   uint8_t *word_count) {
  *word_count = 0;
  while (*word_count < SENTENCE_MAX_WORDS) {
    esp_err_t err = api_read_word(conn, words[*word_count], WORD_MAX_LEN);
    if (err != ESP_OK) {
      return err;
    }
    if (words[*word_count][0] == '\0') {
      return ESP_OK;
    }
    (*word_count)++;
  }
  ESP_LOGE(TAG, "sentence exceeds %d words", SENTENCE_MAX_WORDS);
  return ESP_ERR_INVALID_SIZE;
}

static esp_err_t api_write_all(api_conn_t *conn, const uint8_t *data, size_t len) {
  while (len > 0) {
    int sent = esp_tls_conn_write(conn->tls, (const char *)data, (int)len);
    if (sent <= 0) {
      return ESP_FAIL;
    }
    data += sent;
    len -= (size_t)sent;
  }
  return ESP_OK;
}

/* Send one sentence: words followed by a zero-length terminator. */
static esp_err_t api_send_sentence(api_conn_t *conn, const char *words[], size_t count) {
  uint8_t frame[512];
  size_t pos = 0;
  for (size_t i = 0; i < count; i++) {
    size_t written = api_encode_word(frame + pos, sizeof(frame) - pos, words[i]);
    if (written == 0) {
      return ESP_ERR_INVALID_SIZE;
    }
    pos += written;
  }
  frame[pos++] = 0;
  return api_write_all(conn, frame, pos);
}

static esp_err_t api_open(const router_dash_mikrotik_api_config_t *config, api_conn_t *conn) {
  extern const uint8_t _binary_embedded_ca_pem_start[];
  extern const uint8_t _binary_embedded_ca_pem_end[];
  size_t ca_bytes = (size_t)(_binary_embedded_ca_pem_end - _binary_embedded_ca_pem_start);
  router_dash_tls_mode_t mode = router_dash_tls_policy_decide(
      config->port, config->tls_insecure, config->allow_insecure_tls, config->allow_plaintext,
      _binary_embedded_ca_pem_start, ca_bytes);
  if (mode == ROUTER_DASH_TLS_REJECT) {
    ESP_LOGE(TAG,
             "API connection rejected by TLS policy (port=%d, insecure=%d); "
             "no fallback",
             (int)config->port, config->tls_insecure);
    return ESP_ERR_INVALID_STATE;
  }
  esp_tls_cfg_t tls_cfg = {0};
  tls_cfg.timeout_ms = config->timeout_ms;
  if (mode == ROUTER_DASH_TLS_PLAIN) {
    tls_cfg.is_plain_tcp = true;
    ESP_LOGW(TAG, "Plaintext API enabled by explicit opt-in (credentials in clear text)");
  } else if (mode == ROUTER_DASH_TLS_INSECURE) {
    tls_cfg.skip_common_name = true;
    ESP_LOGW(TAG, "API-SSL certificate verification disabled by explicit opt-in");
  } else {
    tls_cfg.cacert_buf = _binary_embedded_ca_pem_start;
    tls_cfg.cacert_bytes = ca_bytes;
    tls_cfg.common_name = config->host;
    tls_cfg.skip_common_name = false;
  }

  esp_tls_t *tls = esp_tls_init();
  if (tls == NULL) {
    ESP_LOGE(TAG, "esp_tls_init failed");
    return ESP_FAIL;
  }
  int ret =
      esp_tls_conn_new_sync(config->host, (int)strlen(config->host), config->port, &tls_cfg, tls);
  if (ret <= 0) {
    ESP_LOGE(TAG, "connect to port %d failed (ret=%d)", (int)config->port, ret);
    esp_tls_conn_destroy(tls);
    return ESP_FAIL;
  }
  conn->tls = tls;
  conn->buf_len = 0;
  conn->buf_pos = 0;
  return ESP_OK;
}

/* Match an attribute word "=name=value" and return a pointer to value. */
static const char *attr_value(const char *word, const char *name) {
  size_t nlen = strlen(name);
  if (word[0] == '=' && strncmp(word + 1, name, nlen) == 0 && word[1 + nlen] == '=') {
    return word + 2 + nlen;
  }
  return NULL;
}

static esp_err_t api_login(api_conn_t *conn, const router_dash_mikrotik_api_config_t *config) {
  char name_word[WORD_MAX_LEN];
  char pass_word[WORD_MAX_LEN];
  snprintf(name_word, sizeof(name_word), "=name=%s", config->username);
  snprintf(pass_word, sizeof(pass_word), "=password=%s", config->password);
  const char *words[] = {"/login", name_word, pass_word};
  esp_err_t err = api_send_sentence(conn, words, 3);
  if (err != ESP_OK) {
    return err;
  }

  char reply[SENTENCE_MAX_WORDS][WORD_MAX_LEN];
  uint8_t count = 0;
  err = api_read_sentence(conn, reply, &count);
  if (err != ESP_OK) {
    return err;
  }
  if (count > 0 && strcmp(reply[0], "!done") == 0) {
    return ESP_OK;
  }
  if (count > 0 && strcmp(reply[0], "!trap") == 0) {
    const char *msg = NULL;
    for (uint8_t i = 1; i < count; i++) {
      msg = attr_value(reply[i], "message");
      if (msg != NULL) {
        break;
      }
    }
    (void)msg;
    ESP_LOGE(TAG, "login failed");
    return ESP_FAIL;
  }
  ESP_LOGE(TAG, "unexpected login reply: %s", count > 0 ? reply[0] : "<empty>");
  return ESP_FAIL;
}

static bool parse_sample(char words[][WORD_MAX_LEN], uint8_t count, mikrotik_traffic_t *traffic) {
  const char *rx = NULL;
  const char *tx = NULL;
  for (uint8_t i = 1; i < count; i++) {
    const char *v = attr_value(words[i], "rx-bits-per-second");
    if (v != NULL) {
      rx = v;
    }
    v = attr_value(words[i], "tx-bits-per-second");
    if (v != NULL) {
      tx = v;
    }
  }
  if (rx == NULL || tx == NULL) {
    return false;
  }
  traffic->rx_bits_per_second = strtoull(rx, NULL, 10);
  traffic->tx_bits_per_second = strtoull(tx, NULL, 10);
  traffic->timestamp = time(NULL);
  return true;
}

esp_err_t router_dash_mikrotik_api_stream(const router_dash_mikrotik_api_config_t *config,
                                          router_dash_mikrotik_api_sample_cb cb, void *user_data) {
  if (config == NULL || cb == NULL || config->host[0] == '\0' || config->username[0] == '\0' ||
      config->interface_name[0] == '\0') {
    return ESP_ERR_INVALID_ARG;
  }

  api_conn_t conn = {0};
  esp_err_t err = api_open(config, &conn);
  if (err != ESP_OK) {
    return err;
  }

  err = api_login(&conn, config);
  if (err != ESP_OK) {
    goto out;
  }
  ESP_LOGI(TAG, "API login ok");

  {
    char iface_word[WORD_MAX_LEN];
    snprintf(iface_word, sizeof(iface_word), "=interface=%s", config->interface_name);
    const char *words[] = {"/interface/monitor-traffic", iface_word};
    err = api_send_sentence(&conn, words, 2);
    if (err != ESP_OK) {
      goto out;
    }
  }

  char reply[SENTENCE_MAX_WORDS][WORD_MAX_LEN];
  while (1) {
    uint8_t count = 0;
    err = api_read_sentence(&conn, reply, &count);
    if (err != ESP_OK) {
      ESP_LOGW(TAG, "stream read failed (%s)", esp_err_to_name(err));
      break;
    }
    if (count == 0) {
      continue;
    }
    if (strcmp(reply[0], "!re") == 0) {
      mikrotik_traffic_t traffic = {0};
      if (parse_sample(reply, count, &traffic)) {
        cb(&traffic, user_data);
      }
    } else if (strcmp(reply[0], "!trap") == 0) {
      const char *msg = NULL;
      for (uint8_t i = 1; i < count; i++) {
        msg = attr_value(reply[i], "message");
        if (msg != NULL) {
          break;
        }
      }
      (void)msg;
      ESP_LOGE(TAG, "monitor-traffic trap");
      err = ESP_FAIL;
      break;
    } else if (strcmp(reply[0], "!fatal") == 0) {
      ESP_LOGE(TAG, "router sent !fatal, closing stream");
      err = ESP_FAIL;
      break;
    }
    /* !done is not expected here: the stream runs until cancelled. */
  }

out:
  if (conn.tls != NULL) {
    esp_tls_conn_destroy(conn.tls);
  }
  return err;
}
