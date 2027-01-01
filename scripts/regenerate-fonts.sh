#!/usr/bin/env bash
# Regenerate the bundled Roboto ASCII fonts from a pinned, checksummed
# upstream variable font. Deterministic: every run downloads the same
# input, installs the same lv_font_conv into a temporary directory, and
# applies the same metadata patch (see below), so repeated runs produce
# byte-identical files.
#
# Usage:
#   scripts/regenerate-fonts.sh          regenerate src/ui/fonts/*.c
#   scripts/regenerate-fonts.sh --check  generate into a temporary
#                                        directory and verify the
#                                        checked-in files are
#                                        byte-identical (no writes)
#
# Pinned inputs (see docs/fonts.md):
#   Roboto variable font: google/fonts @ d50d12f162efc7bde4ce60f64b03949c56c9f317
#     ofl/roboto/Roboto[wdth,wght].ttf (default instance: Regular)
#   lv_font_conv: npm package lv_font_conv@1.5.3 (isolated install, no globals)
# Requires: curl, npm (Node.js), python3, sha256sum (or shasum).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
FONTS_DIR="$ROOT/src/ui/fonts"

ROBOTO_COMMIT="d50d12f162efc7bde4ce60f64b03949c56c9f317"
ROBOTO_URL="https://raw.githubusercontent.com/google/fonts/${ROBOTO_COMMIT}/ofl/roboto/Roboto%5Bwdth%2Cwght%5D.ttf"
ROBOTO_SHA256="d7598e12c5dbef095ff8272cfc55da0250bd07fbdecbac8a530b9b277872a134"
LV_FONT_CONV_VERSION="1.5.3"

MODE="write"
if [ "${1:-}" = "--check" ]; then
  MODE="check"
elif [ -n "${1:-}" ]; then
  echo "Usage: $0 [--check]" >&2
  exit 2
fi

if command -v sha256sum >/dev/null 2>&1; then
  sha256() { sha256sum "$1" | awk '{print $1}'; }
else
  sha256() { shasum -a 256 "$1" | awk '{print $1}'; }
fi

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$WORK/dl" "$WORK/out"

cd "$WORK"
npm init -y >/dev/null
npm install --no-fund --no-audit --ignore-scripts "lv_font_conv@${LV_FONT_CONV_VERSION}" >/dev/null
curl -fsSL -o dl/Roboto-variable.ttf "$ROBOTO_URL"

actual_sha="$(sha256 dl/Roboto-variable.ttf)"
if [ "$actual_sha" != "$ROBOTO_SHA256" ]; then
  echo "ERROR: Roboto checksum mismatch: $actual_sha (expected $ROBOTO_SHA256)" >&2
  exit 1
fi

# Sizes and bpp, in deterministic order.
for size in 20 22 26 36 42; do
  bpp=8
  [ "$size" = 22 ] || [ "$size" = 42 ] && bpp=4
  name="lv_font_roboto_${size}_ascii"
  ./node_modules/.bin/lv_font_conv \
    --font dl/Roboto-variable.ttf \
    --range 0x20-0x7E --size "$size" --bpp "$bpp" \
    --format lvgl --output "out/${name}.c" \
    --no-compress --force-fast-kern-format --lv-font-name "$name" >/dev/null
done

# Metadata patch. lv_font_conv 1.5.3 emits neither the LVGL 9.6
# cap_height/x_height fields nor static_bitmap, and it derives
# line_height/base_line from the font's typographic metrics, which
# clip the 20 px and 26 px line boxes. The patch restores the layout
# metrics the UI was built against, for every size:
#   line_height/base_line: 20 px 24/5, 26 px 32/7 (adjusted);
#     22 px 25/6, 36 px 43/9, 42 px 46/10 (generator values kept).
#   cap_height/x_height: OS/2 sCapHeight (1456) and sxHeight (1082)
#     of the pinned font, scaled by size/2048 (unitsPerEm) and rounded.
#   static_bitmap: 1 -- bitmaps are uncompressed const arrays.
# It also normalises the recorded Opts line to a deterministic,
# repository-relative form and adds the __has_include guard, so the
# output does not depend on the temporary working directory.
# Glyph bitmaps, glyph descriptors and advances are never touched.
python3 - "$WORK/out" <<'PY'
import re
import sys
from pathlib import Path

# size -> (line_height, base_line, cap_height, x_height)
METRICS = {
    20: (24, 5, 14, 11),
    22: (25, 6, 16, 12),
    26: (32, 7, 18, 14),
    36: (43, 9, 26, 19),
    42: (46, 10, 30, 22),
}
GUARD = (
    "#ifdef __has_include\n"
    '    #if __has_include("lvgl.h")\n'
    "        #ifndef LV_LVGL_H_INCLUDE_SIMPLE\n"
    "            #define LV_LVGL_H_INCLUDE_SIMPLE\n"
    "        #endif\n"
    "    #endif\n"
    "#endif\n"
    "\n"
)

for size, (line_height, base_line, cap_height, x_height) in METRICS.items():
    name = f"lv_font_roboto_{size}_ascii"
    bpp = 4 if size in (22, 42) else 8
    path = Path(sys.argv[1]) / f"{name}.c"
    text = path.read_text()

    opts = (
        f" * Opts: --font Roboto[wdth,wght].ttf --range 0x20-0x7E "
        f"--size {size} --bpp {bpp} --format lvgl "
        f"--output src/ui/fonts/{name}.c --no-compress "
        f"--force-fast-kern-format --lv-font-name {name}\n"
    )
    text, n = re.subn(r" \* Opts: .*\n", opts, text, count=1)
    assert n == 1, f"{name}: Opts line not found"

    if GUARD not in text:
        marker = "#ifdef LV_LVGL_H_INCLUDE_SIMPLE\n"
        assert marker in text, f"{name}: include marker not found"
        text = text.replace(marker, GUARD + marker, 1)

    text, n = re.subn(r"(\.line_height = )\d+", rf"\g<1>{line_height}", text, count=1)
    assert n == 1, f"{name}: line_height not found"
    text, n = re.subn(r"(\.base_line = )\d+", rf"\g<1>{base_line}", text, count=1)
    assert n == 1, f"{name}: base_line not found"

    cap_block = (
        "#if LV_VERSION_CHECK(9, 6, 0) || LVGL_VERSION_MAJOR >= 10\n"
        f"    .cap_height = {cap_height},           /*Cap height of the font*/\n"
        f"    .x_height = {x_height},               /*x-height of the font*/\n"
        "#endif\n"
    )
    base_line_re = re.compile(r"(    \.base_line = \d+,[^\n]*\n)")
    text, n = base_line_re.subn(lambda m: m.group(1) + cap_block, text, count=1)
    assert n == 1, f"{name}: base_line insertion point not found"

    static_block = (
        "#if LV_VERSION_CHECK(9, 3, 0) || LVGL_VERSION_MAJOR >= 10\n"
        "    .static_bitmap = 1,    /*Bitmaps are stored as const so they are always static if not compressed */\n"
        "#endif\n"
        "\n"
    )
    dsc_re = re.compile(r"(    \.dsc = &font_dsc,[^\n]*\n)")
    text, n = dsc_re.subn(lambda m: static_block + m.group(1), text, count=1)
    assert n == 1, f"{name}: .dsc insertion point not found"

    path.write_text(text)
PY

fail=0
for size in 20 22 26 36 42; do
  name="lv_font_roboto_${size}_ascii"
  if [ "$MODE" = "check" ]; then
    if cmp -s "$WORK/out/${name}.c" "$FONTS_DIR/${name}.c"; then
      echo "IDENTICAL: ${name}.c"
    else
      echo "DIFFERS:   ${name}.c" >&2
      fail=1
    fi
  else
    cp "$WORK/out/${name}.c" "$FONTS_DIR/${name}.c"
    echo "Wrote: ${name}.c"
  fi
done

if [ "$fail" -ne 0 ]; then
  echo "Result: checked-in fonts do not match regeneration." >&2
  exit 1
fi
if [ "$MODE" = "check" ]; then
  echo "Result: all fonts reproduced exactly."
else
  echo "Result: regenerated all fonts."
fi
