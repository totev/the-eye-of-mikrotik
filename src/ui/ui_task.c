#include "ui_task.h"

#include "app_state.h"
#include "dashboard.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hardware_config.h"
#include <string.h>
#include "mock_data.h"
#include "settings.h"
#include "wifi_manager.h"
#include "wifi_status.h"

static const char *TAG = "router_dash_main";

// cppcheck-suppress constParameterPointer -- FreeRTOS task signature requires void *
void router_dash_ui_task(void *arg) {
  const router_dash_settings_t *settings = (const router_dash_settings_t *)arg;

  mock_generator_t mock_gen;
  wifi_status_ctx_t *wifi_status = NULL;
  dashboard_ctx_t *dashboard = NULL;

  mikrotik_traffic_t traffic_data = {0};
  TickType_t last_update_tick =
      xTaskGetTickCount() - pdMS_TO_TICKS(ROUTER_DASH_UI_UPDATE_PERIOD_MS);
  TickType_t success_summary_deadline = 0;
  bool success_summary_started = false;
  bool dashboard_active = false;

  mock_init(&mock_gen, 1000000ULL, 1000000000ULL);

  wifi_status = wifi_status_init();
  if (wifi_status == NULL) {
    ESP_LOGE(TAG, "wifi_status_init failed");
    vTaskDelete(NULL);
    return;
  }

  ESP_LOGI(TAG, "Hardware UI task started");

  while (1) {
    /* The port runs LVGL in its own task; all UI calls below must hold its lock. */
    ESP_ERROR_CHECK(lvgl_port_lock(1000) ? ESP_OK : ESP_ERR_TIMEOUT);
    const TickType_t now = xTaskGetTickCount();

    router_dash_wifi_status_t wifi_snapshot = {0};
    (void)router_dash_wifi_get_status(&wifi_snapshot);

    bool mikrotik_ready = false;
    esp_err_t mikrotik_last_error = ESP_OK;
    uint32_t mikrotik_retry_delay_ms = ROUTER_DASH_MIKROTIK_RECONNECT_BASE_DELAY_MS;
    router_dash_load_mikrotik_poll_status(&mikrotik_ready, &mikrotik_last_error,
                                          &mikrotik_retry_delay_ms);

    const bool mikrotik_configured = settings != NULL && strlen(settings->mikrotik_host) > 0 &&
                                     strlen(settings->mikrotik_username) > 0 &&
                                     strlen(settings->mikrotik_interface) > 0;
    bool mikrotik_required = mikrotik_configured && ROUTER_DASH_REQUIRE_MIKROTIK_BEFORE_DASHBOARD;
    bool dashboard_ready = wifi_snapshot.connected && (!mikrotik_required || mikrotik_ready);

    if (!dashboard_active) {
      if (wifi_snapshot.connected && !success_summary_started) {
        success_summary_started = true;
        success_summary_deadline = now + pdMS_TO_TICKS(ROUTER_DASH_WIFI_SUCCESS_SCREEN_MS);
      } else if (!wifi_snapshot.connected) {
        success_summary_started = false;
      }

      bool showing_success_summary = wifi_snapshot.connected &&
                                     ROUTER_DASH_WIFI_SUCCESS_SCREEN_MS > 0 &&
                                     success_summary_started && now < success_summary_deadline;

      wifi_status_update(wifi_status, &wifi_snapshot, mikrotik_configured, mikrotik_ready,
                         mikrotik_last_error, mikrotik_retry_delay_ms, showing_success_summary);

      if (dashboard_ready && !showing_success_summary) {
        wifi_status_cleanup(wifi_status);
        wifi_status = NULL;

        dashboard = dashboard_init(ROUTER_DASH_MAX_DOWNLOAD_BPS, ROUTER_DASH_MAX_UPLOAD_BPS);
        if (dashboard == NULL) {
          ESP_LOGE(TAG, "dashboard_init failed");
          wifi_status = wifi_status_init();
          if (wifi_status == NULL) {
            lvgl_port_unlock();
            vTaskDelete(NULL);
            return;
          }
        } else {
          dashboard_active = true;
          last_update_tick = now - pdMS_TO_TICKS(ROUTER_DASH_UI_UPDATE_PERIOD_MS);
          ESP_LOGI(TAG, "Dashboard activated");
        }
      }
    } else {
      if (!wifi_snapshot.connected) {
        dashboard_cleanup(dashboard);
        dashboard = NULL;
        dashboard_active = false;
        success_summary_started = false;

        router_dash_reset_live_state();
        wifi_status = wifi_status_init();
        if (wifi_status == NULL) {
          ESP_LOGE(TAG, "wifi_status_init failed after disconnect");
          lvgl_port_unlock();
          vTaskDelete(NULL);
          return;
        }

        ESP_LOGW(TAG, "Wi-Fi disconnected; returning to status screen");
      } else if ((now - last_update_tick) >= pdMS_TO_TICKS(ROUTER_DASH_UI_UPDATE_PERIOD_MS)) {
        bool have_live_traffic = router_dash_load_latest_traffic(&traffic_data);
        if (!have_live_traffic && !mikrotik_configured) {
          mock_generate(&mock_gen, &traffic_data);
        }

        dashboard_update(dashboard, &traffic_data);
        last_update_tick = now;
        ESP_LOGI(TAG, "%s traffic RX=%.1f Mbps TX=%.1f Mbps", have_live_traffic ? "Live" : "Mock",
                 traffic_data.rx_bits_per_second / 1e6, traffic_data.tx_bits_per_second / 1e6);
      }
    }

    lvgl_port_unlock();
    vTaskDelay(pdMS_TO_TICKS(ROUTER_DASH_WIFI_STATUS_REFRESH_MS));
  }
}
