# Development

## Layout

```
src/main.c          app_main: HAL, settings, task creation
src/hal/            ESP32-C6 + GC9A01 + LVGL port initialisation
src/net/            Wi-Fi, binary API client, API task, TLS policy
src/ui/             dashboard, Wi-Fi status screen, UI task, fonts
src/app/            settings (NVS), heap monitor, shared state
src/data/           traffic scaling, mock generator
src/dsp/            smoothing / signal processing
include/            public headers; hardware_config.h is a sdkconfig.h shim
main/               ESP-IDF component, Kconfig.projbuild, idf_component.yml
sim/                desktop SDL simulator
test/native/        host unit tests (no ESP-IDF, no hardware)
scripts/            format, lint, CI helpers
docs/               this documentation
```

See [architecture.md](architecture.md) for task responsibilities
and data flow.

## Simulator

Build and run the real dashboard UI on the host (SDL2 required,
e.g. `brew install sdl2`):

```sh
make sim-run    # window, 1:1 (240x240)
make sim-shot   # headless render to sim/build/shot.bmp
make sim        # configure + build only
make sim-clean
```

LVGL resolution in `sim/CMakeLists.txt`, in order: a local
checkout via `-DSIM_LVGL_SOURCE_DIR=<dir>`, then the
ESP-IDF-managed `managed_components/lvgl__lvgl` copy, then a
pinned v9.3.0 tarball (the `dependencies.lock` version) fetched
with a SHA-256 check. The fallback keeps `make sim-shot` working
in a clean checkout with no `managed_components/` and no IDF
install — only CMake, a C compiler, and SDL2 are needed. The
fallback download needs network access on first configure.
`sim-shot` uses SDL's `dummy` video driver, so it runs headless
on CI. The checked-in `docs/images/dashboard.png` is a 3x upscale
of such a synthetic-data render.

Direct binary options (see `sim/main.c`):

```sh
./sim/build/router_dash_sim [--zoom <factor>]
./sim/build/router_dash_sim --screenshot <path.bmp> [delay_ms]
./sim/build/router_dash_sim --wifi-status <scenario> --screenshot <path.bmp> [delay_ms]
# scenarios: connecting | retry | ready | ready-unconfigured |
#            checking-unconfigured | checking-error | checking-waiting
```

Use `--fixed-rx` / `--fixed-tx` (bps) for deterministic renders.
The simulator uses `sim/sdkconfig.h` (a Kconfig-defaults
stand-in) and mock data only — no HAL, Wi-Fi, MikroTik, or
FreeRTOS. Keep `sim/sdkconfig.h` in sync when Kconfig defaults
change.

## Native tests

```sh
make test    # CMake + CTest, host only
```

Covers five pure modules: API word codec, traffic scaling,
mock generator, signal processing, and TLS policy. The suite
list is in `test/native/CMakeLists.txt`. New pure logic
should come with a native test.

## Firmware build

```sh
make build          # compile for ESP32-C6
make flash          # build + flash (auto-detected USB port)
make flash-monitor  # build + flash + serial monitor
make menuconfig     # edit sdkconfig (backs up sdkconfig first)
```

ESP-IDF setup: see [installation.md](installation.md). The
Makefile exports `IDF_TARGET=esp32c6` (explicit overrides are
preserved) and `make build` reconfigures unconditionally, so a
changed, added, or removed CA is picked up on the next build.
The CA embedding (`certs/local_ca.pem` / `ROUTER_DASH_CA_PEM`) is
configured in `main/CMakeLists.txt`: an explicit override that is
missing, holds a private key, or holds no certificate fails the
build. Direct `idf.py` use must run
`IDF_TARGET=esp32c6 idf.py reconfigure` before `idf.py build`
(and `set-target` only on a tree with no `sdkconfig` yet) to get
the same behaviour; never delete `sdkconfig`.

## Adding hardware

1. Change pins / panel settings in `menuconfig` → Router Dash →
   Hardware first; `include/hardware_config.h` only forwards
   `CONFIG_*` values — do not add local defaults there.
2. If the panel orientation, colour order, or invert differs,
   update the panel configuration in `src/hal/esp32c6_hal.c`
   and re-check with the colour-cycle smoke test
   (`ROUTER_DASH_HW_SMOKE_TEST`, off by default).
3. Mirror any changed Kconfig defaults in `sim/sdkconfig.h` so
   the simulator stays representative.
4. A different display size or controller is a larger change:
   update the HAL, LVGL buffer sizing, and dashboard geometry,
   and record what was actually tested (see
   [hardware.md](hardware.md)).

## Lint and formatting

```sh
make format   # clang-format hand-written C sources
make lint     # clang-format check + cppcheck + clang-tidy
```

`make build` does not run the linter. Lint needs a generated
`sdkconfig.h`; the lint script reconfigures if it is missing.

## Safety

- Never commit `sdkconfig`, `certs/local_ca.pem`, private keys,
  build outputs, or serial logs containing credentials. CI runs
  `scripts/ci/check-credential-free.sh` and
  `scripts/ci/scan-secrets.sh` for this reason.
- Use synthetic values (`192.0.2.10`, `example-*`) in examples
  and reports.
