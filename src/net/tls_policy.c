#include "tls_policy.h"

#include <string.h>

int router_dash_ca_is_usable(const uint8_t *data, size_t len) {
  if (data == NULL || len == 0) {
    return 0;
  }
  /* Ignore trailing NUL terminators for the emptiness check. */
  size_t effective = len;
  while (effective > 0 && data[effective - 1] == 0) {
    effective--;
  }
  if (effective == 0) {
    return 0;
  }
  static const char marker[] = "-----BEGIN";
  const size_t marker_len = sizeof(marker) - 1;
  for (size_t i = 0; i + marker_len <= effective; i++) {
    if (memcmp(data + i, marker, marker_len) == 0) {
      return 1;
    }
  }
  return 0;
}

router_dash_tls_mode_t router_dash_tls_policy_decide(uint16_t port, int tls_insecure,
                                                     int allow_insecure, int allow_plaintext,
                                                     const uint8_t *ca, size_t ca_len) {
  if (port == 8728) {
    return allow_plaintext ? ROUTER_DASH_TLS_PLAIN : ROUTER_DASH_TLS_REJECT;
  }
  if (port != 8729) {
    return ROUTER_DASH_TLS_REJECT;
  }
  if (tls_insecure) {
    return allow_insecure ? ROUTER_DASH_TLS_INSECURE : ROUTER_DASH_TLS_REJECT;
  }
  return router_dash_ca_is_usable(ca, ca_len) ? ROUTER_DASH_TLS_VERIFY : ROUTER_DASH_TLS_REJECT;
}
