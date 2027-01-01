#include "wifi_manager.h"

#include <ctype.h>
#include <string.h>

#include "esp_check.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_ip_addr.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "hardware_config.h"

static const char *TAG = "router_dash_wifi";

#define ROUTER_DASH_WIFI_CONNECTED_BIT BIT0

static EventGroupHandle_t s_wifi_events;
static TaskHandle_t s_reconnect_task;
static SemaphoreHandle_t s_status_mutex;
static router_dash_wifi_status_t s_status;

static esp_event_handler_instance_t s_any_id_handler;
static esp_event_handler_instance_t s_got_ip_handler;

static void router_dash_wifi_status_lock(void) {
  if (s_status_mutex != NULL) {
    xSemaphoreTake(s_status_mutex, portMAX_DELAY);
  }
}

static void router_dash_wifi_status_unlock(void) {
  if (s_status_mutex != NULL) {
    xSemaphoreGive(s_status_mutex);
  }
}

static void router_dash_wifi_format_bssid(char out[18], const uint8_t bssid[6]) {
  snprintf(out, 18, "%02X:%02X:%02X:%02X:%02X:%02X", bssid[0], bssid[1], bssid[2], bssid[3],
           bssid[4], bssid[5]);
}

const char *router_dash_wifi_state_to_string(router_dash_wifi_state_t state) {
  switch (state) {
  case ROUTER_DASH_WIFI_STATE_IDLE:
    return "idle";
  case ROUTER_DASH_WIFI_STATE_CONNECTING:
    return "connecting";
  case ROUTER_DASH_WIFI_STATE_RETRY_WAIT:
    return "retrying";
  case ROUTER_DASH_WIFI_STATE_CONNECTED:
    return "connected";
  default:
    return "unknown";
  }
}

const char *router_dash_wifi_disconnect_reason_to_string(int reason) {
  switch (reason) {
  case WIFI_REASON_UNSPECIFIED:
    return "unspecified";
  case WIFI_REASON_AUTH_EXPIRE:
    return "auth expired";
  case WIFI_REASON_AUTH_LEAVE:
    return "auth leave";
  case WIFI_REASON_AUTH_FAIL:
    return "auth failed";
  case WIFI_REASON_ASSOC_LEAVE:
    return "assoc leave";
  case WIFI_REASON_NO_AP_FOUND:
    return "AP not found";
  case WIFI_REASON_ASSOC_NOT_AUTHED:
    return "not authed";
  case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    return "4-way handshake timeout";
  case WIFI_REASON_GROUP_KEY_UPDATE_TIMEOUT:
    return "group key timeout";
  case WIFI_REASON_IE_IN_4WAY_DIFFERS:
    return "4-way IE differs";
  case WIFI_REASON_INVALID_PMKID:
    return "invalid PMKID";
  case WIFI_REASON_BEACON_TIMEOUT:
    return "beacon timeout";
  case WIFI_REASON_MIC_FAILURE:
    return "MIC failure";
  case WIFI_REASON_AKMP_INVALID:
    return "invalid AKMP";
  case WIFI_REASON_PAIRWISE_CIPHER_INVALID:
    return "invalid pairwise cipher";
  case WIFI_REASON_GROUP_CIPHER_INVALID:
    return "invalid group cipher";
  case WIFI_REASON_802_1X_AUTH_FAILED:
    return "802.1X auth failed";
  case WIFI_REASON_ASSOC_FAIL:
    return "association failed";
  case WIFI_REASON_HANDSHAKE_TIMEOUT:
    return "handshake timeout";
  case WIFI_REASON_CONNECTION_FAIL:
    return "connection failed";
  case WIFI_REASON_ROAMING:
    return "roaming";
  default:
    return "other";
  }
}

static uint32_t router_dash_backoff_ms(void) {
  uint32_t delay_ms = ROUTER_DASH_WIFI_RECONNECT_BASE_DELAY_MS;

  for (int i = 0; i < s_status.reconnect_attempt; ++i) {
    if (delay_ms >= ROUTER_DASH_WIFI_RECONNECT_MAX_DELAY_MS / 2) {
      delay_ms = ROUTER_DASH_WIFI_RECONNECT_MAX_DELAY_MS;
      break;
    }
    delay_ms *= 2;
  }

  if (delay_ms > ROUTER_DASH_WIFI_RECONNECT_MAX_DELAY_MS) {
    delay_ms = ROUTER_DASH_WIFI_RECONNECT_MAX_DELAY_MS;
  }

  return delay_ms;
}

static void router_dash_wifi_reconnect_task(void *arg) {
  (void)arg;

  while (1) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

    router_dash_wifi_status_lock();
    uint32_t delay_ms = router_dash_backoff_ms();
    s_status.retry_delay_ms = delay_ms;
    s_status.state = ROUTER_DASH_WIFI_STATE_RETRY_WAIT;
    int attempt = s_status.reconnect_attempt + 1;
    router_dash_wifi_status_unlock();

    ESP_LOGW(TAG, "Wi-Fi reconnect attempt %d in %u ms", attempt, (unsigned)delay_ms);
    vTaskDelay(pdMS_TO_TICKS(delay_ms));

    router_dash_wifi_status_lock();
    bool connected = s_status.connected;
    router_dash_wifi_status_unlock();

    if (connected) {
      continue;
    }

    esp_err_t err = esp_wifi_connect();
    if (err != ESP_OK) {
      ESP_LOGW(TAG, "esp_wifi_connect failed: %s", esp_err_to_name(err));
    } else {
      router_dash_wifi_status_lock();
      s_status.state = ROUTER_DASH_WIFI_STATE_CONNECTING;
      s_status.reconnect_attempt++;
      s_status.retry_delay_ms = 0;
      router_dash_wifi_status_unlock();
    }
  }
}

static void router_dash_wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id,
                                           void *event_data) {
  (void)arg;
  (void)event_data;

  if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
    router_dash_wifi_status_lock();
    s_status.state = ROUTER_DASH_WIFI_STATE_CONNECTING;
    s_status.reconnect_attempt = 0;
    s_status.retry_delay_ms = 0;
    s_status.disconnect_reason = 0;
    router_dash_wifi_status_unlock();

    ESP_ERROR_CHECK(esp_wifi_connect());
    return;
  }

  if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
    wifi_event_sta_disconnected_t *disc = (wifi_event_sta_disconnected_t *)event_data;
    int reason = disc != NULL ? disc->reason : 0;

    router_dash_wifi_status_lock();
    s_status.connected = false;
    s_status.state = ROUTER_DASH_WIFI_STATE_RETRY_WAIT;
    s_status.disconnect_reason = reason;
    s_status.ip[0] = '\0';
    s_status.bssid[0] = '\0';
    router_dash_wifi_status_unlock();

    ESP_LOGW(TAG, "Wi-Fi disconnected: reason=%d (%s)", reason,
             router_dash_wifi_disconnect_reason_to_string(reason));

    xEventGroupClearBits(s_wifi_events, ROUTER_DASH_WIFI_CONNECTED_BIT);

    if (s_reconnect_task != NULL) {
      xTaskNotifyGive(s_reconnect_task);
    }

    return;
  }

  if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
    ip_event_got_ip_t *got_ip = (ip_event_got_ip_t *)event_data;

    router_dash_wifi_status_lock();
    s_status.connected = true;
    s_status.state = ROUTER_DASH_WIFI_STATE_CONNECTED;
    s_status.reconnect_attempt = 0;
    s_status.retry_delay_ms = 0;
    s_status.disconnect_reason = 0;
    if (got_ip != NULL) {
      snprintf(s_status.ip, sizeof(s_status.ip), IPSTR, IP2STR(&got_ip->ip_info.ip));
    } else {
      s_status.ip[0] = '\0';
    }
    router_dash_wifi_status_unlock();

    xEventGroupSetBits(s_wifi_events, ROUTER_DASH_WIFI_CONNECTED_BIT);

    wifi_ap_record_t ap_info;
    if (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK) {
      router_dash_wifi_status_lock();
      s_status.rssi_dbm = ap_info.rssi;
      strlcpy(s_status.ssid, (const char *)ap_info.ssid, sizeof(s_status.ssid));
      router_dash_wifi_format_bssid(s_status.bssid, ap_info.bssid);
      int rssi = s_status.rssi_dbm;
      router_dash_wifi_status_unlock();

      ESP_LOGI(TAG, "Wi-Fi connected, RSSI=%d dBm", rssi);
    } else {
      ESP_LOGI(TAG, "Wi-Fi connected");
    }

    return;
  }
}

esp_err_t router_dash_wifi_init_sta(const char *ssid, const char *password) {
  ESP_RETURN_ON_FALSE(ssid != NULL, ESP_ERR_INVALID_ARG, TAG, "ssid is NULL");
  ESP_RETURN_ON_FALSE(strlen(ssid) > 0, ESP_ERR_INVALID_ARG, TAG, "ssid is empty");

  esp_err_t err = esp_netif_init();
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
    ESP_RETURN_ON_ERROR(err, TAG, "esp_netif_init failed");
  }

  if (s_wifi_events == NULL) {
    s_wifi_events = xEventGroupCreate();
    ESP_RETURN_ON_FALSE(s_wifi_events != NULL, ESP_ERR_NO_MEM, TAG, "event group alloc failed");
  }

  if (s_status_mutex == NULL) {
    s_status_mutex = xSemaphoreCreateMutex();
    ESP_RETURN_ON_FALSE(s_status_mutex != NULL, ESP_ERR_NO_MEM, TAG, "status mutex alloc failed");
  }

  router_dash_wifi_status_lock();
  memset(&s_status, 0, sizeof(s_status));
  s_status.state = ROUTER_DASH_WIFI_STATE_CONNECTING;
  s_status.connected = false;
  s_status.reconnect_attempt = 0;
  s_status.retry_delay_ms = 0;
  s_status.disconnect_reason = 0;
  s_status.rssi_dbm = -127;
  strlcpy(s_status.ssid, ssid, sizeof(s_status.ssid));
  router_dash_wifi_status_unlock();

  esp_netif_create_default_wifi_sta();

  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  ESP_RETURN_ON_ERROR(esp_wifi_init(&cfg), TAG, "esp_wifi_init failed");

  ESP_RETURN_ON_ERROR(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                                          &router_dash_wifi_event_handler, NULL,
                                                          &s_any_id_handler),
                      TAG, "WIFI_EVENT handler register failed");

  ESP_RETURN_ON_ERROR(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                                          &router_dash_wifi_event_handler, NULL,
                                                          &s_got_ip_handler),
                      TAG, "IP_EVENT handler register failed");

  wifi_config_t wifi_config = {0};
  strlcpy((char *)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid));
  strlcpy((char *)wifi_config.sta.password, password != NULL ? password : "",
          sizeof(wifi_config.sta.password));
  wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA3_PSK;
  /* WPA3-SAE APs typically require PMF capability during auth negotiation. */
  wifi_config.sta.pmf_cfg.capable = true;
  wifi_config.sta.pmf_cfg.required = true;
  /* Re-enable WPA3 compatibility mode for APs that require SAE/RSNX flow. */
  wifi_config.sta.disable_wpa3_compatible_mode = 0;
  /* Allow both SAE derivation methods for broad WPA3 interoperability. */
  wifi_config.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
  /* Avoid SAE-PK edge cases unless explicitly needed by the AP profile. */
  wifi_config.sta.sae_pk_mode = WPA3_SAE_PK_MODE_DISABLED;

  size_t pw_len = strlen(password != NULL ? password : "");
  bool pw_leading_ws = pw_len > 0 && isspace((unsigned char)password[0]) != 0;
  bool pw_trailing_ws = pw_len > 0 && isspace((unsigned char)password[pw_len - 1]) != 0;
  ESP_LOGI(TAG, "Wi-Fi credential shape: ssid_len=%u pass_len=%u leading_ws=%d trailing_ws=%d",
           (unsigned)strlen(ssid), (unsigned)pw_len, pw_leading_ws ? 1 : 0, pw_trailing_ws ? 1 : 0);
  ESP_LOGI(TAG,
           "Wi-Fi security profile: auth_threshold=%d pmf_required=%d wpa3_compat_disabled=%d "
           "sae_pwe=%d sae_pk_mode=%d",
           (int)wifi_config.sta.threshold.authmode, wifi_config.sta.pmf_cfg.required ? 1 : 0,
           (int)wifi_config.sta.disable_wpa3_compatible_mode, (int)wifi_config.sta.sae_pwe_h2e,
           (int)wifi_config.sta.sae_pk_mode);

  ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "esp_wifi_set_mode failed");
  ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA, &wifi_config), TAG,
                      "esp_wifi_set_config failed");

  if (s_reconnect_task == NULL) {
    BaseType_t task_ok = xTaskCreate(router_dash_wifi_reconnect_task, "router_dash_wifi", 4096,
                                     NULL, ROUTER_DASH_WIFI_TASK_PRIORITY, &s_reconnect_task);
    ESP_RETURN_ON_FALSE(task_ok == pdPASS, ESP_FAIL, TAG, "reconnect task create failed");
  }

  ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "esp_wifi_start failed");

  ESP_LOGI(TAG, "Wi-Fi STA init complete (ssid configured)");
  return ESP_OK;
}

bool router_dash_wifi_is_connected(void) {
  router_dash_wifi_status_lock();
  bool connected = s_status.connected;
  router_dash_wifi_status_unlock();
  return connected;
}

int router_dash_wifi_get_rssi(void) {
  int rssi = -127;

  router_dash_wifi_status_lock();
  bool connected = s_status.connected;
  rssi = s_status.rssi_dbm;
  router_dash_wifi_status_unlock();

  if (connected) {
    wifi_ap_record_t ap_info;
    if (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK) {
      router_dash_wifi_status_lock();
      s_status.rssi_dbm = ap_info.rssi;
      rssi = s_status.rssi_dbm;
      router_dash_wifi_status_unlock();
    }
  }

  return rssi;
}

esp_err_t router_dash_wifi_get_status(router_dash_wifi_status_t *status) {
  ESP_RETURN_ON_FALSE(status != NULL, ESP_ERR_INVALID_ARG, TAG, "status is NULL");

  router_dash_wifi_status_lock();
  *status = s_status;
  router_dash_wifi_status_unlock();

  return ESP_OK;
}
