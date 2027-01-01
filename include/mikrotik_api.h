#ifndef MIKROTIK_API_H
#define MIKROTIK_API_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "mikrotik_data.h"

#ifdef __cplusplus
extern "C" {
#endif

/* RouterOS binary API (port 8728 plain / 8729 api-ssl).
 * See docs/mikrotik-api-7.26.txt (manual.mikrotik.com, RouterOS 7.26).
 *
 * One login, then /interface/monitor-traffic streams a !re sentence
 * per sample until the connection ends. No polling, no per-sample
 * TLS handshake. */
typedef struct {
  const char *host;
  const char *username;
  const char *password;
  const char *interface_name;
  bool tls_insecure;       /* Request disabled verification; needs allow_insecure_tls */
  bool allow_insecure_tls; /* Build-time gate */
  bool allow_plaintext;    /* Build-time gate for port 8728 */
  uint16_t port;           /* 8729 for api-ssl, 8728 for plain API */
  int timeout_ms;          /* TCP/TLS connect timeout */
} router_dash_mikrotik_api_config_t;

typedef void (*router_dash_mikrotik_api_sample_cb)(const mikrotik_traffic_t *traffic,
                                                   void *user_data);

/* Blocking stream: connects, logs in, then invokes cb for every
 * monitor-traffic sample. Returns when the stream ends (disconnect,
 * !trap, !fatal) so the caller can reconnect with backoff. */
esp_err_t router_dash_mikrotik_api_stream(const router_dash_mikrotik_api_config_t *config,
                                          router_dash_mikrotik_api_sample_cb cb, void *user_data);

#ifdef __cplusplus
}
#endif

#endif
