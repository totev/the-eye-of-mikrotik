/* Desktop simulator: runs the real dashboard UI natively via LVGL's SDL driver.
 *
 * Builds only the host-safe sources (dashboard, mock data, DSP, font). No HAL,
 * Wi-Fi, MikroTik client, or FreeRTOS. Feed the dashboard from mock data at
 * ~10 Hz, like the firmware UI task does with live traffic.
 *
 * Usage:
 *   router_dash_sim [--zoom <factor>] [--screenshot <path.bmp> [delay_ms]]
 */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "dashboard.h"
#include "esp_err.h"
#include "hardware_config.h"
#include "wifi_manager.h"
#include "wifi_status.h"
#include "lvgl.h"
#include "mock_data.h"
#include "src/drivers/sdl/lv_sdl_window.h"

static uint32_t now_ms(void)
{
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (uint32_t)(ts.tv_sec * 1000ULL + ts.tv_nsec / 1000000ULL);
}

static int take_screenshot(lv_display_t *disp, const char *path)
{
  SDL_Renderer *renderer = (SDL_Renderer *)lv_sdl_window_get_renderer(disp);
  int w = 0, h = 0;
  if (SDL_GetRendererOutputSize(renderer, &w, &h) != 0 || w <= 0 || h <= 0)
  {
    fprintf(stderr, "screenshot: failed to query renderer size: %s\n", SDL_GetError());
    return -1;
  }

  SDL_Surface *surface = SDL_CreateRGBSurface(0, w, h, 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
  if (surface == NULL)
  {
    fprintf(stderr, "screenshot: failed to create surface: %s\n", SDL_GetError());
    return -1;
  }
  if (SDL_RenderReadPixels(renderer, NULL, surface->format->format, surface->pixels, surface->pitch) != 0)
  {
    fprintf(stderr, "screenshot: RenderReadPixels failed: %s\n", SDL_GetError());
    SDL_FreeSurface(surface);
    return -1;
  }
  int rc = SDL_SaveBMP(surface, path);
  SDL_FreeSurface(surface);
  if (rc != 0)
  {
    fprintf(stderr, "screenshot: SDL_SaveBMP failed: %s\n", SDL_GetError());
    return -1;
  }
  printf("screenshot written: %s (%dx%d)\n", path, w, h);
  return 0;
}

int main(int argc, char **argv)
{
  const char *screenshot_path = NULL;
  uint32_t screenshot_delay_ms = 4000;
  /* Default to 1:1. LVGL's SDL zoom scales the texture, it does not re-render,
   * so zoom > 1 only magnifies pixels. Use --zoom only for a larger window. */
  float zoom = 1.0f;
  /* Fixed-feed mode for deterministic screenshots: --fixed-rx <bps> --fixed-tx <bps>
   * Bypasses the mock generator so arc percents and peak ticks are reproducible. */
  uint64_t fixed_rx_bps = 0;
  uint64_t fixed_tx_bps = 0;
  int fixed_mode = 0;
  const char *wifi_scenario = NULL;

  for (int i = 1; i < argc; i++)
  {
    if (strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc)
    {
      screenshot_path = argv[++i];
      if (i + 1 < argc && argv[i + 1][0] != '-')
      {
        screenshot_delay_ms = (uint32_t)strtoul(argv[++i], NULL, 10);
      }
    }
    else if (strcmp(argv[i], "--zoom") == 0 && i + 1 < argc)
    {
      zoom = (float)strtod(argv[++i], NULL);
    }
    else if (strcmp(argv[i], "--wifi-status") == 0 && i + 1 < argc)
    {
      wifi_scenario = argv[++i];
    }
    else if (strcmp(argv[i], "--fixed-rx") == 0 && i + 1 < argc)
    {
      fixed_rx_bps = (uint64_t)strtoull(argv[++i], NULL, 10);
      fixed_mode = 1;
    }
    else if (strcmp(argv[i], "--fixed-tx") == 0 && i + 1 < argc)
    {
      fixed_tx_bps = (uint64_t)strtoull(argv[++i], NULL, 10);
      fixed_mode = 1;
    }
  }

  lv_init();

  lv_display_t *disp = lv_sdl_window_create(ROUTER_DASH_LCD_H_RES, ROUTER_DASH_LCD_V_RES);
  if (disp == NULL)
  {
    fprintf(stderr, "failed to create SDL window\n");
    return 1;
  }
  lv_sdl_window_set_title(disp, "Eye of Mikrotik");
  lv_sdl_window_set_zoom(disp, zoom);

  if (wifi_scenario != NULL)
  {
    /* Pre-operation screens only: drive wifi_status_update() with one
     * synthetic state, then render (spinner keeps animating via timers). */
    router_dash_wifi_status_t w = {0};
    bool configured = true, ready = false, summary = false;
    esp_err_t last_error = ESP_OK;
    uint32_t backoff = 1000;
    if (strcmp(wifi_scenario, "connecting") == 0)
    {
      w.state = ROUTER_DASH_WIFI_STATE_CONNECTING;
      strcpy(w.ssid, "Example-SSID");
    }
    else if (strcmp(wifi_scenario, "retry") == 0)
    {
      w.state = ROUTER_DASH_WIFI_STATE_RETRY_WAIT;
      w.reconnect_attempt = 11;
      w.retry_delay_ms = 30000;
      w.disconnect_reason = 15;
      strcpy(w.ssid, "Example-SSID");
    }
    else if (strcmp(wifi_scenario, "ready") == 0)
    {
      w.connected = true; w.state = ROUTER_DASH_WIFI_STATE_CONNECTED;
      w.rssi_dbm = -71; ready = true; summary = true;
      strcpy(w.ssid, "Example-SSID");
      strcpy(w.ip, "192.0.2.10");
    }
    else if (strcmp(wifi_scenario, "ready-unconfigured") == 0)
    {
      w.connected = true; w.state = ROUTER_DASH_WIFI_STATE_CONNECTED;
      w.rssi_dbm = -71; summary = true; configured = false;
      strcpy(w.ssid, "Example-SSID");
      strcpy(w.ip, "192.0.2.10");
    }
    else if (strcmp(wifi_scenario, "checking-unconfigured") == 0)
    {
      w.connected = true; w.state = ROUTER_DASH_WIFI_STATE_CONNECTED;
      w.rssi_dbm = -71; configured = false;
      strcpy(w.ssid, "Example-SSID");
      strcpy(w.ip, "192.0.2.10");
    }
    else if (strcmp(wifi_scenario, "checking-error") == 0)
    {
      w.connected = true; w.state = ROUTER_DASH_WIFI_STATE_CONNECTED;
      w.rssi_dbm = -71; last_error = ESP_FAIL; backoff = 16000;
      strcpy(w.ssid, "Example-SSID");
      strcpy(w.ip, "192.0.2.10");
    }
    else if (strcmp(wifi_scenario, "checking-waiting") == 0)
    {
      w.connected = true; w.state = ROUTER_DASH_WIFI_STATE_CONNECTED;
      w.rssi_dbm = -71; backoff = 1000;
      strcpy(w.ssid, "Example-SSID");
      strcpy(w.ip, "192.0.2.10");
    }
    else
    {
      fprintf(stderr, "unknown --wifi-status scenario: %s\n", wifi_scenario);
      return 1;
    }
    wifi_status_ctx_t *ws = wifi_status_init();
    if (ws == NULL) { fprintf(stderr, "wifi_status_init failed\n"); return 1; }
    wifi_status_update(ws, &w, configured, ready, last_error, backoff, summary);
    const uint32_t start = now_ms();
    while (1)
    {
      lv_timer_handler();
      if (screenshot_path != NULL && now_ms() - start >= screenshot_delay_ms)
      {
        if (take_screenshot(disp, screenshot_path) != 0) return 1;
        break;
      }
    }
    wifi_status_cleanup(ws);
    return 0;
  }

  dashboard_ctx_t *dashboard = dashboard_init(ROUTER_DASH_MAX_DOWNLOAD_BPS, ROUTER_DASH_MAX_UPLOAD_BPS);
  if (dashboard == NULL)
  {
    fprintf(stderr, "dashboard_init failed\n");
    return 1;
  }

  mock_generator_t mock_gen;
  mock_init(&mock_gen, 1000000ULL, 1000000000ULL);

  const uint32_t start = now_ms();
  uint32_t last_update = start;
  int shot_taken = 0;

  printf("Eye of Mikrotik simulator: %dx%d, zoom %.1fx, mock data 1 Mbps..1 Gbps\n",
         ROUTER_DASH_LCD_H_RES, ROUTER_DASH_LCD_V_RES, (double)zoom);
  printf("Close the window to exit.\n");

  while (1)
  {
    uint32_t now = now_ms();

    if (now - last_update >= 100)
    {
      mikrotik_traffic_t traffic;
      if (fixed_mode)
      {
        traffic.rx_bits_per_second = fixed_rx_bps;
        traffic.tx_bits_per_second = fixed_tx_bps;
      }
      else
      {
        mock_generate(&mock_gen, &traffic);
      }
      dashboard_update(dashboard, &traffic);
      last_update = now;
    }

    lv_timer_handler();

    if (screenshot_path != NULL && !shot_taken && now - start >= screenshot_delay_ms)
    {
      if (take_screenshot(disp, screenshot_path) != 0)
      {
        return 1;
      }
      shot_taken = 1;
      break;
    }
  }

  dashboard_cleanup(dashboard);
  return 0;
}
