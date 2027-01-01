#include "heap_monitor.h"

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hardware_config.h"

static const char *TAG = "router_dash_main";

void router_dash_heap_monitor_task(void *arg) {
  (void)arg;

  while (1) {
    bool heap_ok = heap_caps_check_integrity_all(true);
    size_t internal_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    size_t internal_min = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
    size_t spiram_free = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    size_t spiram_min = heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM);

    ESP_LOGI(TAG,
             "Heap monitor: ok=%d internal_free=%u internal_min=%u spiram_free=%u spiram_min=%u",
             heap_ok ? 1 : 0, (unsigned)internal_free, (unsigned)internal_min,
             (unsigned)spiram_free, (unsigned)spiram_min);

    vTaskDelay(pdMS_TO_TICKS(ROUTER_DASH_HEAP_MONITOR_PERIOD_MS));
  }
}
