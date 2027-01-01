#include "esp32c6_hal.h"

#include <stdbool.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_event.h"
#include "esp_lcd_gc9a01.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "nvs_flash.h"

#include "hardware_config.h"

static const char *TAG = "router_dash_hal";

/* File-scope line buffer shared by smoke-test functions (avoids per-call stack allocation) */
static uint16_t s_line_buf[ROUTER_DASH_LCD_H_RES];

esp_err_t router_dash_hal_init(router_dash_display_t *display) {
  ESP_RETURN_ON_FALSE(display != NULL, ESP_ERR_INVALID_ARG, TAG, "display is NULL");
  memset(display, 0, sizeof(*display));

  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    err = nvs_flash_init();
  }
  ESP_RETURN_ON_ERROR(err, TAG, "nvs init failed");

  err = esp_event_loop_create_default();
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
    ESP_RETURN_ON_ERROR(err, TAG, "event loop init failed");
  }

  /* GC9A01 supports SPI mode 0 (CPOL=0, CPHA=0) and mode 3 (CPOL=1, CPHA=1).
   * The esp_lcd_panel_io_spi_config_t.spi_mode is set to 0 below which matches
   * the default power-on state of the controller. Verify with oscilloscope if
   * your module behaves unexpectedly. */
  spi_bus_config_t buscfg = {
      .sclk_io_num = ROUTER_DASH_PIN_LCD_SCL,
      .mosi_io_num = ROUTER_DASH_PIN_LCD_SDA,
      .miso_io_num = -1,
      .quadwp_io_num = -1,
      .quadhd_io_num = -1,
      .max_transfer_sz = ROUTER_DASH_LCD_H_RES * 40 * sizeof(uint16_t),
  };
  ESP_LOGI(TAG, "Pin map: SCL=%d SDA=%d CS=%d DC=%d RST=%d", ROUTER_DASH_PIN_LCD_SCL,
           ROUTER_DASH_PIN_LCD_SDA, ROUTER_DASH_PIN_LCD_CS, ROUTER_DASH_PIN_LCD_DC,
           ROUTER_DASH_PIN_LCD_RST);
  ESP_RETURN_ON_ERROR(spi_bus_initialize(ROUTER_DASH_SPI_HOST, &buscfg, SPI_DMA_CH_AUTO), TAG,
                      "spi bus init failed");

  esp_lcd_panel_io_spi_config_t io_config = {
      .dc_gpio_num = ROUTER_DASH_PIN_LCD_DC,
      .cs_gpio_num = ROUTER_DASH_PIN_LCD_CS,
      .pclk_hz = ROUTER_DASH_SPI_PCLK_HZ,
      .lcd_cmd_bits = 8,
      .lcd_param_bits = 8,
      .spi_mode = 0,
      .trans_queue_depth = 10,
  };
  ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)ROUTER_DASH_SPI_HOST,
                                               &io_config, &display->io_handle),
                      TAG, "new panel io failed");

  esp_lcd_panel_dev_config_t panel_config = {
      .reset_gpio_num = ROUTER_DASH_PIN_LCD_RST,
      /* BGR is required on this GC9A01 module: with RGB, red and blue are
       * exchanged (proved by the byte-corrected quadrant test pattern).
       * data_endian is ignored by the SPI transport; it is kept for the
       * panel config only. */
      .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
      .data_endian = LCD_RGB_DATA_ENDIAN_BIG,
      .bits_per_pixel = 16,
  };
  ESP_RETURN_ON_ERROR(
      esp_lcd_new_panel_gc9a01(display->io_handle, &panel_config, &display->panel_handle), TAG,
      "gc9a01 panel create failed");

  ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(display->panel_handle), TAG, "panel reset failed");
  ESP_RETURN_ON_ERROR(esp_lcd_panel_init(display->panel_handle), TAG, "panel init failed");
  ESP_RETURN_ON_ERROR(
      esp_lcd_panel_invert_color(display->panel_handle, ROUTER_DASH_LCD_COLOR_INVERT), TAG,
      "panel invert failed");
  ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(display->panel_handle, true), TAG,
                      "display on failed");

  ESP_LOGI(TAG, "GC9A01 bring-up complete");
  return ESP_OK;
}

esp_err_t router_dash_hal_fill_screen(router_dash_display_t *display, uint16_t rgb565) {
  ESP_RETURN_ON_FALSE(display != NULL && display->panel_handle != NULL, ESP_ERR_INVALID_ARG, TAG,
                      "display not initialized");

  for (int x = 0; x < ROUTER_DASH_LCD_H_RES; ++x) {
    s_line_buf[x] = rgb565;
  }

  for (int y = 0; y < ROUTER_DASH_LCD_V_RES; ++y) {
    ESP_RETURN_ON_ERROR(esp_lcd_panel_draw_bitmap(display->panel_handle, 0, y,
                                                  ROUTER_DASH_LCD_H_RES, y + 1, s_line_buf),
                        TAG, "draw line failed");
  }

  return ESP_OK;
}

esp_err_t router_dash_hal_draw_test_pattern(router_dash_display_t *display) {
  ESP_RETURN_ON_FALSE(display != NULL && display->panel_handle != NULL, ESP_ERR_INVALID_ARG, TAG,
                      "display not initialized");

  const int mid_x = ROUTER_DASH_LCD_H_RES / 2;
  const int mid_y = ROUTER_DASH_LCD_V_RES / 2;

  for (int y = 0; y < ROUTER_DASH_LCD_V_RES; ++y) {
    const bool top = y < mid_y;
    for (int x = 0; x < ROUTER_DASH_LCD_H_RES; ++x) {
      const bool left = x < mid_x;

      /* Values are byte-swapped: the SPI transport sends memory bytes
       * in order (low byte first), and the panel expects high byte
       * first. So 0x00F8 in memory goes on the wire as F8 00 = red. */
      if (top && left) {
        s_line_buf[x] = 0x00F8; /* red */
      } else if (top && !left) {
        s_line_buf[x] = 0xE007; /* green */
      } else if (!top && left) {
        s_line_buf[x] = 0x1F00; /* blue */
      } else {
        s_line_buf[x] = 0xFFFF; /* white */
      }
    }

    ESP_RETURN_ON_ERROR(esp_lcd_panel_draw_bitmap(display->panel_handle, 0, y,
                                                  ROUTER_DASH_LCD_H_RES, y + 1, s_line_buf),
                        TAG, "draw test pattern line failed");
  }

  return ESP_OK;
}

esp_err_t router_dash_hal_init_lvgl(router_dash_display_t *display) {
  ESP_RETURN_ON_FALSE(display != NULL && display->panel_handle != NULL, ESP_ERR_INVALID_ARG, TAG,
                      "display not initialized");

  lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();
  lvgl_cfg.task_max_sleep_ms = ROUTER_DASH_LVGL_MAX_SLEEP_MS;
  ESP_RETURN_ON_ERROR(lvgl_port_init(&lvgl_cfg), TAG, "lvgl_port_init failed");

  const lvgl_port_display_cfg_t disp_cfg = {
      .io_handle = display->io_handle,
      .panel_handle = display->panel_handle,
      .control_handle = display->panel_handle,
      .buffer_size = ROUTER_DASH_LCD_H_RES * ROUTER_DASH_LVGL_BUFFER_LINES,
      .double_buffer = true,
      .hres = ROUTER_DASH_LCD_H_RES,
      .vres = ROUTER_DASH_LCD_V_RES,
      .rotation =
          {
              .swap_xy = ROUTER_DASH_LCD_SWAP_XY,
              .mirror_x = ROUTER_DASH_LCD_MIRROR_X,
              .mirror_y = ROUTER_DASH_LCD_MIRROR_Y,
          },
      .color_format = LV_COLOR_FORMAT_RGB565,
      .flags =
          {
              .buff_dma = 1,
              /* Required for crisp text and correct colours. The SPI transport
               * sends memory bytes in order (low byte first), but the GC9A01
               * expects high byte first (datasheet Fig. 45). Without this swap,
               * every anti-aliased glyph edge decodes as a near-full-scale
               * brightness jump, which is the white halo seen on the dashboard.
               * The port swaps exactly once, before esp_lcd_panel_draw_bitmap. */
              .swap_bytes = 1,
          },
  };
  display->lvgl_display = lvgl_port_add_disp(&disp_cfg);
  ESP_RETURN_ON_FALSE(display->lvgl_display != NULL, ESP_FAIL, TAG, "lvgl_port_add_disp failed");

  ESP_LOGI(TAG, "LVGL display initialized via esp_lvgl_port (%dx%d, %d lines/buffer, double, DMA)",
           ROUTER_DASH_LCD_H_RES, ROUTER_DASH_LCD_V_RES, ROUTER_DASH_LVGL_BUFFER_LINES);
  return ESP_OK;
}
