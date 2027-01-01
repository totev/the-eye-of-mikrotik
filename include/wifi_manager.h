#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  ROUTER_DASH_WIFI_STATE_IDLE = 0,
  ROUTER_DASH_WIFI_STATE_CONNECTING,
  ROUTER_DASH_WIFI_STATE_RETRY_WAIT,
  ROUTER_DASH_WIFI_STATE_CONNECTED,
} router_dash_wifi_state_t;

typedef struct {
  router_dash_wifi_state_t state;
  bool connected;
  int reconnect_attempt;
  uint32_t retry_delay_ms;
  int disconnect_reason;
  int rssi_dbm;
  char ssid[33];
  char ip[16];
  char bssid[18];
} router_dash_wifi_status_t;

esp_err_t router_dash_wifi_init_sta(const char *ssid, const char *password);
bool router_dash_wifi_is_connected(void);
int router_dash_wifi_get_rssi(void);
esp_err_t router_dash_wifi_get_status(router_dash_wifi_status_t *status);
const char *router_dash_wifi_state_to_string(router_dash_wifi_state_t state);
const char *router_dash_wifi_disconnect_reason_to_string(int reason);

#ifdef __cplusplus
}
#endif

#endif
