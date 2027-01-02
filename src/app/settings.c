#include "settings.h"

#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "hardware_config.h"
#include "nvs_flash.h"
#include "nvs.h"

static const char *TAG = "router_dash_settings";

#define SETTINGS_NAMESPACE "router_dash"
#define SETTINGS_VERSION 2U

/* Versioned key layout: bump SETTINGS_VERSION whenever a key is added,
 * removed, or changes meaning, so stale NVS data is re-seeded. */
static const char KEY_VERSION[] = "ver";
static const char KEY_SSID[] = "ssid";
static const char KEY_WIFI_PASSWORD[] = "wifi_pass";
static const char KEY_MIKROTIK_HOST[] = "mt_host";
static const char KEY_MIKROTIK_USERNAME[] = "mt_user";
static const char KEY_MIKROTIK_PASSWORD[] = "mt_pass";
static const char KEY_MIKROTIK_INTERFACE[] = "mt_iface";
static const char KEY_TLS_INSECURE[] = "tls_insec";
static const char KEY_ALLOW_INSECURE[] = "allow_insec";
static const char KEY_ALLOW_PLAINTEXT[] = "allow_plain";
static const char KEY_API_PORT[] = "api_port";
static const char KEY_TIMEOUT_MS[] = "timeout_ms";

/* Compile-time gates always win over persisted flags. */
static void settings_apply_compile_time_gates(router_dash_settings_t *settings) {
  if (!ROUTER_DASH_MIKROTIK_ALLOW_INSECURE_TLS) {
    settings->allow_insecure_tls = false;
    settings->tls_insecure = false;
  }
  if (!ROUTER_DASH_MIKROTIK_ALLOW_PLAINTEXT) {
    settings->allow_plaintext = false;
  }
}

static void copy_str(char *dst, size_t dst_size, const char *src) {
  snprintf(dst, dst_size, "%s", src != NULL ? src : "");
}

static void settings_seed_from_kconfig(router_dash_settings_t *settings) {
  memset(settings, 0, sizeof(*settings));
  copy_str(settings->ssid, sizeof(settings->ssid), ROUTER_DASH_WIFI_SSID);
  copy_str(settings->wifi_password, sizeof(settings->wifi_password), ROUTER_DASH_WIFI_PASSWORD);
  copy_str(settings->mikrotik_host, sizeof(settings->mikrotik_host), ROUTER_DASH_MIKROTIK_HOST);
  copy_str(settings->mikrotik_username, sizeof(settings->mikrotik_username),
           ROUTER_DASH_MIKROTIK_USERNAME);
  copy_str(settings->mikrotik_password, sizeof(settings->mikrotik_password),
           ROUTER_DASH_MIKROTIK_PASSWORD);
  copy_str(settings->mikrotik_interface, sizeof(settings->mikrotik_interface),
           ROUTER_DASH_MIKROTIK_INTERFACE);
  settings->tls_insecure = ROUTER_DASH_MIKROTIK_TLS_INSECURE != 0;
  settings->allow_insecure_tls = ROUTER_DASH_MIKROTIK_ALLOW_INSECURE_TLS != 0;
  settings->allow_plaintext = ROUTER_DASH_MIKROTIK_ALLOW_PLAINTEXT != 0;
  settings->api_port = ROUTER_DASH_MIKROTIK_API_PORT;
  settings->timeout_ms = ROUTER_DASH_MIKROTIK_TIMEOUT_MS;
}

/* Read one string key; keep the seeded value when the key is absent. */
static void load_str(nvs_handle_t handle, const char *key, char *dst, size_t dst_size) {
  size_t required = dst_size;
  if (nvs_get_str(handle, key, dst, &required) != ESP_OK) {
    return;
  }
}

static void load_u32(nvs_handle_t handle, const char *key, uint32_t *dst) {
  if (nvs_get_u32(handle, key, dst) != ESP_OK) {
    return;
  }
}

esp_err_t router_dash_settings_load(router_dash_settings_t *settings) {
  if (settings == NULL) {
    return ESP_ERR_INVALID_ARG;
  }
  settings_seed_from_kconfig(settings);

  nvs_handle_t handle = 0;
  esp_err_t err = nvs_open(SETTINGS_NAMESPACE, NVS_READONLY, &handle);
  if (err == ESP_ERR_NVS_NOT_FOUND) {
    /* Genuinely absent namespace: seed from Kconfig. */
    ESP_LOGW(TAG, "no stored settings; seeding from Kconfig");
    return router_dash_settings_save(settings);
  }
  if (err != ESP_OK) {
    /* Storage exists but cannot be opened: leave it untouched. */
    ESP_LOGE(TAG, "cannot open stored settings (%s); leaving NVS untouched", esp_err_to_name(err));
    return err;
  }

  uint32_t version = 0;
  if (nvs_get_u32(handle, KEY_VERSION, &version) != ESP_OK ||
      (version != SETTINGS_VERSION && version != SETTINGS_VERSION - 1U)) {
    nvs_close(handle);
    /* Unknown or unreadable version: never clobber stored settings with
     * a (possibly blank) Kconfig seed. */
    ESP_LOGE(TAG, "stored settings version %lu unsupported or unreadable; leaving NVS untouched",
             (unsigned long)version);
    return ESP_ERR_NOT_SUPPORTED;
  }
  const bool migrate = version == SETTINGS_VERSION - 1U;

  load_str(handle, KEY_SSID, settings->ssid, sizeof(settings->ssid));
  load_str(handle, KEY_WIFI_PASSWORD, settings->wifi_password, sizeof(settings->wifi_password));
  load_str(handle, KEY_MIKROTIK_HOST, settings->mikrotik_host, sizeof(settings->mikrotik_host));
  load_str(handle, KEY_MIKROTIK_USERNAME, settings->mikrotik_username,
           sizeof(settings->mikrotik_username));
  load_str(handle, KEY_MIKROTIK_PASSWORD, settings->mikrotik_password,
           sizeof(settings->mikrotik_password));
  load_str(handle, KEY_MIKROTIK_INTERFACE, settings->mikrotik_interface,
           sizeof(settings->mikrotik_interface));

  uint32_t tls_insecure = settings->tls_insecure ? 1U : 0U;
  load_u32(handle, KEY_TLS_INSECURE, &tls_insecure);
  settings->tls_insecure = tls_insecure != 0;
  uint32_t allow_insecure = settings->allow_insecure_tls ? 1U : 0U;
  load_u32(handle, KEY_ALLOW_INSECURE, &allow_insecure);
  settings->allow_insecure_tls = allow_insecure != 0;
  uint32_t allow_plaintext = settings->allow_plaintext ? 1U : 0U;
  if (!migrate) {
    load_u32(handle, KEY_ALLOW_PLAINTEXT, &allow_plaintext);
  }
  settings->allow_plaintext = allow_plaintext != 0;
  uint32_t api_port = settings->api_port;
  load_u32(handle, KEY_API_PORT, &api_port);
  settings->api_port = (uint16_t)api_port;
  load_u32(handle, KEY_TIMEOUT_MS, &settings->timeout_ms);

  nvs_close(handle);
  settings_apply_compile_time_gates(settings);
  if (migrate) {
    /* Persist merged values (old keys preserved) under the new version. */
    ESP_LOGI(TAG, "migrating settings v%lu -> v%lu, preserving stored values",
             (unsigned long)version, (unsigned long)SETTINGS_VERSION);
    return router_dash_settings_save(settings);
  }
  ESP_LOGI(TAG, "settings loaded from NVS (ssid configured=%d, host configured=%d)",
           settings->ssid[0] != '\0', settings->mikrotik_host[0] != '\0');
  return ESP_OK;
}

esp_err_t router_dash_settings_save(const router_dash_settings_t *settings) {
  if (settings == NULL) {
    return ESP_ERR_INVALID_ARG;
  }
  router_dash_settings_t gated = *settings;
  settings_apply_compile_time_gates(&gated);
  settings = &gated;

  nvs_handle_t handle = 0;
  esp_err_t err = nvs_open(SETTINGS_NAMESPACE, NVS_READWRITE, &handle);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "nvs_open failed: %s", esp_err_to_name(err));
    return err;
  }

  /* Write the version marker last: a failed write must not leave
   * partial settings labelled as the current version. */
  err = nvs_set_str(handle, KEY_SSID, settings->ssid);
  err = err == ESP_OK ? nvs_set_str(handle, KEY_WIFI_PASSWORD, settings->wifi_password) : err;
  err = err == ESP_OK ? nvs_set_str(handle, KEY_MIKROTIK_HOST, settings->mikrotik_host) : err;
  err =
      err == ESP_OK ? nvs_set_str(handle, KEY_MIKROTIK_USERNAME, settings->mikrotik_username) : err;
  err =
      err == ESP_OK ? nvs_set_str(handle, KEY_MIKROTIK_PASSWORD, settings->mikrotik_password) : err;
  err = err == ESP_OK ? nvs_set_str(handle, KEY_MIKROTIK_INTERFACE, settings->mikrotik_interface)
                      : err;
  err =
      err == ESP_OK ? nvs_set_u32(handle, KEY_TLS_INSECURE, settings->tls_insecure ? 1U : 0U) : err;
  err = err == ESP_OK
            ? nvs_set_u32(handle, KEY_ALLOW_INSECURE, settings->allow_insecure_tls ? 1U : 0U)
            : err;
  err = err == ESP_OK
            ? nvs_set_u32(handle, KEY_ALLOW_PLAINTEXT, settings->allow_plaintext ? 1U : 0U)
            : err;
  err = err == ESP_OK ? nvs_set_u32(handle, KEY_API_PORT, settings->api_port) : err;
  err = err == ESP_OK ? nvs_set_u32(handle, KEY_TIMEOUT_MS, settings->timeout_ms) : err;
  err = err == ESP_OK ? nvs_set_u32(handle, KEY_VERSION, SETTINGS_VERSION) : err;
  if (err == ESP_OK) {
    err = nvs_commit(handle);
  }
  nvs_close(handle);
  if (err == ESP_OK) {
    ESP_LOGI(TAG, "settings saved to NVS");
  } else {
    ESP_LOGE(TAG, "settings save failed: %s", esp_err_to_name(err));
  }
  return err;
}

esp_err_t router_dash_settings_reset(void) {
  nvs_handle_t handle = 0;
  esp_err_t err = nvs_open(SETTINGS_NAMESPACE, NVS_READWRITE, &handle);
  if (err != ESP_OK) {
    return err;
  }
  err = nvs_erase_all(handle);
  if (err == ESP_OK) {
    err = nvs_commit(handle);
  }
  nvs_close(handle);
  return err;
}
