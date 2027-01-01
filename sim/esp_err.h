/* Sim-only shim for ESP-IDF's esp_err.h. The real header comes from the
 * IDF build; the desktop sim only needs the error codes wifi_status.c
 * passes to esp_err_to_name(). */
#ifndef SIM_ESP_ERR_H
#define SIM_ESP_ERR_H

typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL -1
#define ESP_ERR_INVALID_ARG 0x101

const char *esp_err_to_name(esp_err_t err);

#endif
