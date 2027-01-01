# Changelog

All notable changes to this project will be documented in this file.

The format is based on "Keep a Changelog", and this project uses
Semantic Versioning. **No version has been released yet.**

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

### Provisional next version

- `v0.1.0` is provisional only. It is **not** released, tagged, or
  published. Do not cite `v0.1.0` as an available download.

### Hardware

- Target: ESP32-C6, including ESP32-C6-WROOM-1/1U style modules
  (flash only, no external PSRAM, per `sdkconfig.defaults`).
- Hardware support is **unverified**. No hardware test result is
  recorded in this repository. Do not claim that the firmware has
  run on real hardware.

### Current limitations

- No published firmware binary or signed release.
- No verified hardware smoke test, display test, or on-device
  MikroTik connection.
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
