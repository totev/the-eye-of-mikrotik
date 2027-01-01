#include "mock_data.h"
#include <stdlib.h>
#include <math.h>

#ifdef ESP_PLATFORM
#include "esp_random.h"
#include "esp_timer.h"
#else
#include <time.h>
#endif

void mock_init(mock_generator_t *gen, uint64_t min_bps, uint64_t max_bps) {
  if (!gen) {
    return;
  }

  gen->min_bandwidth = min_bps;
  gen->max_bandwidth = max_bps;
  gen->current_rx = (min_bps + max_bps) / 2; /* Start at middle */
  gen->current_tx = (min_bps + max_bps) / 2;
  gen->iteration = 0;

#ifndef ESP_PLATFORM
  srand((unsigned int)time(NULL));
#endif
}

/**
 * Random walk step - returns value with +/- 10% random change, clamped to bounds
 */
static uint64_t random_walk_step(uint64_t current, uint64_t min, uint64_t max) {
  /* Random change: -10% to +10% */
#ifdef ESP_PLATFORM
  double change_factor = 0.9 + (esp_random() % 21) / 100.0; /* 0.9 to 1.1 */
#else
  double change_factor = 0.9 + (rand() % 21) / 100.0; /* 0.9 to 1.1 */
#endif

  uint64_t next = (uint64_t)(current * change_factor);

  /* Clamp to [min, max] */
  if (next < min)
    next = min;
  if (next > max)
    next = max;

  return next;
}

void mock_generate(mock_generator_t *gen, mikrotik_traffic_t *data) {
  if (!gen || !data) {
    return;
  }

  /* Update RX and TX using random walk */
  gen->current_rx = random_walk_step(gen->current_rx, gen->min_bandwidth, gen->max_bandwidth);
  gen->current_tx = random_walk_step(gen->current_tx, gen->min_bandwidth, gen->max_bandwidth);

  /* Fill data structure */
  data->rx_bits_per_second = gen->current_rx;
  data->tx_bits_per_second = gen->current_tx;
  data->fp_rx_bits_per_second = gen->current_rx; /* Fast-path mirrors main for now */
  data->fp_tx_bits_per_second = gen->current_tx;
#ifdef ESP_PLATFORM
  data->timestamp = (uint64_t)(esp_timer_get_time() / 1000000ULL);
#else
  data->timestamp = time(NULL);
#endif

  gen->iteration++;
}
