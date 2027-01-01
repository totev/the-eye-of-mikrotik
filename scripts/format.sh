#!/usr/bin/env bash
# Format (or, with --check, verify) all hand-written C sources.
# Generated font files are excluded: they are produced by lv_font_conv.
set -euo pipefail
cd "$(dirname "$0")/.."

FILES=$(find src include test/native \
  \( -iname '*.c' -o -iname '*.h' \) \
  ! -path 'src/ui/fonts/*' ! -path 'build/*' | sort)

if [[ "${1:-}" == "--check" ]]; then
  clang-format --dry-run --Werror $FILES
else
  clang-format -i $FILES
fi
