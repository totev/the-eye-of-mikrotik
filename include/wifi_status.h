#ifndef WIFI_STATUS_H
#define WIFI_STATUS_H

#include <stdbool.h>

#include "esp_err.h"
#include "lvgl.h"
#include "wifi_manager.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  lv_obj_t *screen;
  lv_obj_t *label_title;
  lv_obj_t *label_state;
  lv_obj_t *label_details;
} wifi_status_ctx_t;

wifi_status_ctx_t *wifi_status_init(void);
void wifi_status_update(wifi_status_ctx_t *ctx, const router_dash_wifi_status_t *wifi,
                        bool mikrotik_configured, bool mikrotik_ready,
                        esp_err_t mikrotik_last_error, uint32_t mikrotik_backoff_ms,
                        bool showing_success_summary);
void wifi_status_cleanup(wifi_status_ctx_t *ctx);

#ifdef __cplusplus
}
#endif

#endif
