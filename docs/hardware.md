# Hardware

> **Partially demonstrated.** The README photo/video show one
> breadboard run (ESP32-C6 + GC9A01) with throughput matching a
> phone speedtest — but no firmware/RouterOS version or test log
> was recorded, and no systematic hardware test was performed.
> The rest of this page records configured defaults from
> `main/Kconfig.projbuild`, `sim/sdkconfig.h`, and
> `include/hardware_config.h`. Verify against the module and
> display you actually have before wiring.

## Parts

| Component | Configured / required |
|---|---|
| MCU module | ESP32-C6-WROOM-1 or -1U, 160 MHz, 16 MB flash, **no PSRAM** (`sdkconfig.defaults`) |
| Display | 1.28″ round TFT, GC9A01 controller, 240×240 px, 4-wire SPI (`espressif/esp_lcd_gc9a01`) |
| Power | USB-C, 5 V (module requirement — check your module's datasheet) |
| Router | Any MikroTik router running RouterOS 7.x with `api-ssl` — model/version not recorded for the demonstration above |

No BOM, enclosure, or case files are provided. No PSRAM is used:
LVGL runs with partial rendering and a 50-line buffer
(`CONFIG_ROUTER_DASH_LVGL_BUFFER_LINES`).

## Wiring (default, SPI2 host)

Defaults come from `main/Kconfig.projbuild`; change them in
`menuconfig` → Router Dash → Hardware, not in code.

| Signal | GPIO | Display pin |
|---|---|---|
| SCL (SPI clock) | 6 | SCL |
| SDA (SPI MOSI) | 7 | SDA |
| CS | 15 | CS |
| DC (data/command) | 16 | DC |
| RST | 17 | RST |
| — | GND | GND |
| — | 3V3 | VCC (3.3 V logic) |

Additional defaults: SPI clock 40 000 000 Hz (range 1–80 MHz),
resolution 240×240, `mirror_x` on, `mirror_y` off, `swap_xy` off,
colour invert on. These are panel-specific values for the module
the defaults were written for; a different GC9A01 module may need
different orientation/invert settings.

## Before first power

1. Continuity check: no short between 3.3 V and GND.
2. Display VCC is 3.3 V logic compatible.
3. SDA and SCL are not swapped.
4. CS, DC, and RST are each connected to their configured GPIO.
5. First-boot target: panel initialisation and a colour-cycle
   smoke test (`menuconfig` → Router Dash → Hardware → display
   colour-cycle smoke test; off by default, 3 cycles, 4000 ms per
   frame). Turn it off for normal operation.

## Display configuration notes

The following settings are present in the code (`src/hal/` and
`src/ui/`) and are consistent with the single demonstration above,
but were not systematically tested on hardware:

- PARTIAL render mode with 50-line double DMA buffers.
- `swap_bytes` = 1, BGR element order, big-endian RGB data.
- Colour maxima by default: download 250 000 000 bps, upload
  50 000 000 bps.

Change one variable at a time and re-check the panel; byte order
and channel order interact.
