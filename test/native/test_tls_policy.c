#include "tls_policy.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(cond)                                                                                \
  do {                                                                                             \
    if (!(cond)) {                                                                                 \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                       \
      failures++;                                                                                  \
    }                                                                                              \
  } while (0)

static const uint8_t k_pem[] = "-----BEGIN CERTIFICATE-----\nMIIB\n-----END CERTIFICATE-----\n";
static const uint8_t k_pem_nul[] =
    "-----BEGIN CERTIFICATE-----\nMIIB\n-----END CERTIFICATE-----\n\0";
static const uint8_t k_nul_only[] = {0, 0, 0};
static const uint8_t k_garbage[] = "not a pem";

static router_dash_tls_mode_t decide(uint16_t port, int insecure, int allow_insec, int allow_plain,
                                     const uint8_t *ca, size_t ca_len) {
  return router_dash_tls_policy_decide(port, insecure, allow_insec, allow_plain, ca, ca_len);
}

int main(void) {
  CHECK(router_dash_ca_is_usable(k_pem, sizeof(k_pem) - 1));
  CHECK(router_dash_ca_is_usable(k_pem_nul, sizeof(k_pem_nul) - 1)); /* trailing NUL retained */
  CHECK(!router_dash_ca_is_usable(NULL, 0));
  CHECK(!router_dash_ca_is_usable(k_pem, 0));
  CHECK(!router_dash_ca_is_usable(k_nul_only, sizeof(k_nul_only)));
  CHECK(!router_dash_ca_is_usable(k_garbage, sizeof(k_garbage) - 1));
  CHECK(decide(8729, 0, 0, 0, k_pem, sizeof(k_pem) - 1) == ROUTER_DASH_TLS_VERIFY);
  CHECK(decide(8729, 0, 0, 0, k_pem_nul, sizeof(k_pem_nul) - 1) == ROUTER_DASH_TLS_VERIFY);
  CHECK(decide(8729, 0, 0, 0, k_nul_only, sizeof(k_nul_only)) == ROUTER_DASH_TLS_REJECT);
  CHECK(decide(8729, 0, 0, 0, NULL, 0) == ROUTER_DASH_TLS_REJECT);
  CHECK(decide(8729, 0, 0, 0, k_garbage, sizeof(k_garbage) - 1) == ROUTER_DASH_TLS_REJECT);
  CHECK(decide(8729, 1, 1, 0, NULL, 0) == ROUTER_DASH_TLS_INSECURE);
  CHECK(decide(8729, 1, 0, 0, k_pem, sizeof(k_pem) - 1) == ROUTER_DASH_TLS_REJECT);
  CHECK(decide(8728, 0, 0, 1, NULL, 0) == ROUTER_DASH_TLS_PLAIN);
  CHECK(decide(8728, 0, 0, 0, k_pem, sizeof(k_pem) - 1) == ROUTER_DASH_TLS_REJECT);
  CHECK(decide(443, 0, 0, 1, k_pem, sizeof(k_pem) - 1) == ROUTER_DASH_TLS_REJECT);
  CHECK(decide(0, 0, 0, 1, k_pem, sizeof(k_pem) - 1) == ROUTER_DASH_TLS_REJECT);
  if (failures) {
    printf("%d check(s) failed\n", failures);
    return EXIT_FAILURE;
  }
  printf("tls_policy: all checks passed\n");
  return EXIT_SUCCESS;
}
