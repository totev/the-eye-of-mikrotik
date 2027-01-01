#include "wifi_status.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_err.h"

extern const lv_font_t lv_font_roboto_26_ascii;
extern const lv_font_t lv_font_roboto_20_ascii;
static const lv_font_t *WIFI_STATUS_VALUE_FONT = &lv_font_roboto_26_ascii;
static const lv_font_t *WIFI_STATUS_TEXT_FONT = &lv_font_roboto_20_ascii;

/* Truncate an SSID to max_len chars with "..." so a detail line stays
 * on one row at 20 px in a 224 px label. ASCII only: the Roboto asset
 * has no ellipsis glyph. Empty SSIDs become "(unset)". */
static void wifi_status_trunc(char *dst, size_t dst_size, const char *ssid, size_t max_len) {
  if (ssid == NULL || ssid[0] == '\0') {
    snprintf(dst, dst_size, "(unset)");
    return;
  }
  size_t len = strlen(ssid);
  if (len <= max_len) {
    snprintf(dst, dst_size, "%s", ssid);
  } else {
    if (max_len > 3) {
      memcpy(dst, ssid, max_len - 3);
      strcpy(dst + (max_len - 3), "...");
    } else {
      snprintf(dst, dst_size, "%s", ssid);
    }
  }
}

wifi_status_ctx_t *wifi_status_init(void) {
  wifi_status_ctx_t *ctx = (wifi_status_ctx_t *)calloc(1, sizeof(wifi_status_ctx_t));
  if (ctx == NULL) {
    return NULL;
  }

  ctx->screen = lv_scr_act();
  lv_obj_clean(ctx->screen);
  lv_obj_set_style_bg_color(ctx->screen, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(ctx->screen, LV_OPA_COVER, 0);

  ctx->label_title = lv_label_create(ctx->screen);
  if (ctx->label_title == NULL) {
    goto fail;
  }
  lv_label_set_text(ctx->label_title, "NETWORK");
  lv_obj_align(ctx->label_title, LV_ALIGN_CENTER, 0, -64);
  lv_obj_set_style_bg_color(ctx->label_title, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(ctx->label_title, LV_OPA_COVER, 0);
  lv_obj_set_style_text_color(ctx->label_title, lv_color_white(), 0);
  lv_obj_set_style_text_font(ctx->label_title, WIFI_STATUS_TEXT_FONT, 0);

  ctx->label_state = lv_label_create(ctx->screen);
  if (ctx->label_state == NULL) {
    goto fail;
  }
  lv_label_set_text(ctx->label_state, "Connecting...");
  lv_obj_align(ctx->label_state, LV_ALIGN_CENTER, 0, -10);
  lv_obj_set_style_bg_color(ctx->label_state, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(ctx->label_state, LV_OPA_COVER, 0);
  lv_obj_set_style_text_color(ctx->label_state, lv_color_make(0, 220, 255), 0);
  lv_obj_set_style_text_font(ctx->label_state, WIFI_STATUS_VALUE_FONT, 0);
  lv_obj_set_style_text_align(ctx->label_state, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_width(ctx->label_state, 224);
  lv_label_set_long_mode(ctx->label_state, LV_LABEL_LONG_WRAP);

  ctx->label_details = lv_label_create(ctx->screen);
  if (ctx->label_details == NULL) {
    goto fail;
  }
  /* One wrapping label below the state: absolute per-line Y offsets
   * overlapped whenever a line wrapped, so stack lines in one object. */
  lv_obj_align(ctx->label_details, LV_ALIGN_BOTTOM_MID, 0, -8);
  lv_obj_set_style_bg_opa(ctx->label_details, LV_OPA_TRANSP, 0);
  lv_obj_set_style_text_color(ctx->label_details, lv_color_white(), 0);
  lv_obj_set_style_text_font(ctx->label_details, WIFI_STATUS_TEXT_FONT, 0);
  lv_obj_set_style_text_align(ctx->label_details, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_width(ctx->label_details, 224);
  lv_obj_set_style_text_line_space(ctx->label_details, 4, 0);
  lv_label_set_long_mode(ctx->label_details, LV_LABEL_LONG_WRAP);

  return ctx;

fail:
  lv_obj_clean(ctx->screen);
  free(ctx);
  return NULL;
}

void wifi_status_update(wifi_status_ctx_t *ctx, const router_dash_wifi_status_t *wifi,
                        bool mikrotik_configured, bool mikrotik_ready,
                        esp_err_t mikrotik_last_error, uint32_t mikrotik_backoff_ms,
                        bool showing_success_summary) {
  if (ctx == NULL || wifi == NULL) {
    return;
  }

  char details[200];
  char details_ssid[24];

  if (!wifi->connected) {

    if (wifi->state == ROUTER_DASH_WIFI_STATE_RETRY_WAIT) {
      lv_label_set_text(ctx->label_state, "Retrying Wi-Fi");
      wifi_status_trunc(details_ssid, sizeof(details_ssid), wifi->ssid, 15);
      snprintf(details, sizeof(details), "SSID: %s\nAttempt %d, next in %lu s\nReason: %s (%d)",
               details_ssid, wifi->reconnect_attempt + 1,
               (unsigned long)(wifi->retry_delay_ms / 1000),
               router_dash_wifi_disconnect_reason_to_string(wifi->disconnect_reason),
               wifi->disconnect_reason);
    } else {
      lv_label_set_text(ctx->label_state, "Connecting Wi-Fi");
      wifi_status_trunc(details_ssid, sizeof(details_ssid), wifi->ssid, 15);
      snprintf(details, sizeof(details), "SSID: %s\nState: %s\nWaiting for handshake and IP...",
               details_ssid, router_dash_wifi_state_to_string(wifi->state));
    }
  } else if (showing_success_summary) {

    lv_label_set_text(ctx->label_state, "Wi-Fi Ready");
    wifi_status_trunc(details_ssid, sizeof(details_ssid), wifi->ssid, 10);
    snprintf(details, sizeof(details), "%s\nRSSI %d dBm\nIP: %s\n", details_ssid, wifi->rssi_dbm,
             wifi->ip[0] != '\0' ? wifi->ip : "pending");
    if (!mikrotik_configured) {
      strncat(details, "MikroTik not configured", sizeof(details) - strlen(details) - 1);
    } else if (!mikrotik_ready) {
      if (mikrotik_last_error == ESP_OK) {
        char tail[80];
        snprintf(tail, sizeof(tail), "Checking router on %lu ms cadence...",
                 (unsigned long)mikrotik_backoff_ms);
        strncat(details, tail, sizeof(details) - strlen(details) - 1);
      } else {
        char tail[80];
        snprintf(tail, sizeof(tail), "Router probe pending: %s",
                 esp_err_to_name(mikrotik_last_error));
        strncat(details, tail, sizeof(details) - strlen(details) - 1);
      }
    } else {
      strncat(details, "Router ready", sizeof(details) - strlen(details) - 1);
    }
  } else {

    lv_label_set_text(ctx->label_state, "Checking Router");
    wifi_status_trunc(details_ssid, sizeof(details_ssid), wifi->ssid, 12);
    snprintf(details, sizeof(details), "Wi-Fi %s, IP %s\n", details_ssid,
             wifi->ip[0] != '\0' ? wifi->ip : "pending");
    if (!mikrotik_configured) {
      strncat(details, "MikroTik host not configured", sizeof(details) - strlen(details) - 1);
    } else if (mikrotik_ready) {
      strncat(details, "Router traffic stream healthy\nLaunching dashboard...",
              sizeof(details) - strlen(details) - 1);
    } else {
      char tail[80];
      snprintf(tail, sizeof(tail), "Router probe retry in %lu s\nError: %s",
               (unsigned long)(mikrotik_backoff_ms / 1000),
               mikrotik_last_error == ESP_OK ? "no sample yet"
                                             : esp_err_to_name(mikrotik_last_error));
      strncat(details, tail, sizeof(details) - strlen(details) - 1);
    }
  }

  lv_label_set_text(ctx->label_details, details);
}

void wifi_status_cleanup(wifi_status_ctx_t *ctx) {
  if (ctx == NULL) {
    return;
  }

  if (ctx->screen != NULL) {
    lv_obj_clean(ctx->screen);
  }
  free(ctx);
}
