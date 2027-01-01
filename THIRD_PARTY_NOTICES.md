# Third-Party Notices

This file inventories third-party material in a public source
distribution of The Eye of MikroTik. It states what the distribution
contains, what a build downloads separately, and what remains
unverified. It grants no permission beyond the upstream license
named for each item.

Original project code is licensed under the MIT License (see
`LICENSE`, copyright 2026–2027 The Eye of MikroTik contributors).
The MIT terms cover original project code only. Third-party
material retains its own license.

This distribution contains source code and generated font data.
It contains no firmware binary, simulator binary, ESP-IDF
installation, or downloaded dependency. Statements about binary
distribution duties therefore describe obligations that apply
only if such a binary is later distributed.

## 1. Redistributed in this source distribution

### Generated Roboto fonts

Files:

- `src/ui/fonts/lv_font_roboto_20_ascii.c`
- `src/ui/fonts/lv_font_roboto_22_ascii.c`
- `src/ui/fonts/lv_font_roboto_26_ascii.c`
- `src/ui/fonts/lv_font_roboto_36_ascii.c`
- `src/ui/fonts/lv_font_roboto_42_ascii.c`

Each file contains glyph bitmaps for ASCII 0x20–0x7E generated
from Roboto. Glyph bitmaps, descriptors, and advances are
derived from the font; only layout metadata was patched after
generation. See `docs/fonts.md` and `scripts/regenerate-fonts.sh`.

- Typeface: Roboto, designed by Christian Robertson, ParaType,
  and Font Bureau.
- License: SIL Open Font License, Version 1.1.
- License text: `third_party/licenses/Roboto-OFL-1.1.txt`.
- Pinned source: `google/fonts` commit
  `d50d12f162efc7bde4ce60f64b03949c56c9f317`, file
  `ofl/roboto/Roboto[wdth,wght].ttf` (default instance: Regular).
- Source SHA-256:
  `d7598e12c5dbef095ff8272cfc55da0250bd07fbdecbac8a530b9b277872a134`
- Generator: `lv_font_conv` 1.5.3 (npm package `lv_font_conv@1.5.3`).
- Generator license: MIT, copyright 2018 authors — `third_party/licenses/lv_font_conv-1.5.3-LICENSE.txt`, byte-for-byte from the published 1.5.3 tarball (`package/LICENSE`); the npm registry record for 1.5.3 reports `"license": "MIT"`. The generator is installed only into a temporary directory by `scripts/regenerate-fonts.sh` and is not redistributed. Its output is the generated C files above; the tool itself is not included, so no MIT notice duty for the tool arises from redistributing the generated font data. The generated files remain under the OFL for Roboto.
- Regeneration: `scripts/regenerate-fonts.sh --check` generates
  into a temporary directory and compares all five files
  byte-for-byte without writing to `src/ui/fonts/`.
- Duty: retain the OFL text with the font software. Do not sell
  the font by itself. Derivative fonts remain under the OFL.

### LVGL configuration template

- File: `sim/lv_conf.h`
- The file header states: "Configuration file for v9.3.0".
- It is a configuration file derived from the LVGL v9.3.0
  template. Its terms follow LVGL (MIT), described in §2.

### License texts in `third_party/licenses/`

The files in this directory are redistributed so that the
licenses for the components in §2 and §3 can be inspected
without a build. They are not themselves project code:

- `Apache-2.0.txt` — canonical Apache License 2.0.
- `ESP-IDF-6.1.1-LICENSE.txt` — Apache License 2.0, as used
  by ESP-IDF 6.1.1.
- `esp-lcd-gc9a01-2.0.4-license.txt` — Apache License 2.0.
- `esp_lvgl_port-2.9.3-license.txt` — Apache License 2.0.
- `cmake_utilities-0.5.3-license.txt` — Apache License 2.0.
- `LVGL-9.3.0-LICENCE.txt` — MIT license, copyright 2025 LVGL Kft.
- `LVGL-9.3.0-COPYRIGHTS.md` — LVGL's list of third-party
  libraries and source locations.
- `Montserrat-OFL-1.1.txt` — SIL Open Font License 1.1.
- `Font-Awesome-5-Free-LICENSE.txt` — Font Awesome Free License
  (FortAwesome/Font-Awesome 5.15.4, `LICENSE.txt`), covering the
  Font Awesome 5 subset embedded in LVGL Montserrat bitmaps
  (§2). It states: fonts under SIL OFL 1.1, SVG/JS icons under
  CC BY 4.0, code under MIT. The LVGL header names only
  `FontAwesome5-...`; it does not name a Font Awesome 5.x patch
  release, so 5.15.4 is the last 5.x release and is recorded as
  the license source, not as a verified patch version of the
  font LVGL used.
- `Roboto-OFL-1.1.txt` — SIL Open Font License 1.1.
- `SDL2-LICENSE.txt` — zlib-style license for SDL2.
- `lv_font_conv-1.5.3-LICENSE.txt` — MIT License, copyright 2018 authors, from the `lv_font_conv` 1.5.3 npm package (`package/LICENSE`).

The five Apache-2.0 texts are byte-identical. The `lv_font_conv` text is the package's own MIT text; it is not bundled with the generated fonts. They are kept
separately only to name the component version each one was
checked against.

## 2. Downloaded separately for the firmware build

A firmware build downloads these components. They are not committed to this distribution. `managed_components/` is git-ignored. `main/idf_component.yml` and `dependencies.lock` now agree on LVGL 9.3.0, `espressif/esp_lcd_gc9a01` 2.0.4, and `espressif/esp_lvgl_port` 2.9.3; ESP-IDF is requested as `>=5.1` and locked at 6.1.1.

### LVGL — 9.3.0

- Lock and request: `dependencies.lock` and `main/idf_component.yml` — `lvgl/lvgl` 9.3.0. `sim/lv_conf.h` is the v9.3.0 template.
- License: MIT, copyright 2025 LVGL Kft.
- License text: `third_party/licenses/LVGL-9.3.0-LICENCE.txt`.
- Duty: include the copyright notice and permission notice in
  all copies or substantial portions of the software.
- The simulator build uses the same locked LVGL 9.3.0 copy
  when `managed_components/lvgl__lvgl` exists; otherwise
  `sim/CMakeLists.txt` downloads the v9.3.0 tarball from
  GitHub and verifies SHA-256
  `4933becfd3603b29158a5d04138139582836ef2bc17beb6c39dccda9cb0d32e7`.

LVGL bundles third-party libraries. The list is recorded in
`third_party/licenses/LVGL-9.3.0-COPYRIGHTS.md`: barcode/code128,
expat, FreeType (interfaces only), gifdec, lodepng, LZ4, Nayuki
QR, ThorVG, tiny_ttf/STB, TJPGD, TLSF, and mpaland/printf.
This distribution does **not** redistribute those libraries,
and their individual license texts are not copied into
`third_party/licenses/`.

Verified for the simulator only, in `sim/lv_conf.h`:
`LV_USE_THORVG`, `LV_USE_FREETYPE`, `LV_USE_TINY_TTF`,
`LV_USE_GIF`, `LV_USE_BARCODE`, `LV_USE_QRCODE`, and
`LV_USE_LZ4` are all `0`. The firmware build uses LVGL Kconfig defaults, which were not verified against a downloaded component. **Gap (binary distribution only):** before distributing a firmware binary, check the firmware's effective `LV_USE_*` settings and add license texts for any bundled LVGL library that is enabled. No such library is enabled in the simulator configuration.

### ESP-IDF — locked 6.1.1

- Lock: `dependencies.lock` — `idf` 6.1.1. `main/idf_component.yml` requests `idf: ">=5.1"`; the lock, not the range, names the version a build uses.
- ESP-IDF is an external installation. It is not bundled in
  this distribution.
- License: Apache License 2.0.
- License text: `third_party/licenses/ESP-IDF-6.1.1-LICENSE.txt`.

ESP-IDF itself bundles many components (for example FreeRTOS,
mbedTLS, and lwIP) under their own licenses. Those are not
inventoried here; the ESP-IDF license text covers the ESP-IDF
project itself. **Gap:** if a firmware binary is distributed,
an ESP-IDF component inventory and the Apache-2.0 notice and
state-change obligations for the distributed copies must be
produced from the actual ESP-IDF installation used.

### espressif/esp_lcd_gc9a01 — 2.0.4

- Lock and request: `dependencies.lock` and `main/idf_component.yml` — version 2.0.4.
- License: Apache License 2.0.
- License text:
  `third_party/licenses/esp-lcd-gc9a01-2.0.4-license.txt`.

### espressif/esp_lvgl_port — locked and requested 2.9.3

- Lock and request: version 2.9.3.
- License: Apache License 2.0.
- License text:
  `third_party/licenses/esp_lvgl_port-2.9.3-license.txt`.

### espressif/cmake_utilities — locked 0.5.3 (transitive)

- Pulled in by `esp_lcd_gc9a01`.
- License: Apache License 2.0.
- License text:
  `third_party/licenses/cmake_utilities-0.5.3-license.txt`.

### Montserrat fonts inside LVGL

Montserrat bitmaps ship inside LVGL; they are not separate
files in this distribution.

- License: SIL Open Font License, Version 1.1.
- License text: `third_party/licenses/Montserrat-OFL-1.1.txt`.
- Firmware: `sdkconfig.defaults` enables
  `CONFIG_LV_FONT_MONTSERRAT_14`, `_20`, `_26`, `_30`, `_32`,
  `_36`, and `_48`.
- Simulator: `sim/lv_conf.h` enables Montserrat 14, 20, and 22
  (and sets `LV_FONT_DEFAULT` to Montserrat 14).
- `src/ui/dashboard.c` falls back to LVGL Montserrat fonts
  when the bundled Roboto value font is not selected.
- **Font Awesome 5 subset inside Montserrat bitmaps.** LVGL
  9.3.0 ships no separate FontAwesome font file, but every
  `lv_font_montserrat_*.c` in `src/font` at `v9.3.0` (verified
  for sizes 8–48) carries a generator header naming a second
  input font, `FontAwesome5-Solid+Brands+Regular.woff`, for a
  set of codepoints starting at 61441 (0xF001). Example:
  `https://raw.githubusercontent.com/lvgl/lvgl/v9.3.0/src/font/lv_font_montserrat_20.c`.
  So the enabled Montserrat bitmaps below contain Font Awesome
  5 glyph bitmaps as part of the LVGL component — not as a
  separate font file in this distribution. Font Awesome Free
  fonts are under SIL OFL 1.1; the Font Awesome Free license
  text is `third_party/licenses/Font-Awesome-5-Free-LICENSE.txt`
  (source: FortAwesome/Font-Awesome 5.15.4 `LICENSE.txt`,
  `https://fontawesome.com/license/free`; OFL 1.1:
  `https://scripts.sil.org/OFL`; CC BY 4.0 for SVG/JS icons:
  `https://creativecommons.org/licenses/by/4.0/`). This
  attribution is conservative: it records the upstream
  inclusion shown by the LVGL generator header, without
  claiming which Font Awesome codepoints this project renders.
  Project code names only LVGL symbols (`LV_SYMBOL_UP`,
  `LV_SYMBOL_DOWN` in `src/ui/dashboard.c`); no code references
  Font Awesome by name. The bundled Roboto fonts (§1) are ASCII
  0x20–0x7E only and contain no Font Awesome glyphs.
- LVGL 9.3.0 also ships DejaVu Sans, SimSun, and Source Han Sans SC bitmaps. In `sim/lv_conf.h` those three fonts are disabled (`LV_FONT_DEJAVU_16_PERSIAN_HEBREW`, `LV_FONT_SIMSUN_*`, `LV_FONT_SOURCE_HAN_SANS_SC_*` are all `0`), and no project code references them. **Gap (binary distribution only):** re-verify the firmware's effective font configuration before distributing a binary; if any of those fonts is enabled, add its license text. The Font Awesome attribution above applies to source and binary alike, because it follows from the LVGL Montserrat bitmaps themselves, not from rendering.

## 3. Downloaded separately for the simulator

### SDL2 — host system library, simulator only

- `sim/CMakeLists.txt` calls `find_package(SDL2 REQUIRED)` and
  links `SDL2::SDL2`. `sim/lv_conf.h` sets `LV_USE_SDL` to 1.
- SDL2 is installed by the builder (for example `brew install
  sdl2` or `apt libsdl2-dev`). It is not bundled or committed.
- License: zlib-style license, copyright Sam Lantinga and
  contributors. License text:
  `third_party/licenses/SDL2-LICENSE.txt`.
- SDL2 uses this zlib-style license, not the LGPL. No LGPL
  relinking or source-offer duty applies to SDL2 itself.
- The version is unpinned. **Gap:** record the installed SDL2
  version at build time.

### Build tools

`lv_font_conv` 1.5.3 is installed into a temporary directory by `scripts/regenerate-fonts.sh` and is not bundled. License: MIT (copyright 2018 authors), verified from the published npm tarball for 1.5.3 and copied to `third_party/licenses/lv_font_conv-1.5.3-LICENSE.txt`. If the generator itself is ever redistributed, that MIT text must accompany it.

## 4. Other material in this distribution

- `docs/ui-prototype.html` — original project prototype; uses
  system fonts only. No third-party material identified.
- `docs/images/dashboard.png` — project screenshot: a 3x upscale (720x720) of a headless simulator render (`sim-shot`, mock/synthetic data only, no router, Wi-Fi, or private details; see `docs/development.md`). It shows the project's own UI built with LVGL 9.3.0 (MIT, section 2) using the bundled Roboto fonts (OFL-1.1, section 1) and LVGL Montserrat bitmaps (OFL-1.1, section 2), whose bitmap data also includes a Font Awesome 5 subset (OFL-1.1, section 2). The screenshot itself is a rendered image, not font or binary distribution; this notice records the font data behind the render and does not claim a specific Font Awesome glyph appears in the image. The image itself is project material under the root MIT `LICENSE`.
- `docs/references.md` — links to upstream documentation.
  Linked material is not redistributed.
- GitHub Actions workflows use `actions/checkout` pinned by
  commit SHA (`11d5960a326750d5838078e36cf38b85af677262`,
  v4) and `actions/dependency-review-action` pinned by commit
  SHA (`05fe4576374b728f0c523d6a13d64c25081e0803`, v4.8.3).
  Actions run in CI only; they are not bundled or linked into
  the project. Their licenses were not inventoried.

No icon files are bundled, and no Font Awesome font file is bundled. The UI uses LVGL symbols `LV_SYMBOL_UP` and `LV_SYMBOL_DOWN` in `src/ui/dashboard.c`, covered by the LVGL MIT terms in §2. Those symbols render through the enabled LVGL Montserrat bitmaps, which include a Font Awesome 5 subset (§2); attribution for that subset is recorded there and does not depend on whether a given symbol is drawn in a particular build or screenshot.

## 5. Version pins

`main/idf_component.yml` and `dependencies.lock` agree on LVGL 9.3.0, `espressif/esp_lcd_gc9a01` 2.0.4, and `espressif/esp_lvgl_port` 2.9.3. ESP-IDF is requested as `>=5.1` and locked at 6.1.1. Re-verify this file whenever a pin changes.

## 6. Outstanding rights gaps

1. **Firmware LVGL sub-libraries (binary distribution only)** — see §2. Effective firmware `LV_USE_*` settings are unverified.
2. **ESP-IDF binary distribution** — see §2. An inventory and
   Apache-2.0 notice material are required only if a firmware
   binary is distributed.
3. **Firmware font configuration (binary distribution only)** — see §2. DejaVu Sans, SimSun, and Source Han Sans SC are disabled in the simulator config only. The Font Awesome 5 subset attribution (§2) is not a gap: it follows from the LVGL Montserrat bitmaps in either configuration.
4. **SDL2 version** — see §3. Unpinned.
5. **GitHub Actions licenses** — see §4. CI only.
