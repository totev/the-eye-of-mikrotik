#!/usr/bin/env bash
# Guard: the firmware CI build must be credential-free.
# Fails if a local sdkconfig (the only place Wi-Fi / MikroTik
# credentials can live) is present, if any secret-looking
# environment variable is set, if sdkconfig.defaults or the
# generated build/config/sdkconfig.h contains a nonempty
# Wi-Fi / router secret, or if defaults are not fail-closed.
# Run before compilation in CI.
set -euo pipefail
cd "$(dirname "$0")/../.."

if [[ -f sdkconfig || -f sdkconfig.old || -f sdkconfig.bak ]]; then
  echo "credential-free: FAIL - local sdkconfig present; CI must build from sdkconfig.defaults only" >&2
  exit 1
fi

while IFS= read -r name; do
  [[ -n "$name" ]] || continue
  echo "credential-free: FAIL - secret-looking environment variable set: $name" >&2
  exit 1
done < <(env | cut -d= -f1 | grep -E '(_PASSWORD|_PASSWD|_SECRET|_TOKEN|_API_KEY)$' | grep -vE '^(GITHUB_TOKEN|T3_)' || true)

for key in CONFIG_ROUTER_DASH_MIKROTIK_TLS_INSECURE CONFIG_ROUTER_DASH_MIKROTIK_ALLOW_INSECURE_TLS CONFIG_ROUTER_DASH_MIKROTIK_ALLOW_PLAINTEXT; do
  if grep -qE "^${key}=y" sdkconfig.defaults 2>/dev/null; then
    echo "credential-free: FAIL - $key enabled in sdkconfig.defaults" >&2
    exit 1
  fi
done

# Nonempty secret values in tracked defaults or generated config.
# Only key names are printed, never values. Covers Wi-Fi/router
# SSID, username, password, secret and token CONFIG_* keys.
for cfg in sdkconfig.defaults build/config/sdkconfig.h; do
  [[ -f "$cfg" ]] || continue
  while IFS= read -r line; do
    [[ -n "$line" ]] || continue
    key="${line%%=*}"
    value="${line#*=}"
    # String values are quoted; skip empty strings and y/n booleans.
    if [[ "$value" == \"*\" ]]; then
      [[ -n "${value:1:${#value}-2}" ]] || continue
    else
      [[ "$value" == y || "$value" == n ]] && continue
      [[ -n "$value" ]] || continue
    fi
    echo "credential-free: FAIL - nonempty secret in $cfg: $key" >&2
    exit 1
  done < <(grep -E '^CONFIG_[A-Z0-9_]*(WIFI|MIKROTIK|ROUTER|DASH)[A-Z0-9_]*(SSID|PASSWORD|PASSWD|USERNAME|USER|SECRET|TOKEN|API_KEY)[A-Z0-9_]*=' "$cfg" || true)
done

echo "credential-free: OK - no sdkconfig, no secret env vars, no nonempty secrets, fail-closed defaults"
