# Bundled Roboto fonts

Five generated LVGL fonts live in `src/ui/fonts/`:

| File | Size | BPP | Range | Used by |
|---|---|---|---|---|
| `lv_font_roboto_20_ascii.c` | 20 px | 8 | 0x20–0x7E | `src/ui/wifi_status.c` |
| `lv_font_roboto_22_ascii.c` | 22 px | 4 | 0x20–0x7E | `src/ui/dashboard.c` |
| `lv_font_roboto_26_ascii.c` | 26 px | 8 | 0x20–0x7E | `src/ui/wifi_status.c` |
| `lv_font_roboto_36_ascii.c` | 36 px | 8 | 0x20–0x7E | (reserved) |
| `lv_font_roboto_42_ascii.c` | 42 px | 4 | 0x20–0x7E | `src/ui/dashboard.c` |

All five use `--no-compress --force-fast-kern-format` and were generated
for LVGL 9 (`.get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt`,
`.get_glyph_bitmap = lv_font_get_bitmap_fmt_txt`). The project pins `lvgl/lvgl` to `9.3.0` in `main/idf_component.yml`
(registry source; `dependencies.lock` locks 9.3.0 — see
`THIRD_PARTY_NOTICES.md`).

## Provenance

- **Typeface:** Roboto, designed by Christian Robertson, ParaType and
  Font Bureau; source repository `googlefonts/roboto-classic`.
- **License:** SIL Open Font License, Version 1.1 (`third_party/licenses/Roboto-OFL-1.1.txt`,
  byte-identical to `ofl/roboto/OFL.txt` in `google/fonts` at the pin below).
- **Pinned upstream:** `google/fonts` commit
  `d50d12f162efc7bde4ce60f64b03949c56c9f317`,
  file `ofl/roboto/Roboto[wdth,wght].ttf` (variable font; default
  instance is Regular, weight 400, width 100).
- **Source SHA256:** `d7598e12c5dbef095ff8272cfc55da0250bd07fbdecbac8a530b9b277872a134`.
- **Generator:** `lv_font_conv` 1.5.3 (npm; the latest release).
- **Regeneration:** `scripts/regenerate-fonts.sh` — isolated `npm`
  install into a temporary directory, no global installs, no personal
  paths. Running it without arguments writes `src/ui/fonts/`; running
  it with `--check` generates into a temporary directory and verifies
  the checked-in files are byte-identical without writing anything.

## Metadata patch

`lv_font_conv` 1.5.3 emits neither the LVGL 9.6 `cap_height`/`x_height`
fields nor `static_bitmap`, and its derived line boxes clip the 20 px
and 26 px sizes. The script therefore applies one explicit,
deterministic patch after generation (glyph bitmaps, descriptors and
advances are never touched):

| Size | line_height | base_line | cap_height | x_height |
|---|---|---|---|---|
| 20 | 24 | 5 | 14 | 11 |
| 22 | 25 | 6 | 16 | 12 |
| 26 | 32 | 7 | 18 | 14 |
| 36 | 43 | 9 | 26 | 19 |
| 42 | 46 | 10 | 30 | 22 |

`cap_height`/`x_height` are the pinned font's OS/2 `sCapHeight` (1456)
and `sxHeight` (1082), scaled by size/2048 (unitsPerEm) and rounded.
The 20 px line height (22 → 24) and the 26 px line height/base_line
(28/6 → 32/7) preserve the layout the UI was built against; all other
line heights are the generator's values. `static_bitmap` is set to 1
(the bitmaps are uncompressed `const` arrays). Both new fields are
guarded (`LV_VERSION_CHECK(9, 6, 0)` for cap/x height,
`LV_VERSION_CHECK(9, 3, 0)` for `static_bitmap`), so the files still
compile against the locked LVGL 9.3.0. The recorded `Opts` line is
normalised to a repository-relative form and an `__has_include`
include guard is added, so output does not depend on the temporary
working directory.

## Verification status (2027-01-01)

All five files were regenerated from the pinned variable font with
`lv_font_conv` 1.5.3 plus the metadata patch above, replacing the
previous checked-in files, which recorded two unpinned sources (a bare
`Roboto-Regular.ttf` and `/tmp/Roboto-Variable.ttf`) and no checksums.
Against the previous files, every size has 96 glyphs, the same
0x20–0x7E coverage and identical advances; glyph boxes differ by at
most 1 px on 2–3 glyphs per size (8-bpp sizes only; 22 px and 42 px
descriptors are identical). `scripts/regenerate-fonts.sh --check`
passes (all five byte-identical), and all five files compile
stand-alone against the locked LVGL 9.3.0 in
`managed_components/lvgl__lvgl` (isolated `/tmp` build, project
`sim/lv_conf.h`).
