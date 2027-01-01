# Changelog

All notable changes to this project will be documented in this file.

The format is based on "Keep a Changelog", and this project uses
Semantic Versioning. The first release, `v0.1.0`, is a demo-video
release only — it contains no firmware binary.

## [0.1.0] - 2027-01-01

Demo-video release only — no firmware binary.

### Added

- Hardware photo (`docs/images/photo.jpg`) and demo video
  (`demo.webm`, 25 s, 720p, hosted as a Release asset).

## [Unreleased]

### Added

- Initial source tree for an ESP32-C6 display that shows MikroTik
  router data. The firmware uses LVGL 9.6.1 and the
  `espressif/esp_lcd_gc9a01` display driver.
- MikroTik API client for ports 8728 (plaintext) and 8729 (TLS).
- Wi-Fi, settings, dashboard, native unit tests, and a host
  simulator.
- Credential-free GitHub Actions checks: secret scan, native tests,
  simulator build, format/lint, and an ESP32-C6 firmware build.
  See [docs/releasing.md](docs/releasing.md).

### Hardware

- Target: ESP32-C6, including ESP32-C6-WROOM-1/1U style modules
  (flash only, no external PSRAM, per `sdkconfig.defaults`).
- One hardware demonstration is recorded: author-supplied photo
  and video (`docs/images/photo.jpg`, Release asset `demo.webm`)
  showing the firmware on a breadboard ESP32-C6 + GC9A01 rig with
  throughput matching a phone speedtest. No firmware version,
  RouterOS version, or test log was recorded, and no systematic
  hardware test was performed. Do not claim broader hardware
  support than that demonstration.

### Current limitations

- No published firmware binary or signed release (`v0.1.0` ships
  the demo video only).
- No systematic hardware smoke test, display test, or on-device
  MikroTik connection test; see the single demonstration above.
- No user guide, installation guide, or verified recovery procedure.
- Hosted checks must be re-run and confirmed by a maintainer; this
  file does not state that they passed.

### Firmware security and recovery caveats

- Default configuration is credential-free and fail-closed: TLS
  verification is required on port 8729, and insecure TLS and
  plaintext are off by default. Explicit opt-ins for insecure TLS
  and plaintext exist in the configuration; enabling them weakens
  security.
- Wi-Fi and MikroTik credentials belong only in a local, ignored
  `sdkconfig` / local settings. Never commit or publish them.
- The firmware is not described as signed or secure-boot protected.
  Do not assume tamper protection.
- Recovery is not verified. A bricked or misconfigured device may
  need reflashing with ESP-IDF tools, but no tested recovery steps
  are documented yet. Back up the current configuration before
  flashing.
