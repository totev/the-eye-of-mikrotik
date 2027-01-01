#include "mikrotik_data.h"

#include <stdio.h>
#include <stdlib.h>

static int failures;

#define CHECK(cond)                                                                                \
  do {                                                                                             \
    if (!(cond)) {                                                                                 \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                       \
      failures++;                                                                                  \
    }                                                                                              \
  } while (0)

int main(void) {
  bandwidth_display_t d;

  d = scale_bandwidth(0);
  CHECK(d.unit == UNIT_KBPS && d.value == 0.0);

  d = scale_bandwidth(500000ULL); /* 500 Kbps */
  CHECK(d.unit == UNIT_KBPS && d.value == 500.0);

  d = scale_bandwidth(999999ULL); /* just under 1 Mbps */
  CHECK(d.unit == UNIT_KBPS);

  d = scale_bandwidth(1000000ULL); /* exactly 1 Mbps */
  CHECK(d.unit == UNIT_MBPS && d.value == 1.0);

  d = scale_bandwidth(150000000ULL);
  CHECK(d.unit == UNIT_MBPS && d.value == 150.0);

  d = scale_bandwidth(999999999ULL); /* just under 1 Gbps */
  CHECK(d.unit == UNIT_MBPS);

  d = scale_bandwidth(1000000000ULL); /* exactly 1 Gbps */
  CHECK(d.unit == UNIT_GBPS && d.value == 1.0);

  d = scale_bandwidth(2500000000ULL);
  CHECK(d.unit == UNIT_GBPS && d.value == 2.5);

  if (failures) {
    printf("%d check(s) failed\n", failures);
    return EXIT_FAILURE;
  }
  printf("mikrotik_data: all checks passed\n");
  return EXIT_SUCCESS;
}
