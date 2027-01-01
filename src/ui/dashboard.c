#include "dashboard.h"
#include "hardware_config.h"
#include "signal_processing.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Internal state for smoothing */
typedef struct {
  moving_average_t rx_filter;
  moving_average_t tx_filter;
} dashboard_filters_t;

static dashboard_filters_t g_filters = {0};

#if ROUTER_DASH_UI_USE_ROBOTO_VALUE_FONT
extern const lv_font_t lv_font_roboto_42_ascii;
extern const lv_font_t lv_font_roboto_22_ascii;
#define ROUTER_DASH_VALUE_FONT (&lv_font_roboto_42_ascii)
#define ROUTER_DASH_TEXT_FONT (&lv_font_roboto_22_ascii)
#elif LV_FONT_MONTSERRAT_36
#define ROUTER_DASH_VALUE_FONT (&lv_font_montserrat_36)
#define ROUTER_DASH_TEXT_FONT (&lv_font_montserrat_20)
#elif LV_FONT_MONTSERRAT_32
#define ROUTER_DASH_VALUE_FONT (&lv_font_montserrat_32)
#define ROUTER_DASH_TEXT_FONT (&lv_font_montserrat_20)
#elif LV_FONT_MONTSERRAT_30
#define ROUTER_DASH_VALUE_FONT (&lv_font_montserrat_30)
#define ROUTER_DASH_TEXT_FONT (&lv_font_montserrat_20)
#elif LV_FONT_MONTSERRAT_26
#define ROUTER_DASH_VALUE_FONT (&lv_font_montserrat_26)
#define ROUTER_DASH_TEXT_FONT (&lv_font_montserrat_20)
#else
#define ROUTER_DASH_VALUE_FONT LV_FONT_DEFAULT
#define ROUTER_DASH_TEXT_FONT LV_FONT_DEFAULT
#endif

#if LV_FONT_MONTSERRAT_22
#define ROUTER_DASH_LABEL_FONT (&lv_font_montserrat_22)
#elif LV_FONT_MONTSERRAT_20
#define ROUTER_DASH_LABEL_FONT (&lv_font_montserrat_20)
#elif LV_FONT_MONTSERRAT_18
#define ROUTER_DASH_LABEL_FONT (&lv_font_montserrat_18)
#elif LV_FONT_MONTSERRAT_16
#define ROUTER_DASH_LABEL_FONT (&lv_font_montserrat_16)
#elif LV_FONT_MONTSERRAT_14
#define ROUTER_DASH_LABEL_FONT (&lv_font_montserrat_14)
#else
#define ROUTER_DASH_LABEL_FONT LV_FONT_DEFAULT
#endif

#define ROUTER_DASH_SPLIT_GAP_DEG 3

/* Layout constants - change these to tune the visual without touching object code */
#define DASH_ARC_SIZE 236
#define DASH_ARC_WIDTH 22
#define DASH_LABEL_TITLE_Y (-62)
#define DASH_LABEL_GLYPH_RX_X (-78)
#define DASH_LABEL_GLYPH_RX_Y (-24)
#define DASH_LABEL_VALUE_RX_Y (-24)
#define DASH_LABEL_GLYPH_TX_X (-78)
#define DASH_LABEL_GLYPH_TX_Y 24
#define DASH_LABEL_VALUE_TX_Y 24
#define DASH_LABEL_UNIT_Y 68

#define BPS_PER_KBPS 1000.0
#define BPS_PER_MBPS 1000000.0
#define BPS_PER_GBPS 1000000000.0

/* Anti-aliasing blends glyph/arc edge pixels with what is underneath.
 * Keep an opaque black layer under every element so edges blend toward
 * black, never toward a stale glyph or arc segment left in the buffer. */
static void dashboard_set_opaque_black(lv_obj_t *obj) {
  lv_obj_set_style_bg_color(obj, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
}

static const char *get_unit_string(bandwidth_unit_t unit) {
  switch (unit) {
  case UNIT_KBPS:
    return "Kbps";
  case UNIT_MBPS:
    return "Mbps";
  case UNIT_GBPS:
    return "Gbps";
  default:
    return "?";
  }
}

static int calculate_arc_percent(uint64_t value, uint64_t max_bandwidth) {
  if (max_bandwidth == 0) {
    return 0;
  }

  int percent = (int)((value * 100) / max_bandwidth);
  if (percent > 100) {
    percent = 100;
  }

  return percent;
}

/* Use one shared unit across both rows per frame for unambiguous display. */
static bandwidth_unit_t choose_shared_unit(const mikrotik_traffic_t *data) {
  uint64_t dominant_bps = data->rx_bits_per_second;
  if (data->tx_bits_per_second > dominant_bps) {
    dominant_bps = data->tx_bits_per_second;
  }

  if (dominant_bps >= (uint64_t)BPS_PER_GBPS) {
    return UNIT_GBPS;
  }
  if (dominant_bps >= (uint64_t)BPS_PER_MBPS) {
    return UNIT_MBPS;
  }
  return UNIT_KBPS;
}

static double convert_bps_to_unit(uint64_t bits_per_second, bandwidth_unit_t unit) {
  switch (unit) {
  case UNIT_GBPS:
    return (double)bits_per_second / BPS_PER_GBPS;
  case UNIT_MBPS:
    return (double)bits_per_second / BPS_PER_MBPS;
  case UNIT_KBPS:
  default:
    return (double)bits_per_second / BPS_PER_KBPS;
  }
}

dashboard_ctx_t *dashboard_init(uint64_t max_download_bps, uint64_t max_upload_bps) {
  dashboard_ctx_t *ctx = (dashboard_ctx_t *)malloc(sizeof(dashboard_ctx_t));
  if (!ctx) {
    return NULL;
  }

  memset(ctx, 0, sizeof(dashboard_ctx_t));
  ctx->max_download_bps = max_download_bps;
  ctx->max_upload_bps = max_upload_bps;

  if (ma_init(&g_filters.rx_filter, 5) != 0 || ma_init(&g_filters.tx_filter, 5) != 0) {
    free(ctx);
    return NULL;
  }

  ctx->screen = lv_scr_act();
  lv_obj_set_style_bg_color(ctx->screen, lv_color_black(), 0);

#if ROUTER_DASH_COLOR_TEST
  /* Diagnostic only: four opaque solid rectangles, literal lv_color_make
   * values, no fonts/arcs. label_rx_value stays NULL, which makes
   * dashboard_update() a no-op. */
  static const uint32_t colors[4] = {0xFF0000, 0x00FF00, 0x0000FF, 0xFFFFFF};
  for (int i = 0; i < 4; i++) {
    lv_obj_t *rect = lv_obj_create(ctx->screen);
    lv_obj_set_size(rect, ROUTER_DASH_LCD_H_RES / 2, ROUTER_DASH_LCD_V_RES / 2);
    lv_obj_set_pos(rect, (i % 2) * (ROUTER_DASH_LCD_H_RES / 2),
                   (i / 2) * (ROUTER_DASH_LCD_V_RES / 2));
    lv_obj_set_style_bg_color(rect, lv_color_hex(colors[i]), 0);
    lv_obj_set_style_bg_opa(rect, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(rect, 0, 0);
    lv_obj_set_style_radius(rect, 0, 0);
    lv_obj_clear_flag(rect, LV_OBJ_FLAG_SCROLLABLE);
  }
  return ctx;
#endif

  /* RX (download) - left semicircle */
  ctx->arc_rx = lv_arc_create(ctx->screen);
  if (ctx->arc_rx == NULL) {
    goto fail;
  }
  lv_arc_set_range(ctx->arc_rx, 0, 100);
  /* Angles are absolute (rotation 0): 90 = bottom, 180 = left, 270 = top.
   * REVERSE fills from the top (bg end) downwards through the left side. */
  lv_arc_set_rotation(ctx->arc_rx, 0);
  lv_obj_set_size(ctx->arc_rx, DASH_ARC_SIZE, DASH_ARC_SIZE);
  lv_obj_align(ctx->arc_rx, LV_ALIGN_CENTER, 0, 0);
  lv_obj_remove_flag(ctx->arc_rx, LV_OBJ_FLAG_CLICKABLE);

  /* No opaque widget bg here: arc_tx is created after arc_rx and a full
   * opaque square would cover the download arc entirely. The screen is
   * black and the MAIN track below is OPA_COVER black, so arc edges still
   * blend toward black. */
  /* Track must stay OPA_COVER so a shrinking indicator repaints over its
   * old segment, but pure black so it is invisible against the screen. */
  lv_obj_set_style_arc_color(ctx->arc_rx, lv_color_black(), LV_PART_MAIN);
  lv_obj_set_style_arc_width(ctx->arc_rx, DASH_ARC_WIDTH, LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(ctx->arc_rx, 0, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(ctx->arc_rx, LV_OPA_COVER, LV_PART_MAIN);

  lv_obj_set_style_arc_color(ctx->arc_rx,
                             lv_color_make(ROUTER_DASH_DOWNLOAD_COLOR_R,
                                           ROUTER_DASH_DOWNLOAD_COLOR_G,
                                           ROUTER_DASH_DOWNLOAD_COLOR_B),
                             LV_PART_INDICATOR);
  lv_obj_set_style_arc_width(ctx->arc_rx, DASH_ARC_WIDTH, LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(ctx->arc_rx, 0, LV_PART_INDICATOR);
  lv_obj_set_style_arc_opa(ctx->arc_rx, LV_OPA_COVER, LV_PART_INDICATOR);
  lv_obj_set_style_opa(ctx->arc_rx, LV_OPA_TRANSP, LV_PART_KNOB);

  lv_arc_set_mode(ctx->arc_rx, LV_ARC_MODE_REVERSE);
  lv_arc_set_bg_angles(ctx->arc_rx, 90 + ROUTER_DASH_SPLIT_GAP_DEG,
                       270 - ROUTER_DASH_SPLIT_GAP_DEG);
  lv_arc_set_value(ctx->arc_rx, 0);

  /* TX (upload) - right semicircle */
  ctx->arc_tx = lv_arc_create(ctx->screen);
  if (ctx->arc_tx == NULL) {
    goto fail;
  }
  lv_arc_set_range(ctx->arc_tx, 0, 100);
  /* REVERSE fills from the bottom (bg end) upwards through the right side.
   * bg end < bg start is handled by LVGL (end is taken as end + 360). */
  lv_arc_set_rotation(ctx->arc_tx, 0);
  lv_obj_set_size(ctx->arc_tx, DASH_ARC_SIZE, DASH_ARC_SIZE);
  lv_obj_align(ctx->arc_tx, LV_ALIGN_CENTER, 0, 0);
  lv_obj_remove_flag(ctx->arc_tx, LV_OBJ_FLAG_CLICKABLE);

  lv_obj_set_style_arc_color(ctx->arc_tx, lv_color_black(), LV_PART_MAIN);
  lv_obj_set_style_arc_width(ctx->arc_tx, DASH_ARC_WIDTH, LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(ctx->arc_tx, 0, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(ctx->arc_tx, LV_OPA_COVER, LV_PART_MAIN);

  lv_obj_set_style_arc_color(ctx->arc_tx,
                             lv_color_make(ROUTER_DASH_UPLOAD_COLOR_R, ROUTER_DASH_UPLOAD_COLOR_G,
                                           ROUTER_DASH_UPLOAD_COLOR_B),
                             LV_PART_INDICATOR);
  lv_obj_set_style_arc_width(ctx->arc_tx, DASH_ARC_WIDTH, LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(ctx->arc_tx, 0, LV_PART_INDICATOR);
  lv_obj_set_style_arc_opa(ctx->arc_tx, LV_OPA_COVER, LV_PART_INDICATOR);
  lv_obj_set_style_opa(ctx->arc_tx, LV_OPA_TRANSP, LV_PART_KNOB);

  lv_arc_set_mode(ctx->arc_tx, LV_ARC_MODE_REVERSE);
  lv_arc_set_bg_angles(ctx->arc_tx, 270 + ROUTER_DASH_SPLIT_GAP_DEG,
                       90 - ROUTER_DASH_SPLIT_GAP_DEG);
  lv_arc_set_value(ctx->arc_tx, 0);

  ctx->label_title = lv_label_create(ctx->screen);
  if (ctx->label_title == NULL) {
    goto fail;
  }
  lv_label_set_text(ctx->label_title, "SPEED");
  lv_obj_align(ctx->label_title, LV_ALIGN_CENTER, 0, DASH_LABEL_TITLE_Y);
  dashboard_set_opaque_black(ctx->label_title);
  lv_obj_set_style_text_color(ctx->label_title, lv_color_white(), 0);
  lv_obj_set_style_text_font(ctx->label_title, ROUTER_DASH_TEXT_FONT, 0);
  lv_obj_set_style_text_align(ctx->label_title, LV_TEXT_ALIGN_CENTER, 0);

  lv_obj_t *label_rx_glyph = lv_label_create(ctx->screen);
  if (label_rx_glyph == NULL) {
    goto fail;
  }
  lv_label_set_text(label_rx_glyph, LV_SYMBOL_DOWN);
  lv_obj_align(label_rx_glyph, LV_ALIGN_CENTER, DASH_LABEL_GLYPH_RX_X, DASH_LABEL_GLYPH_RX_Y);
  dashboard_set_opaque_black(label_rx_glyph);
  lv_obj_set_style_text_color(label_rx_glyph,
                              lv_color_make(ROUTER_DASH_DOWNLOAD_COLOR_R,
                                            ROUTER_DASH_DOWNLOAD_COLOR_G,
                                            ROUTER_DASH_DOWNLOAD_COLOR_B),
                              0);
  lv_obj_set_style_text_font(label_rx_glyph, ROUTER_DASH_LABEL_FONT, 0);

  ctx->label_rx_value = lv_label_create(ctx->screen);
  if (ctx->label_rx_value == NULL) {
    goto fail;
  }
  lv_label_set_text(ctx->label_rx_value, "0.0");
  lv_obj_align(ctx->label_rx_value, LV_ALIGN_CENTER, 0, DASH_LABEL_VALUE_RX_Y);
  dashboard_set_opaque_black(ctx->label_rx_value);
  lv_obj_set_style_text_color(ctx->label_rx_value,
                              lv_color_make(ROUTER_DASH_DOWNLOAD_COLOR_R,
                                            ROUTER_DASH_DOWNLOAD_COLOR_G,
                                            ROUTER_DASH_DOWNLOAD_COLOR_B),
                              0);
  lv_obj_set_style_text_font(ctx->label_rx_value, ROUTER_DASH_VALUE_FONT, 0);
#if ROUTER_DASH_UI_USE_ROBOTO_VALUE_FONT
  lv_obj_set_style_text_letter_space(ctx->label_rx_value, 1, 0);
#endif
  lv_obj_set_style_text_align(ctx->label_rx_value, LV_TEXT_ALIGN_CENTER, 0);

  lv_obj_t *label_tx_glyph = lv_label_create(ctx->screen);
  if (label_tx_glyph == NULL) {
    goto fail;
  }
  lv_label_set_text(label_tx_glyph, LV_SYMBOL_UP);
  lv_obj_align(label_tx_glyph, LV_ALIGN_CENTER, DASH_LABEL_GLYPH_TX_X, DASH_LABEL_GLYPH_TX_Y);
  dashboard_set_opaque_black(label_tx_glyph);
  lv_obj_set_style_text_color(label_tx_glyph,
                              lv_color_make(ROUTER_DASH_UPLOAD_COLOR_R, ROUTER_DASH_UPLOAD_COLOR_G,
                                            ROUTER_DASH_UPLOAD_COLOR_B),
                              0);
  lv_obj_set_style_text_font(label_tx_glyph, ROUTER_DASH_LABEL_FONT, 0);

  ctx->label_tx_value = lv_label_create(ctx->screen);
  if (ctx->label_tx_value == NULL) {
    goto fail;
  }
  lv_label_set_text(ctx->label_tx_value, "0.0");
  lv_obj_align(ctx->label_tx_value, LV_ALIGN_CENTER, 0, DASH_LABEL_VALUE_TX_Y);
  dashboard_set_opaque_black(ctx->label_tx_value);
  lv_obj_set_style_text_color(ctx->label_tx_value,
                              lv_color_make(ROUTER_DASH_UPLOAD_COLOR_R, ROUTER_DASH_UPLOAD_COLOR_G,
                                            ROUTER_DASH_UPLOAD_COLOR_B),
                              0);
  lv_obj_set_style_text_font(ctx->label_tx_value, ROUTER_DASH_VALUE_FONT, 0);
#if ROUTER_DASH_UI_USE_ROBOTO_VALUE_FONT
  lv_obj_set_style_text_letter_space(ctx->label_tx_value, 1, 0);
#endif
  lv_obj_set_style_text_align(ctx->label_tx_value, LV_TEXT_ALIGN_CENTER, 0);

  ctx->label_rx_unit = lv_label_create(ctx->screen);
  if (ctx->label_rx_unit == NULL) {
    goto fail;
  }
  lv_label_set_text(ctx->label_rx_unit, "Mbps");
  lv_obj_align(ctx->label_rx_unit, LV_ALIGN_CENTER, 0, DASH_LABEL_UNIT_Y);
  dashboard_set_opaque_black(ctx->label_rx_unit);
  lv_obj_set_style_text_color(ctx->label_rx_unit, lv_color_white(), 0);
  lv_obj_set_style_text_font(ctx->label_rx_unit, ROUTER_DASH_TEXT_FONT, 0);
  lv_obj_set_style_text_align(ctx->label_rx_unit, LV_TEXT_ALIGN_CENTER, 0);

  return ctx;

fail:
  lv_obj_clean(ctx->screen);
  ma_free(&g_filters.rx_filter);
  ma_free(&g_filters.tx_filter);
  free(ctx);
  return NULL;
}

void dashboard_update(dashboard_ctx_t *ctx, const mikrotik_traffic_t *data) {
  if (!ctx || !data || ctx->label_rx_value == NULL) {
    return; /* Color-test mode: rectangles only. */
  }

  bandwidth_unit_t shared_unit = choose_shared_unit(data);
  double rx_value_shared = convert_bps_to_unit(data->rx_bits_per_second, shared_unit);
  double tx_value_shared = convert_bps_to_unit(data->tx_bits_per_second, shared_unit);

  double rx_smoothed = ma_update(&g_filters.rx_filter, rx_value_shared);
  double tx_smoothed = ma_update(&g_filters.tx_filter, tx_value_shared);

  int rx_percent = calculate_arc_percent(data->rx_bits_per_second, ctx->max_download_bps);
  lv_arc_set_value(ctx->arc_rx, rx_percent);

  int tx_percent = calculate_arc_percent(data->tx_bits_per_second, ctx->max_upload_bps);
  lv_arc_set_value(ctx->arc_tx, tx_percent);

  char rx_str[20];
  snprintf(rx_str, sizeof(rx_str), "%.1f", rx_smoothed);
  lv_label_set_text(ctx->label_rx_value, rx_str);

  char tx_str[20];
  if (tx_smoothed > 0.0 && tx_smoothed < 1.0) {
    snprintf(tx_str, sizeof(tx_str), "%.2f", tx_smoothed);
  } else {
    snprintf(tx_str, sizeof(tx_str), "%.1f", tx_smoothed);
  }
  lv_label_set_text(ctx->label_tx_value, tx_str);

  lv_label_set_text(ctx->label_rx_unit, get_unit_string(shared_unit));
}

void dashboard_cleanup(dashboard_ctx_t *ctx) {
  if (!ctx) {
    return;
  }

  ma_free(&g_filters.rx_filter);
  ma_free(&g_filters.tx_filter);

  if (ctx->screen != NULL) {
    lv_obj_clean(ctx->screen);
  }

  free(ctx);
}
