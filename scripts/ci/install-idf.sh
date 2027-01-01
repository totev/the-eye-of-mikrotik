#!/usr/bin/env bash
# Install ESP-IDF (upstream, pinned) for CI. No credentials are used:
# the component registry is public and `idf.py build` uses
# sdkconfig.defaults only (call check-credential-free.sh first).
# Writes IDF_* paths to $GITHUB_ENV when running under Actions;
# otherwise prints them for eval.
set -euo pipefail
IDF_VERSION="${IDF_VERSION:-v6.1.1}"
IDF_ROOT="${IDF_ROOT:-$HOME/esp-idf}"
IDF_DIR="${IDF_DIR:-$IDF_ROOT/${IDF_VERSION}}"

if [[ ! -d "$IDF_DIR/tools" ]]; then
  git clone --depth 1 --branch "$IDF_VERSION" --recursive \
    https://github.com/espressif/esp-idf.git "$IDF_DIR"
fi
# Always run install.sh: the ~/esp-idf cache does not include the
# Python venv under ~/.espressif, so a cache hit otherwise leaves
# export.sh with no venv and idf.py runs under system Python.
# install.sh is idempotent and skips work that is already done.
# Upstream v6.1.1: install.sh takes a positional target, not --target.
"$IDF_DIR/install.sh" esp32c6

# Resolve Python AFTER activating the environment, so the venv
# interpreter wins over any system Python on PATH. A cache hit can
# restore a tree whose export.sh fails (partial/stale cache); under
# `set -e` sourcing it silently killed the job, so capture the
# failure, repair with install.sh, and retry once.
activate_idf() {
  set +e
  . "$IDF_DIR/export.sh" >"$tmp_export_log" 2>&1
  local rc=$?
  set -e
  if [[ $rc -ne 0 ]]; then
    echo "install-idf: export.sh failed (exit $rc), retrying after install.sh" >&2
    cat "$tmp_export_log" >&2
    "$IDF_DIR/install.sh" esp32c6
    set +e
    . "$IDF_DIR/export.sh" >"$tmp_export_log" 2>&1
    rc=$?
    set -e
    if [[ $rc -ne 0 ]]; then cat "$tmp_export_log" >&2; return $rc; fi
  fi
}
tmp_export_log="$(mktemp)"
trap 'rm -f "$tmp_export_log"' EXIT
activate_idf
IDF_PYTHON="$(command -v python || true)"
if [[ -z "$IDF_PYTHON" && -n "${VIRTUAL_ENV:-}" && -x "$VIRTUAL_ENV/bin/python" ]]; then
  IDF_PYTHON="$VIRTUAL_ENV/bin/python"
fi
[[ -n "$IDF_PYTHON" ]] || { echo "install-idf: no Python found after export.sh" >&2; exit 1; }

if [[ -n "${GITHUB_ENV:-}" ]]; then
  {
    echo "IDF_VERSION=$IDF_VERSION"
    echo "IDF_PATH=$IDF_DIR"
    echo "IDF_ACTIVATE=$IDF_DIR/export.sh"
    echo "IDF_PYTHON=$IDF_PYTHON"
    echo "IDF_CCACHE_ENABLE=0"
  } >> "$GITHUB_ENV"
else
  echo "IDF_VERSION=$IDF_VERSION IDF_PATH=$IDF_DIR IDF_ACTIVATE=$IDF_DIR/export.sh IDF_PYTHON=$IDF_PYTHON IDF_CCACHE_ENABLE=0"
fi
