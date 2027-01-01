#!/usr/bin/env bash
# Lint: clang-format check + cppcheck + clang-tidy.
# CLANG_TIDY can point at a specific clang-tidy binary.
set -euo pipefail
cd "$(dirname "$0")/.."

IDF_TARGET="${IDF_TARGET:-esp32c6}"
IDF_VERSION="${IDF_VERSION:-v6.1.1}"

fail() { echo "lint.sh: $*" >&2; exit 1; }

for tool in clang-format cppcheck; do
  command -v "$tool" >/dev/null || fail "$tool not found on PATH"
done
CLANG_TIDY_BIN="${CLANG_TIDY:-$(command -v clang-tidy || true)}"
[[ -n "$CLANG_TIDY_BIN" ]] || fail "clang-tidy not found on PATH (set CLANG_TIDY to a binary)"

# cppcheck/clang-tidy read generated sdkconfig.h (CONFIG_* macros).
# Without it, undefined macros evaluate to 0 and produce false
# positives (e.g. the GPIO uniqueness guard in hardware_config.h).
# Reuse a normal build's header when present; otherwise generate
# one only in an isolated build dir / SDKCONFIG (see below), never
# via a default set-target that would rewrite the root sdkconfig.
# Prefer an already-activated ESP-IDF (IDF_PATH set, e.g. CI export.sh
# or a shell that sourced the EIM activate script); only activate
# from the EIM defaults when no IDF_PATH is present. Never rely on
# the implicit default target: without set-target, reconfigure picks
# esp32 (Xtensa) instead of this project's esp32c6 (RISC-V).
SDKCONFIG_H_DIR="build/config"
if [[ ! -f "$SDKCONFIG_H_DIR/sdkconfig.h" ]]; then
  LINT_BUILD_DIR="${LINT_BUILD_DIR:-build-lint}"
  case "$LINT_BUILD_DIR" in /*) ;; *) LINT_BUILD_DIR="$PWD/$LINT_BUILD_DIR" ;; esac
  LINT_SDKCONFIG="${LINT_SDKCONFIG:-$LINT_BUILD_DIR/sdkconfig}"
  case "$LINT_SDKCONFIG" in /*) ;; *) LINT_SDKCONFIG="$PWD/$LINT_SDKCONFIG" ;; esac
  mkdir -p "$LINT_BUILD_DIR" "$(dirname "$LINT_SDKCONFIG")"
  echo "== reconfigure (isolated: $LINT_SDKCONFIG, $LINT_BUILD_DIR/config/sdkconfig.h, target $IDF_TARGET) =="

  IDF_ACTIVATE="${IDF_ACTIVATE:-}"
  if [[ -z "${IDF_PATH:-}" ]]; then
    # Not activated yet: use the EIM layout unless IDF_ACTIVATE was
    # given explicitly (e.g. upstream export.sh in CI).
    IDF_ACTIVATE="${IDF_ACTIVATE:-$HOME/.espressif/tools/activate_idf_${IDF_VERSION}.sh}"
    [[ -f "$IDF_ACTIVATE" ]] || fail "IDF_PATH is not set and no activation script found at $IDF_ACTIVATE; activate ESP-IDF first or set IDF_PATH / IDF_ACTIVATE"
    # EIM activation scripts refuse to be sourced when $0 is not a
    # shell (is_sourced checks $0) and reference unbound variables,
    # so activate in a child shell and import its environment here.
    # Aliases from activation are not needed: idf.py is run directly.
    act_log="$(mktemp)"
    # First argument to -c becomes $0; use "bash" so is_sourced passes.
    if ! act_env="$(bash -c 'set +u; . "$1" >"$2" 2>&1; env' bash "$IDF_ACTIVATE" "$act_log")"; then
      cat "$act_log" >&2; rm -f "$act_log"
      fail "ESP-IDF activation failed ($IDF_ACTIVATE)"
    fi
    rm -f "$act_log"
    while IFS='=' read -r key value; do
      case "$key" in IDF_*|ESP_*|OPENOCD_SCRIPTS|VIRTUAL_ENV|PATH) export "$key=$value" ;; esac
    done <<< "$act_env"
  fi
  [[ -n "${IDF_PATH:-}" ]] || fail "IDF_PATH is still unset after activation"
  [[ -f "$IDF_PATH/tools/idf.py" ]] || fail "idf.py not found at $IDF_PATH/tools/idf.py"

  # Resolve the Python interpreter after activation, so the IDF venv
  # wins over a system Python on PATH.
  IDF_PYTHON="${IDF_PYTHON:-$(command -v python || true)}"
  if [[ -z "$IDF_PYTHON" && -n "${VIRTUAL_ENV:-}" && -x "$VIRTUAL_ENV/bin/python" ]]; then
    IDF_PYTHON="$VIRTUAL_ENV/bin/python"
  fi
  [[ -n "$IDF_PYTHON" ]] || fail "no Python found after ESP-IDF activation (set IDF_PYTHON)"

  IDF_ARGS=(-B "$LINT_BUILD_DIR" -D "SDKCONFIG=$LINT_SDKCONFIG")
  "$IDF_PYTHON" "$IDF_PATH/tools/idf.py" "${IDF_ARGS[@]}" set-target "$IDF_TARGET"
  "$IDF_PYTHON" "$IDF_PATH/tools/idf.py" "${IDF_ARGS[@]}" reconfigure
  SDKCONFIG_H_DIR="$LINT_BUILD_DIR/config"
  [[ -f "$SDKCONFIG_H_DIR/sdkconfig.h" ]] || fail "isolated reconfigure did not generate $SDKCONFIG_H_DIR/sdkconfig.h"
  grep -qx "#define CONFIG_IDF_TARGET \"$IDF_TARGET\"" "$SDKCONFIG_H_DIR/sdkconfig.h" || fail "isolated sdkconfig.h does not declare CONFIG_IDF_TARGET \"$IDF_TARGET\""
fi

echo "== clang-format =="
./scripts/format.sh --check

echo "== cppcheck =="
# Suppressions: unusedStructMember fires on header-only struct
# definitions (false positive when files are analysed separately);
# subtractPointers fires on the ESP-IDF _binary_* embed idiom.
cppcheck --enable=warning,style,performance,portability \
  --inline-suppr --error-exitcode=1 --quiet \
  --suppress=missingIncludeSystem --suppress=missingInclude \
  --suppress=unusedStructMember \
  --suppress=subtractPointers \
  --std=c99 -I include -I "$SDKCONFIG_H_DIR" \
  $(find src include test/native \( -iname '*.c' -o -iname '*.h' \) \
     ! -path 'src/ui/fonts/*' ! -path 'build/*' | sort)

echo "== clang-tidy =="
# Only the pure, host-testable modules: clang-tidy cannot parse the
# GCC newlib headers in build/compile_commands.json, so the
# ESP-IDF-dependent sources are covered by cppcheck above.
"$CLANG_TIDY_BIN" --warnings-as-errors='' \
  --extra-arg-before=-std=c99 --extra-arg=-Iinclude \
  src/net/api_codec.c src/dsp/signal_processing.c \
  src/data/mikrotik_data.c src/data/mock_data.c
