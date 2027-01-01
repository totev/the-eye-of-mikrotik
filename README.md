# The Eye of MikroTik

Round-display dashboard for MikroTik routers. ESP32-C6 + GC9A01
240×240 display. Firmware: ESP-IDF, LVGL 9, `esp_lvgl_port`.

Live data comes from a persistent RouterOS **binary API-SSL stream**
(port 8729, default). No REST polling, no PSRAM, no touch input.

<img src="docs/images/dashboard.png" alt="Desktop simulator dashboard at 240×240, showing synthetic Wi-Fi, signal, and router data" width="360">

*Simulator screenshot with synthetic data — not a photo of hardware and not live router data. See [docs/installation.md](docs/installation.md#desktop-simulator-no-hardware) to reproduce it.*

<img src="docs/images/photo.jpg" alt="Eye of MikroTik hardware" width="480">

*Hardware photo, supplied by the project author.*

<video src="https://github.com/totev/the-eye-of-mikrotik/releases/download/v0.1.0/demo.webm" poster="docs/images/demo-poster.jpg" controls width="480"></video>

*Demo video (25 s, 720p, [download](https://github.com/totev/the-eye-of-mikrotik/releases/download/v0.1.0/demo.webm)): usage and display in operation. Hosted as a Release asset, not tracked in Git; compressed from the original 1080p60 recording.*

> **Status — one hardware demonstration.** The photo and video
> above show the firmware running on an ESP32-C6 breadboard rig
> with a GC9A01 display, with throughput matching a phone
> speedtest. That is a single author-supplied demonstration — no
> firmware version, RouterOS version, or test log is recorded for
> it, and no systematic hardware test has been performed. Treat
> other hardware statements as *configured default*, not *tested*.

> **Independent project.** This is an independent, unofficial
> project. It is not affiliated with, endorsed by, or supported by
> MikroTik. RouterOS and MikroTik are trademarks of their owners.
> See [docs/mikrotik-setup.md](docs/mikrotik-setup.md).

## Contents

| Document | Purpose |
|---|---|
| [docs/hardware.md](docs/hardware.md) | Parts, wiring / pinout, display defaults |
| [docs/installation.md](docs/installation.md) | ESP-IDF setup, build, flash, simulator |
| [docs/mikrotik-setup.md](docs/mikrotik-setup.md) | RouterOS user, API-SSL, trusted CA, configuration |
| [docs/troubleshooting.md](docs/troubleshooting.md) | Failure modes and checks |
| [docs/architecture.md](docs/architecture.md) | Startup flow, tasks, data flow, configuration layers |
| [docs/development.md](docs/development.md) | Simulator, native tests, adding hardware, lint |
| [docs/ui-prototype.html](docs/ui-prototype.html) | Static UI prototype (not firmware) |
| [CHANGELOG.md](CHANGELOG.md) | Release history |
| [docs/releasing.md](docs/releasing.md) | How releases are prepared |
| [docs/fonts.md](docs/fonts.md) | UI fonts and regeneration |
| [docs/references.md](docs/references.md) | External references |

## Quick start

Simulator (no hardware; no ESP-IDF needed — only CMake, a C compiler, and SDL2):

```sh
make sim-clean && make sim-shot   # clean headless render to sim/build/shot.bmp
make sim-run    # build + open the desktop simulator window
```

On a clean checkout the first simulator build needs network access once: it downloads LVGL v9.3.0 as a SHA-256-pinned fallback (see [docs/installation.md](docs/installation.md#desktop-simulator-no-hardware)).

Firmware (after ESP-IDF setup — see
[docs/installation.md](docs/installation.md)):

```sh
make menuconfig # set Wi-Fi and MikroTik values (backs up sdkconfig first)
make flash      # build + flash (auto-detected USB port)
```

## Safety notes

- **Do not commit personal builds, logs, or configs.** `sdkconfig`
  can hold Wi-Fi and MikroTik credentials; `certs/local_ca.pem` and
  any private key are local only. All examples in these documents
  use synthetic values (`192.0.2.10`, `example-router`, `EXAMPLE_*`).
- **Fail closed by default.** Port 8729 with a local trusted CA is
  the default. A missing CA makes verified connections fail; there
  is no plaintext or insecure fallback unless you explicitly enable
  both a runtime flag and a build-time gate. See
  [docs/mikrotik-setup.md](docs/mikrotik-setup.md).
- **No provisioning UI.** Settings are entered in `menuconfig` and
  seeded into NVS on first boot. There is no on-device settings
  screen yet. See [docs/installation.md](docs/installation.md).

## Limitations

- No touch support, no on-device settings UI. The first image
  above is a simulator render with synthetic data; the photo and
  video are the single hardware demonstration described above.
- ESP32-C6-WROOM-1/1U modules are flash-only (no external PSRAM)
  per `sdkconfig.defaults`; a larger display would need a different
  MCU, which is not supported by this code.
- Tested versions: none recorded for the hardware demonstration
  (no firmware or RouterOS version was logged). Pinned / required
  versions are listed in
  [docs/installation.md](docs/installation.md) and must be
  re-verified before relying on them.

## Licence

Original project code is released under the MIT Licence — see
[LICENSE](LICENSE).

Third-party components (including ESP-IDF, LVGL, and other
dependencies) are **not** covered by that MIT licence and remain
under their own terms. See
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
