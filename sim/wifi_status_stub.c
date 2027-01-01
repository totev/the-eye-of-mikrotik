/* Sim-only stubs for the Wi-Fi manager helpers wifi_status.c uses.
 * Strings mirror src/net/wifi_manager.c; no radio is involved. */
#include "esp_err.h"
#include "wifi_manager.h"

const char *esp_err_to_name(esp_err_t err)
{
  switch (err)
  {
  case ESP_OK:
    return "ESP_OK";
  case ESP_FAIL:
    return "ESP_FAIL";
  case ESP_ERR_INVALID_ARG:
    return "ESP_ERR_INVALID_ARG";
  default:
    return "ESP_ERROR";
  }
}

const char *router_dash_wifi_state_to_string(router_dash_wifi_state_t state)
{
  switch (state)
  {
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

const char *router_dash_wifi_disconnect_reason_to_string(int reason)
{
  switch (reason)
  {
  case 1:
    return "unspecified";
  case 15:
    return "4-way handshake timeout";
  case 200:
    return "AP not found";
  default:
    return "unknown";
  }
}
