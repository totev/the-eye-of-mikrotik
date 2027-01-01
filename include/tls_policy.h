#ifndef TLS_POLICY_H
#define TLS_POLICY_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
  ROUTER_DASH_TLS_REJECT = 0,
  ROUTER_DASH_TLS_VERIFY,
  ROUTER_DASH_TLS_INSECURE,
  ROUTER_DASH_TLS_PLAIN,
} router_dash_tls_mode_t;

/* True only for non-empty, non-NUL-only PEM data. A single trailing NUL
 * (added by EMBED_TXTFILES) does not make data unusable. */
int router_dash_ca_is_usable(const uint8_t *data, size_t len);

/* Fail closed: only 8728 (explicit plaintext opt-in) and 8729
 * (usable CA, or explicit insecure opt-in) are accepted. */
router_dash_tls_mode_t router_dash_tls_policy_decide(uint16_t port, int tls_insecure,
                                                     int allow_insecure, int allow_plaintext,
                                                     const uint8_t *ca, size_t ca_len);

#endif
