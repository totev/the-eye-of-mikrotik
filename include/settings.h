#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

/* Runtime settings persisted in NVS. Kconfig values are only the
 * first-boot seed; after that NVS wins, so changing sdkconfig and
 * rebuilding no longer reconfigures a flashed device. */

#define SETTINGS_SSID_MAX_LEN 32
#define SETTINGS_PASSWORD_MAX_LEN 64
#define SETTINGS_MIKROTIK_HOST_MAX_LEN 64
#define SETTINGS_MIKROTIK_USER_MAX_LEN 32
#define SETTINGS_MIKROTIK_INTERFACE_MAX_LEN 32

typedef struct {
  char ssid[SETTINGS_SSID_MAX_LEN + 1];
  char wifi_password[SETTINGS_PASSWORD_MAX_LEN + 1];
  char mikrotik_host[SETTINGS_MIKROTIK_HOST_MAX_LEN + 1];
  char mikrotik_username[SETTINGS_MIKROTIK_USER_MAX_LEN + 1];
  char mikrotik_password[SETTINGS_PASSWORD_MAX_LEN + 1];
  char mikrotik_interface[SETTINGS_MIKROTIK_INTERFACE_MAX_LEN + 1];
  bool tls_insecure;
  bool allow_insecure_tls;
  bool allow_plaintext;
  uint16_t api_port;
  uint32_t timeout_ms;
} router_dash_settings_t;

/* Load from NVS. On first boot (no stored version) the Kconfig values
 * are used and saved, so the device works out of the box. Requires
 * nvs_flash_init() to have run already (done by the HAL). */
esp_err_t router_dash_settings_load(router_dash_settings_t *settings);

/* Persist the struct. Callers must have loaded it first. */
esp_err_t router_dash_settings_save(const router_dash_settings_t *settings);

/* Erase all stored settings; the next load re-seeds from Kconfig. */
esp_err_t router_dash_settings_reset(void);

#endif
