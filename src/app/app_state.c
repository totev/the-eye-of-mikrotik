#include "app_state.h"

#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "hardware_config.h"

static SemaphoreHandle_t g_traffic_mutex;
static mikrotik_traffic_t g_latest_traffic;
static bool g_latest_traffic_valid;
static bool g_mikrotik_first_success;
static esp_err_t g_mikrotik_last_error;
static uint32_t g_mikrotik_retry_delay_ms;

void router_dash_app_state_init(void) {
  g_traffic_mutex = xSemaphoreCreateMutex();
  g_latest_traffic_valid = false;
  g_mikrotik_first_success = false;
  g_mikrotik_last_error = ESP_OK;
  g_mikrotik_retry_delay_ms = ROUTER_DASH_MIKROTIK_RECONNECT_BASE_DELAY_MS;
}
bool router_dash_mikrotik_configured(void) {
  return strlen(ROUTER_DASH_MIKROTIK_HOST) > 0 && strlen(ROUTER_DASH_MIKROTIK_USERNAME) > 0 &&
         strlen(ROUTER_DASH_MIKROTIK_INTERFACE) > 0;
}

void router_dash_store_mikrotik_poll_status(bool first_success, esp_err_t last_error,
                                            uint32_t retry_delay_ms) {
  if (g_traffic_mutex == NULL) {
    return;
  }

  if (xSemaphoreTake(g_traffic_mutex, portMAX_DELAY) == pdTRUE) {
    g_mikrotik_first_success = first_success;
    g_mikrotik_last_error = last_error;
    g_mikrotik_retry_delay_ms = retry_delay_ms;
    xSemaphoreGive(g_traffic_mutex);
  }
}

void router_dash_load_mikrotik_poll_status(bool *first_success, esp_err_t *last_error,
                                           uint32_t *retry_delay_ms) {
  if (g_traffic_mutex == NULL) {
    return;
  }

  if (xSemaphoreTake(g_traffic_mutex, portMAX_DELAY) == pdTRUE) {
    if (first_success != NULL) {
      *first_success = g_mikrotik_first_success;
    }
    if (last_error != NULL) {
      *last_error = g_mikrotik_last_error;
    }
    if (retry_delay_ms != NULL) {
      *retry_delay_ms = g_mikrotik_retry_delay_ms;
    }
    xSemaphoreGive(g_traffic_mutex);
  }
}

void router_dash_reset_live_state(void) {
  if (g_traffic_mutex == NULL) {
    return;
  }

  if (xSemaphoreTake(g_traffic_mutex, portMAX_DELAY) == pdTRUE) {
    g_latest_traffic_valid = false;
    memset(&g_latest_traffic, 0, sizeof(g_latest_traffic));

    g_mikrotik_first_success = false;
    g_mikrotik_last_error = ESP_OK;
    g_mikrotik_retry_delay_ms = ROUTER_DASH_MIKROTIK_RECONNECT_BASE_DELAY_MS;
    xSemaphoreGive(g_traffic_mutex);
  }
}

void router_dash_store_latest_traffic(const mikrotik_traffic_t *traffic) {
  if (g_traffic_mutex == NULL || traffic == NULL) {
    return;
  }

  if (xSemaphoreTake(g_traffic_mutex, portMAX_DELAY) == pdTRUE) {
    g_latest_traffic = *traffic;
    g_latest_traffic_valid = true;
    xSemaphoreGive(g_traffic_mutex);
  }
}

bool router_dash_load_latest_traffic(mikrotik_traffic_t *traffic) {
  if (g_traffic_mutex == NULL || traffic == NULL) {
    return false;
  }

  if (xSemaphoreTake(g_traffic_mutex, portMAX_DELAY) != pdTRUE) {
    return false;
  }

  bool have_sample = g_latest_traffic_valid;
  if (have_sample) {
    *traffic = g_latest_traffic;
  }
  xSemaphoreGive(g_traffic_mutex);

  return have_sample;
}
