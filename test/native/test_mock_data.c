#include "mock_data.h"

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
  mock_generator_t gen;
  mikrotik_traffic_t data = {0};
  const uint64_t min_bps = 1000000ULL;
  const uint64_t max_bps = 1000000000ULL;

  mock_init(NULL, min_bps, max_bps);
  mock_init(&gen, min_bps, max_bps);
  CHECK(gen.iteration == 0);
  CHECK(gen.min_bandwidth == min_bps);
  CHECK(gen.max_bandwidth == max_bps);
  CHECK(gen.current_rx == (min_bps + max_bps) / 2);
  CHECK(gen.current_tx == (min_bps + max_bps) / 2);

  /* Every sample stays inside [min, max] and advances the iteration. */
  for (int i = 0; i < 200; i++) {
    mock_generate(&gen, &data);
    CHECK(data.rx_bits_per_second >= min_bps && data.rx_bits_per_second <= max_bps);
    CHECK(data.tx_bits_per_second >= min_bps && data.tx_bits_per_second <= max_bps);
    CHECK(gen.iteration == i + 1);
  }

  mock_generate(NULL, &data);
  mock_generate(&gen, NULL);

  if (failures) {
    printf("%d check(s) failed\n", failures);
    return EXIT_FAILURE;
  }
  printf("mock_data: all checks passed\n");
  return EXIT_SUCCESS;
}
