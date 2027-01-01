#ifndef MIKROTIK_DATA_H
#define MIKROTIK_DATA_H

#include <stdint.h>
#include <time.h>

/**
 * Data Schema - Mirrors MikroTik /rest/interface/monitor-traffic endpoint
 */
typedef struct {
  uint64_t rx_bits_per_second;
  uint64_t tx_bits_per_second;
  uint64_t fp_rx_bits_per_second; /* Fast-path RX */
  uint64_t fp_tx_bits_per_second; /* Fast-path TX */
  time_t timestamp;
} mikrotik_traffic_t;

/**
 * Unit scaling levels for display
 */
typedef enum {
  UNIT_KBPS, /* < 1000 Kbps */
  UNIT_MBPS, /* 1 Mbps - 999 Mbps */
  UNIT_GBPS  /* >= 1000 Mbps */
} bandwidth_unit_t;

/**
 * Display-friendly bandwidth structure
 */
typedef struct {
  double value;
  bandwidth_unit_t unit;
} bandwidth_display_t;

/* Function declarations */
bandwidth_display_t scale_bandwidth(uint64_t bits_per_second);

#endif /* MIKROTIK_DATA_H */
