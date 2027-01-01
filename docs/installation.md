# Installation

## Versions — pinned / required

| Item | Source of truth | Status |
|---|---|---|
| ESP-IDF | `Makefile` default `IDF_VERSION ?= v6.1.1`; `scripts/ci/install-idf.sh` default `v6.1.1` | Pinned in build scripts; local firmware build verified under 6.1.1-dirty (hosted CI not proven) |
| IDF minimum | `main/idf_component.yml`: `idf: ">=5.1"` | Requirement only |
| LVGL | `main/idf_component.yml`: `9.3.0`; `dependencies.lock` resolves `9.3.0` | Pinned and locked (registry source, no git pin) |
| `espressif/esp_lvgl_port` | `main/idf_component.yml`: `2.9.3` | Pinned dependency; requires LVGL `>=8,<10`, so 9.3.0 is compatible |
| `espressif/esp_lcd_gc9a01` | `main/idf_component.yml`: `2.0.4`; `dependencies.lock` resolves `2.0.4` | Pinned and locked |
| RouterOS | Docs assume 7.x `api-ssl` | **Unverified** — confirm on your router |

## ESP-IDF setup (normal users)

Use the official ESP-IDF installation steps for your platform,
then activate the environment in each new shell before building:

```sh
git clone https://github.com/espressif/esp-idf.git
cd esp-idf && git checkout v6.1.1
./install.sh esp32c6
. ./export.sh
```

This follows the standard ESP-IDF workflow: clone, run the
installer for the `esp32c6` target, and source `export.sh` so
`idf.py` is available. Do **not** `eval` output from
`scripts/ci/install-idf.sh` — that script is a CI helper that
writes `IDF_*` values to `$GITHUB_ENV` (or prints them when run
locally); it is not a substitute for `export.sh`.

The Makefile exports `IDF_TARGET=esp32c6` by default, so every
`idf.py` invocation it runs targets ESP32-C6 even on a fresh tree
(where `idf.py` would otherwise default to `esp32`). An explicit
`IDF_TARGET` in the environment or on the command line
(`make IDF_TARGET=... build`) is preserved. The Makefile defaults
to an EIM-style layout and is overridable if your installation
lives elsewhere:

```sh
make IDF_VERSION=v6.1.1 build
make IDF_ACTIVATE=... IDF_PYTHON=... IDF_PATH=... build
```

The official install steps above were not executed for this
documentation set; verify the ESP-IDF version and paths on your
machine before building.

## Build and flash

```sh
make build          # compile for ESP32-C6
make flash          # build + flash (auto-detected USB port)
make flash-monitor  # build + flash + serial monitor
make monitor        # serial monitor only
make menuconfig     # edit sdkconfig (backs up sdkconfig first)
make clean
```

Port detection looks for `/dev/cu.usbmodem*`, `/dev/cu.wchusbserial*`,
or `/dev/cu.SLAB*`. To specify a port:

```sh
make flash PORT=/dev/cu.usbmodem12345
```

> **Never delete `sdkconfig` to fix a Kconfig error.** It is
> gitignored and may hold the only copy of Wi-Fi / MikroTik values
> before they are seeded into NVS. Fix the value in place with
> `menuconfig`; `make menuconfig` snapshots it first.

## Configuration

All `CONFIG_ROUTER_DASH_*` values are set in `menuconfig`.

- **NVS settings** — Wi-Fi SSID/password, MikroTik host, username,
  password, interface, TLS flags, API port, timeout. On first boot
  the `menuconfig` values seed NVS; after that **NVS wins** and
  `menuconfig` + reflash does not reconfigure a provisioned
  device. To reset: erase flash (`idf.py erase-flash`) and reflash,
  or use the code function `router_dash_settings_reset()` — no
  on-device UI calls it yet.
- **Build-time settings** — pins, SPI clock, colours, maxima,
  periods, priorities. They take effect on rebuild + flash.

Leave the SSID or MikroTik host empty to run without that service.
Defaults are credential-free and fail-closed: Wi-Fi SSID/password and
MikroTik host/username/password are empty (no `admin` default), port 8729,
insecure TLS and plaintext gates off (`sdkconfig.defaults`).

## Trusted CA (build time)

No router certificate is bundled. The build embeds a CA PEM only
from a local file:

```sh
# Default location:
certs/local_ca.pem

# Or an override (absolute or relative path):
ROUTER_DASH_CA_PEM=/path/to/your-ca.pem make build
```

If the default `certs/local_ca.pem` is absent, an empty placeholder
is embedded and verified connections fail closed at runtime — the
device does not fall back to plaintext or insecure TLS. An explicit
`ROUTER_DASH_CA_PEM` that is missing, contains a private key, or
holds no certificate is a build error, never a silent empty CA.
`make build` reconfigures on every run, so adding, rotating, or
removing the CA (default or override) takes effect on the next
build without a manual clean; `make flash` builds first, so it
cannot flash a binary with a stale CA. For a direct `idf.py`
workflow, run `IDF_TARGET=esp32c6 idf.py set-target esp32c6`
(only when no `sdkconfig` exists yet), then
`IDF_TARGET=esp32c6 idf.py reconfigure` before `idf.py build` —
`reconfigure` preserves the existing `sdkconfig`; never delete it.
See
[mikrotik-setup.md](mikrotik-setup.md) for creating a
trusted CA. Keep CA files and private keys local; do not commit
them.

## Desktop simulator (no hardware)

No ESP-IDF install is needed. Requires CMake, a C compiler, and
SDL2 (macOS: `brew install sdl2`).

```sh
make sim-clean && make sim-shot   # clean headless render to sim/build/shot.bmp
make sim-run    # window, 1:1 (240x240)
make sim        # configure + build only
make sim-clean
```

On a clean checkout, the first simulator build needs network access
once: `sim/CMakeLists.txt` falls back to a SHA-256-pinned LVGL
v9.3.0 tarball (hash `4933becf…0d32e7`) when no ESP-IDF-managed
`managed_components/lvgl__lvgl` copy exists. After that download, the
build uses the cached copy. See also [fonts.md](fonts.md) for the
simulator's UI fonts and [references.md](references.md) for external
links.

Direct binary options (see `sim/main.c`):

```sh
./sim/build/router_dash_sim [--zoom <factor>]
SDL_VIDEODRIVER=dummy ./sim/build/router_dash_sim --screenshot <path.bmp> [delay_ms]
SDL_VIDEODRIVER=dummy ./sim/build/router_dash_sim --wifi-status <connecting|retry|ready|ready-unconfigured|checking-unconfigured|checking-error|checking-waiting> --screenshot <path.bmp> [delay_ms]
```

The simulator uses `sim/sdkconfig.h`, a stand-in mirroring the
Kconfig defaults. It has no HAL, Wi-Fi, MikroTik client, or
FreeRTOS, and uses mock data only — the dashboard image in the
[README](../README.md) is a simulator render with synthetic data.

## Tests and lint

```sh
make test     # native unit tests, no hardware, no ESP-IDF
make lint     # clang-format check + cppcheck + clang-tidy
make format   # reformat hand-written C sources
```

`make build` does not run the linter. CI additionally runs
`./scripts/ci/check-credential-free.sh` and
`./scripts/ci/scan-secrets.sh` before the firmware build.

## Locally verified

Locally verified: `make help`, no-config backup, native tests 5/5,
format check, secret scanner 12/12, direct clean simulator build and
`sim-shot`, zoom, fixed rates, and the 7 Wi-Fi scenarios.

Still separate and pending: interactive simulator use, hardware and
install steps, and `make build` as a standalone step in this
documentation pass.

## See also

- [CHANGELOG.md](../CHANGELOG.md) — release history
- [releasing.md](releasing.md) — how releases are prepared
- [fonts.md](fonts.md) — UI fonts
- [references.md](references.md) — external references
