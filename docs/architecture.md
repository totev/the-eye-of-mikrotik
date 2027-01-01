# Architecture

Firmware layout and runtime behaviour. Scope: source only;
no hardware test results are implied. Build-file details are
in `main/CMakeLists.txt`, `sim/CMakeLists.txt`, and
`test/native/CMakeLists.txt`.

## Startup flow (`src/main.c`, `app_main`)

```
app_main
 ├─ smoke test (only if ROUTER_DASH_HW_SMOKE_TEST) → exit path
 ├─ HAL init: NVS, event loop, SPI bus, GC9A01 panel, LVGL port
 ├─ app_state init + reset live state
 ├─ settings load (NVS, seeded from Kconfig on first boot)
 ├─ Wi-Fi STA init (only if SSID non-empty)
 ├─ UI task
 ├─ MikroTik task (only if host + username + interface set, SSID set)
 └─ heap monitor task (if ROUTER_DASH_HEAP_MONITOR_ENABLE)
```

## Tasks

| Task | Source | Responsibility |
|---|---|---|
| `router_dash_ui` | `src/ui/ui_task.c` | LVGL UI under `lvgl_port_lock`. Shows Wi-Fi status screen until Wi-Fi is connected (and, if `REQUIRE_MIKROTIK_BEFORE_DASHBOARD`, until first live sample); then initialises the dashboard. On Wi-Fi loss, returns to the status screen. Updates the dashboard on `UI_UPDATE_PERIOD_MS`. |
| `router_dash_mikrotik` | `src/net/api_task.c` | Owns the persistent API-SSL stream. Waits for Wi-Fi, calls `router_dash_mikrotik_api_stream`, stores samples via the callback, reconnects with exponential backoff (base 1 s, cap 10 s). Compile-time TLS gates AND-ed with persisted flags before use. |
| Wi-Fi reconnect | `src/net/wifi_manager.c` | Station init, event handling, status state, dedicated reconnect task with backoff (1 s base, 30 s cap). |
| `router_dash_heap` | `src/app/heap_monitor.c` | Periodically checks heap integrity and logs internal / SPIRAM free and minimum-free sizes. |
| LVGL port task | `espressif/esp_lvgl_port` | Runs LVGL rendering; UI code must hold its lock. |

## Data flow

```
RouterOS  ──API-SSL 8729──►  mikrotik_api.c (login, /interface/monitor-traffic)
                                 │
                                 ▼ sample callback
                           api_task.c ──► app_state.c (mutex-protected latest traffic + poll status)
                                 │
                                 ▼
                           ui_task.c ──► dashboard.c (LVGL arcs + labels)
```

- `src/net/api_codec.c` — length-prefixed word encode/decode for
  the binary API.
- `src/net/tls_policy.c` — fail-closed decision: only 8729
  (verified CA or explicit insecure opt-in) or 8728 (explicit
  plaintext opt-in) is accepted; everything else is rejected,
  no fallback.
- `src/data/mikrotik_data.c` / `src/dsp/signal_processing.c` —
  traffic scaling and smoothing, pure logic (host-tested).
- `src/data/mock_data.c` — synthetic traffic used when Wi-Fi or
  MikroTik is unconfigured; the dashboard falls back to it only
  when no live sample exists and MikroTik is unconfigured.

## Configuration layers

| Layer | Where | Lifetime |
|---|---|---|
| Build-time (pins, clocks, colours, maxima, periods, priorities) | `menuconfig` → generated `sdkconfig.h`, via `include/hardware_config.h` shim | Rebuild + flash |
| Runtime (SSID, passwords, host, user, interface, TLS flags, port, timeout) | NVS, seeded from Kconfig on first boot (`src/app/settings.c`, versioned layout) | Persists across reflash; compile-time TLS gates always win over persisted flags |

`router_dash_settings_reset()` erases NVS; nothing on-device
calls it yet.

## HAL

`src/hal/esp32c6_hal.c` initialises NVS, the default event loop,
the SPI2 bus, and the GC9A01 panel (`esp_lcd_gc9a01`, BGR,
big-endian, SPI mode 0), then binds LVGL via `esp_lvgl_port`.
Pins and clocks come from `hardware_config.h` / Kconfig.

## Simulator vs. firmware

The simulator (`sim/`, `sim/main.c`) builds the real dashboard,
Wi-Fi status screens, mock data, DSP, and fonts against LVGL's
SDL driver, using `sim/sdkconfig.h` as a stand-in for the
generated header. It has no HAL, Wi-Fi, MikroTik client, or
FreeRTOS. See [development.md](development.md).
