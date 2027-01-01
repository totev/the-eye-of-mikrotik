#!/usr/bin/env bash
# Regression tests for scan-secrets.sh and check-credential-free.sh.
# All fixtures are synthetic, built from fragments at runtime, and
# live only in a mktemp dir; nothing is written to the tracked tree.
# No detectable secret literal appears in this file.
set -euo pipefail
unset GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE GIT_OBJECT_DIRECTORY \
  GIT_ALTERNATE_OBJECT_DIRECTORIES GIT_COMMON_DIR GIT_NAMESPACE \
  GIT_PREFIX GIT_CEILING_DIRECTORIES GIT_DISCOVERY_ACROSS_FILESYSTEM
export GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_SYSTEM=/dev/null
ROOT="$(cd "$(dirname "$0")/../.." && pwd -P)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
TMP="$(cd "$TMP" && pwd -P)"
export GIT_CEILING_DIRECTORIES="$(dirname "$TMP")"
mkdir -p "$TMP/scripts/ci" "$TMP/build/config"
cp "$ROOT/scripts/ci/scan-secrets.sh" "$ROOT/scripts/ci/check-credential-free.sh" "$TMP/scripts/ci/"
# Isolated disposable repository only: every Git call uses -C "$TMP"
# and the toplevel is verified before any staging or commit.
git -C "$TMP" init -q
[[ "$(git -C "$TMP" rev-parse --show-toplevel)" == "$TMP" ]]
git -C "$TMP" config user.email ci@example.invalid
git -C "$TMP" config user.name ci
pass=0; fail=0
check() { # check <desc> <expected_exit> <cmd...>
  local desc="$1" want="$2"; shift 2
  if "$@" >/dev/null 2>&1; then got=0; else got=$?; fi
  if [[ "$got" == "$want" ]]; then echo "ok - $desc"; pass=$((pass+1));
  else echo "FAIL - $desc (want $want, got $got)"; fail=$((fail+1)); fi
}

# Positive fixtures: credential assignment, key header, and token,
# each assembled from fragments so this file holds no literal.
pw_key='pass''word'; pw_val='hunter''2secret'
printf '%s = "%s"\n' "$pw_key" "$pw_val" > "$TMP/bad.txt"
printf '%s%s%s%s\n' '-----BE' 'GIN PRI' 'VATE KE' 'Y-----' > "$TMP/key.txt"
tok='gh''p_'; for _ in $(seq 1 36); do tok+='A'; done
printf '%s\n' "$tok" > "$TMP/tok.txt"
printf '# CONFIG_ROUTER_DASH_MIKROTIK_TLS_INSECURE is not set\n' > "$TMP/sdkconfig.defaults"
git -C "$TMP" add . && git -C "$TMP" commit -qm fixtures
check "scanner rejects real secrets" 1 "$TMP/scripts/ci/scan-secrets.sh"
git -C "$TMP" rm -q bad.txt key.txt tok.txt
# Negatives: identifiers, format strings, != comparison, payload literal.
{
  printf '.%s = settings->mikrotik_%s,\n' "$pw_key" "$pw_key"
  printf 'snprintf(pass_%s, sizeof(pass_%s), "%%s", config->%s);\n' 'word' 'word' "$pw_key"
  printf 'size_t pw_len = strlen(%s != NULL ? %s : "");\n' "$pw_key" "$pw_key"
  printf 'CHECK(api_encode_%s(frame, 3, "%s=overflow-payload") == 0);\n' 'word' "$pw_key"
  printf '%s = "CHANGE_ME"\n' "$pw_key"
} > "$TMP/neg.c"
git -C "$TMP" add . && git -C "$TMP" commit -qm negatives
check "scanner accepts code false positives" 0 "$TMP/scripts/ci/scan-secrets.sh"
printf 'CONFIG_ROUTER_DASH_WIFI_%s="%s"\n' 'PASSWORD' 'ab' >> "$TMP/sdkconfig.defaults"
check "scanner rejects short nonempty password literal" 1 "$TMP/scripts/ci/scan-secrets.sh"
sed -i '' '$d' "$TMP/sdkconfig.defaults"

printf 'CONFIG_ROUTER_DASH_WIFI_%s="%s"\n' 'PASSWORD' 's3''cret-va''lue' >> "$TMP/sdkconfig.defaults"
check "credential-free rejects nonempty Wi-Fi secret in defaults" 1 "$TMP/scripts/ci/check-credential-free.sh"
sed -i '' '$d' "$TMP/sdkconfig.defaults"
printf 'CONFIG_ROUTER_DASH_WIFI_%s=""\n' 'PASSWORD' >> "$TMP/sdkconfig.defaults"
printf 'CONFIG_ROUTER_DASH_MIKROTIK_USERNAME="%s"\n' 'ad''min' > "$TMP/build/config/sdkconfig.h"
check "credential-free rejects nonempty secret in generated config" 1 "$TMP/scripts/ci/check-credential-free.sh"
printf 'CONFIG_ROUTER_DASH_MIKROTIK_USERNAME=""\n' > "$TMP/build/config/sdkconfig.h"
check "credential-free accepts empty secrets" 0 "$TMP/scripts/ci/check-credential-free.sh"
touch "$TMP/sdkconfig"
check "credential-free rejects sdkconfig presence" 1 "$TMP/scripts/ci/check-credential-free.sh"

# Isolated --local / fail-closed cases in separate private temp trees.
LOCAL="$TMP/local-export"; mkdir -p "$LOCAL/scripts/ci" "$LOCAL/build" "$LOCAL/.git"
cp "$ROOT/scripts/ci/scan-secrets.sh" "$LOCAL/scripts/ci/"
printf '%s = "%s"\n' "$pw_key" 'ab' > "$LOCAL/short.txt"
check "local rejects short secret" 1 "$LOCAL/scripts/ci/scan-secrets.sh" --local
printf '%s = "CHANGE_ME"\n' "$pw_key" > "$LOCAL/clean.txt"; rm "$LOCAL/short.txt"
printf '%s = "%s"\n' "$pw_key" 'build-secret-ignored' > "$LOCAL/build/ignored.txt"
check "local clean source-only export, build excluded" 0 "$LOCAL/scripts/ci/scan-secrets.sh" --local
check "default mode fails closed outside Git" 2 "$LOCAL/scripts/ci/scan-secrets.sh"
printf '%s = "%s"\n' "$pw_key" 'linked-secret' > "$TMP/outside-secret.txt"; ln -s "$TMP/outside-secret.txt" "$LOCAL/link.txt"
check "local does not follow symlinks" 0 "$LOCAL/scripts/ci/scan-secrets.sh" --local
SHIM="$TMP/shim"; mkdir -p "$SHIM"
for t in grep find mktemp dirname rm; do ln -s "$(command -v "$t")" "$SHIM/$t"; done
check "missing git fails closed" 2 env -i PATH="$SHIM" GIT_CEILING_DIRECTORIES="$(dirname "$TMP")" "$(command -v bash)" "$TMP/scripts/ci/scan-secrets.sh"

echo "test-scan: $pass passed, $fail failed"
[[ "$fail" -eq 0 ]]
