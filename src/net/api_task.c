#include "api_task.h"

#include "app_state.h"
#include "settings.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hardware_config.h"
#include "mikrotik_api.h"
#include "wifi_manager.h"

static const char *TAG = "router_dash_main";

static void router_dash_mikrotik_sample_cb(const mikrotik_traffic_t *traffic, void *user_data) {
  (void)user_data;
  router_dash_store_latest_traffic(traffic);
  router_dash_store_mikrotik_poll_status(true, ESP_OK,
                                         ROUTER_DASH_MIKROTIK_RECONNECT_BASE_DELAY_MS);
}

// cppcheck-suppress constParameterPointer -- FreeRTOS task signature requires void *
void router_dash_mikrotik_task(void *arg) {
  const router_dash_settings_t *settings = (const router_dash_settings_t *)arg;

  router_dash_mikrotik_api_config_t api_config = {
      .host = settings->mikrotik_host,
      .username = settings->mikrotik_username,
      .password = settings->mikrotik_password,
      .interface_name = settings->mikrotik_interface,
      .tls_insecure = settings->tls_insecure,
      .allow_insecure_tls = settings->allow_insecure_tls && ROUTER_DASH_MIKROTIK_ALLOW_INSECURE_TLS,
      .allow_plaintext = settings->allow_plaintext && ROUTER_DASH_MIKROTIK_ALLOW_PLAINTEXT,
      .port = settings->api_port,
      .timeout_ms = settings->timeout_ms,
  };

  uint32_t backoff_ms = ROUTER_DASH_MIKROTIK_RECONNECT_BASE_DELAY_MS;

  while (1) {
    if (!router_dash_wifi_is_connected()) {
      router_dash_store_mikrotik_poll_status(false, ESP_ERR_INVALID_STATE, 1000);
      vTaskDelay(pdMS_TO_TICKS(1000));
      continue;
    }

    /* One persistent API-SSL stream; samples arrive via the callback.
     * Returns when the stream ends, then reconnect with backoff. */
    esp_err_t err =
        router_dash_mikrotik_api_stream(&api_config, router_dash_mikrotik_sample_cb, NULL);
    if (err != ESP_OK) {
      ESP_LOGW(TAG, "MikroTik API stream ended: %s", esp_err_to_name(err));
      bool first_success = false;
      router_dash_load_mikrotik_poll_status(&first_success, NULL, NULL);
      router_dash_store_mikrotik_poll_status(first_success, err, backoff_ms);

      if (backoff_ms < ROUTER_DASH_MIKROTIK_RECONNECT_MAX_DELAY_MS) {
        backoff_ms *= 2U;
        if (backoff_ms > ROUTER_DASH_MIKROTIK_RECONNECT_MAX_DELAY_MS) {
          backoff_ms = ROUTER_DASH_MIKROTIK_RECONNECT_MAX_DELAY_MS;
        }
      }
      vTaskDelay(pdMS_TO_TICKS(backoff_ms));
    } else {
      backoff_ms = ROUTER_DASH_MIKROTIK_RECONNECT_BASE_DELAY_MS;
    }
  }
}
