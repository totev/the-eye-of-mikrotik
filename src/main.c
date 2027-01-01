#ifdef ESP_PLATFORM

#include <string.h>

#include "api_task.h"
#include "app_state.h"
#include "esp32c6_hal.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hardware_config.h"
#include "heap_monitor.h"
#include "settings.h"
#include "ui_task.h"
#include "wifi_manager.h"

static const char *TAG = "router_dash_main";

#if ROUTER_DASH_HW_SMOKE_TEST
static void run_display_smoke_test(void) {
  router_dash_display_t display;
  ESP_ERROR_CHECK(router_dash_hal_init(&display));

  /* RGB565 test colors: red, green, blue, black */
  /* Byte-swapped, as in router_dash_hal_draw_test_pattern. */
  const uint16_t colors[] = {0x00F8, 0xE007, 0x1F00, 0x0000};

  ESP_LOGI(TAG, "Starting GC9A01 smoke test (%d cycles)", ROUTER_DASH_HW_SMOKE_TEST_CYCLES);
  for (int cycle = 0; cycle < ROUTER_DASH_HW_SMOKE_TEST_CYCLES; ++cycle) {
    ESP_ERROR_CHECK(router_dash_hal_draw_test_pattern(&display));
    vTaskDelay(pdMS_TO_TICKS(ROUTER_DASH_HW_SMOKE_TEST_DELAY_MS));

    for (size_t i = 0; i < sizeof(colors) / sizeof(colors[0]); ++i) {
      ESP_ERROR_CHECK(router_dash_hal_fill_screen(&display, colors[i]));
      vTaskDelay(pdMS_TO_TICKS(ROUTER_DASH_HW_SMOKE_TEST_DELAY_MS));
    }
  }

  ESP_LOGI(TAG, "Smoke test complete");
}
#endif /* ROUTER_DASH_HW_SMOKE_TEST */

void app_main(void) {
  ESP_LOGI(TAG, "Router Dash hardware bring-up starting");
#if ROUTER_DASH_HW_SMOKE_TEST
  run_display_smoke_test();
#else
  router_dash_display_t display;
  ESP_ERROR_CHECK(router_dash_hal_init(&display));
  ESP_ERROR_CHECK(router_dash_hal_init_lvgl(&display));

  router_dash_app_state_init();
  router_dash_reset_live_state();

  /* Credentials come from NVS; Kconfig values only seed the first boot. */
  static router_dash_settings_t settings;
  ESP_ERROR_CHECK(router_dash_settings_load(&settings));

  if (strlen(settings.ssid) > 0) {
    ESP_ERROR_CHECK(router_dash_wifi_init_sta(settings.ssid, settings.wifi_password));
  } else {
    ESP_LOGW(TAG, "Wi-Fi SSID not configured; network stack not started");
  }

  BaseType_t task_ok =
      xTaskCreate(router_dash_ui_task, "router_dash_ui", ROUTER_DASH_UI_TASK_STACK_SIZE, &settings,
                  ROUTER_DASH_UI_TASK_PRIORITY, NULL);
  ESP_ERROR_CHECK(task_ok == pdPASS ? ESP_OK : ESP_FAIL);

  if (strlen(settings.mikrotik_host) > 0 && strlen(settings.mikrotik_username) > 0 &&
      strlen(settings.mikrotik_interface) > 0) {
    if (strlen(settings.ssid) == 0) {
      ESP_LOGW(TAG, "MikroTik configured but Wi-Fi is disabled; live polling not started");
    } else {
      BaseType_t mikrotik_task_ok = xTaskCreate(router_dash_mikrotik_task, "router_dash_mikrotik",
                                                ROUTER_DASH_MIKROTIK_TASK_STACK_SIZE, &settings,
                                                ROUTER_DASH_MIKROTIK_TASK_PRIORITY, NULL);
      if (mikrotik_task_ok != pdPASS) {
        ESP_LOGE(TAG, "MikroTik task creation failed (OOM?); dashboard will use mock data");
      } else {
        ESP_LOGI(TAG, "MikroTik API stream enabled for interface %s on port %d",
                 settings.mikrotik_interface, (int)settings.api_port);
      }
    }
  } else {
    ESP_LOGW(TAG, "MikroTik host/interface not configured; dashboard will stay on mock data");
  }

#if ROUTER_DASH_HEAP_MONITOR_ENABLE
  BaseType_t heap_task_ok = xTaskCreate(router_dash_heap_monitor_task, "router_dash_heap",
                                        ROUTER_DASH_HEAP_MONITOR_TASK_STACK_SIZE, NULL,
                                        ROUTER_DASH_HEAP_MONITOR_TASK_PRIORITY, NULL);
  ESP_ERROR_CHECK(heap_task_ok == pdPASS ? ESP_OK : ESP_FAIL);
#endif
#endif
}

#endif
