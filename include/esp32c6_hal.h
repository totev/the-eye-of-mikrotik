#ifndef ESP32C6_HAL_H
#define ESP32C6_HAL_H

#include <stdint.h>

#include "esp_err.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  esp_lcd_panel_io_handle_t io_handle;
  esp_lcd_panel_handle_t panel_handle;
  lv_display_t *lvgl_display;
} router_dash_display_t;

/*
 * Bring up core ESP-IDF services and GC9A01 display panel.
 * This does not yet wire LVGL flush callbacks.
 */
esp_err_t router_dash_hal_init(router_dash_display_t *display);

/*
 * Display smoke test: fills the panel with a solid RGB565 color.
 */
esp_err_t router_dash_hal_fill_screen(router_dash_display_t *display, uint16_t rgb565);

/*
 * Draws a 4-quadrant RGB565 test pattern to validate orientation and color channels.
 * TL=Red, TR=Green, BL=Blue, BR=White.
 */
esp_err_t router_dash_hal_draw_test_pattern(router_dash_display_t *display);

/*
 * Initialize LVGL via esp_lvgl_port and bind the GC9A01 panel.
 * The port owns the draw buffers and calls lv_display_flush_ready()
 * from the panel IO on_color_trans_done callback, so the buffer is
 * never reused while SPI DMA is still reading it.
 */
esp_err_t router_dash_hal_init_lvgl(router_dash_display_t *display);

#ifdef __cplusplus
}
#endif

#endif
