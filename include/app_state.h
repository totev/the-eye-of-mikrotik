#ifndef APP_STATE_H
#define APP_STATE_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "mikrotik_data.h"

/* Shared, mutex-protected state between the API stream task (writer)
 * and the UI task (reader). Created once from app_main before tasks
 * start; all access goes through these functions. */

void router_dash_app_state_init(void);
bool router_dash_mikrotik_configured(void);
void router_dash_store_mikrotik_poll_status(bool first_success, esp_err_t last_error,
                                            uint32_t retry_delay_ms);
void router_dash_load_mikrotik_poll_status(bool *first_success, esp_err_t *last_error,
                                           uint32_t *retry_delay_ms);
void router_dash_reset_live_state(void);
void router_dash_store_latest_traffic(const mikrotik_traffic_t *traffic);
bool router_dash_load_latest_traffic(mikrotik_traffic_t *traffic);

#endif
