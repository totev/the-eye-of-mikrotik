#include "mikrotik_data.h"

/**
 * Scale bandwidth bits-per-second to human-readable format
 * Logic:
 * < 1,000 Kbps (1,000,000 bps) -> display as Kbps
 * 1 Mbps - 999 Mbps (1e6 - 999e6) -> display as Mbps
 * >= 1000 Mbps (1e9 bps) -> display as Gbps
 */
#define BPS_PER_KBPS 1000ULL
#define BPS_PER_MBPS 1000000ULL
#define BPS_PER_GBPS 1000000000ULL

bandwidth_display_t scale_bandwidth(uint64_t bits_per_second) {
  bandwidth_display_t result = {0};

  if (bits_per_second < BPS_PER_MBPS) {
    /* Display in Kbps */
    result.value = (double)(bits_per_second / BPS_PER_KBPS);
    result.unit = UNIT_KBPS;
  } else if (bits_per_second < (BPS_PER_GBPS)) {
    /* Display in Mbps */
    result.value = (double)(bits_per_second / BPS_PER_KBPS) / 1000.0;
    result.unit = UNIT_MBPS;
  } else {
    /* Display in Gbps */
    result.value = (double)(bits_per_second / BPS_PER_MBPS) / 1000.0;
    result.unit = UNIT_GBPS;
  }

  return result;
}
