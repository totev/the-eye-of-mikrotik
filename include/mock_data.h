#ifndef MOCK_DATA_H
#define MOCK_DATA_H

#include "mikrotik_data.h"

/**
 * Mock data generator state - produces realistic bandwidth fluctuations
 * using a random walk algorithm
 */
typedef struct {
  uint64_t current_rx;
  uint64_t current_tx;
  uint64_t min_bandwidth;
  uint64_t max_bandwidth;
  int iteration;
} mock_generator_t;

/**
 * Initialize mock data generator
 * @param gen: pointer to mock_generator_t
 * @param min_bps: minimum bandwidth to generate (e.g., 1 Mbps = 1e6)
 * @param max_bps: maximum bandwidth to generate (e.g., 100 Mbps = 1e8)
 */
void mock_init(mock_generator_t *gen, uint64_t min_bps, uint64_t max_bps);

/**
 * Generate next mock traffic sample using random walk
 * @param gen: pointer to mock_generator_t
 * @param data: output traffic data structure
 */
void mock_generate(mock_generator_t *gen, mikrotik_traffic_t *data);

#endif /* MOCK_DATA_H */
