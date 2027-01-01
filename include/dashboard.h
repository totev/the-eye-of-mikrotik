#ifndef DASHBOARD_H
#define DASHBOARD_H

#include "lvgl.h"
#include "mikrotik_data.h"

/**
 * Dashboard context - holds all dashboard UI state
 *
 * Design (AmpliFi HD Style):
 * - Central vertical stack: SPEED label (top) -> RX value -> TX value -> Unit label (bottom)
 * - Single thick split ring around perimeter: left half (RX/download), right half (TX/upload)
 * - Each half fills from 0 to 100 percent relative to per-direction max bandwidth
 */
typedef struct {
  lv_obj_t *screen;
  lv_obj_t *arc_rx;          /* Left half-ring - RX throughput (download) */
  lv_obj_t *arc_tx;          /* Right half-ring - TX throughput (upload) */
  lv_obj_t *label_title;     /* "SPEED" label at top */
  lv_obj_t *label_rx_value;  /* RX speed display (large, centered) */
  lv_obj_t *label_tx_value;  /* TX speed display (large, centered) */
  lv_obj_t *label_rx_unit;   /* Unit label at bottom (Kbps/Mbps/Gbps) */
  lv_obj_t *label_tx_unit;   /* Unused - kept for struct compatibility */
  uint64_t max_download_bps; /* Maximum download bandwidth for RX arc scaling */
  uint64_t max_upload_bps;   /* Maximum upload bandwidth for TX arc scaling */
} dashboard_ctx_t;

/**
 * Initialize the dashboard UI
 * @param max_download_bps: maximum expected download bandwidth (used for RX arc)
 * @param max_upload_bps: maximum expected upload bandwidth (used for TX arc)
 * @return: pointer to dashboard context, NULL on failure
 */
dashboard_ctx_t *dashboard_init(uint64_t max_download_bps, uint64_t max_upload_bps);

/**
 * Update dashboard with new traffic data
 * @param ctx: dashboard context
 * @param data: traffic data from MikroTik
 */
void dashboard_update(dashboard_ctx_t *ctx, const mikrotik_traffic_t *data);

/**
 * Clean up dashboard resources
 * @param ctx: dashboard context
 */
void dashboard_cleanup(dashboard_ctx_t *ctx);

#endif /* DASHBOARD_H */
