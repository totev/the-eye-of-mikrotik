#!/usr/bin/env bash
# Redacted secret scan.
#
# Default (tracked) mode: scan `git ls-files` only, fail closed.
#   Any git error, missing git, no repository, empty inventory,
#   or unreadable / non-regular tracked input exits 2. Findings exit 1.
# --local mode: scan regular files in a standalone (non-Git) tree.
#   No symlink following; excludes .git and generated build
#   directories. Findings exit 1, I/O errors exit 2.
#
# Reports file:line, rule id, and counts only - never matched values.
# Credential rule: fires on a credential key assigned a quoted string
# literal (or a long unquoted token). Identifier RHS values,
# format strings (%s), comparisons (!=) and test payload literals do
# not fire. Password literals fire even when short (any nonempty
# value); other credential keys need length >= 4. Token/key
# patterns fire anywhere.
set -euo pipefail
shopt -s nocasematch  # grep -i and =~ must agree on credential keys

mode="tracked"
case "${1:-}" in
  "") ;;
  --local) mode="local" ;;
  -h|--help) echo "usage: $0 [--local]"; exit 0 ;;
  *) echo "secret-scan: unknown argument: $1" >&2; exit 2 ;;
esac
[[ $# -le 1 ]] || { echo "secret-scan: too many arguments" >&2; exit 2; }

ROOT="$(cd "$(dirname "$0")/../.." && pwd)" || { echo "secret-scan: cannot resolve root" >&2; exit 2; }
cd "$ROOT" || { echo "secret-scan: cannot enter root" >&2; exit 2; }
[[ -d "$ROOT" && -r "$ROOT" ]] || { echo "secret-scan: root unreadable" >&2; exit 2; }

fail=0
scanned=0
excluded=0
findings=0

patterns=(
  '-----BEGIN (RSA |EC |OPENSSH |PGP )?PRIVATE KEY-----'
  'gh[pousr]_[A-Za-z0-9]{20,}|github_pat_[A-Za-z0-9_]{20,}'
  'AKIA[0-9A-Z]{16}'
  'xox[baprs]-[A-Za-z0-9-]{10,}'
)
cred_re="(password|passwd|passphrase|api[_-]?key|secret|token)[[:space:]]*[:=][[:space:]]*(\"[^\"]*\"|'[^']*'|[^[:space:]\"'][^[:space:]]{23,})"

is_placeholder() { case "$1" in CHANGE_ME*|example*|placeholder*|redacted*|dummy*|your_*|\<*) return 0;; *) return 1;; esac; }

is_excluded_path() {
  case "$1" in
    src/ui/fonts/*|dependencies.lock) return 0 ;;
    *) return 1 ;;
  esac
}

scan_file() {
  local file="$1" tmp
  tmp="$(mktemp)" || { echo "secret-scan: cannot create temp file" >&2; exit 2; }
  [[ -L "$file" ]] && { echo "secret-scan: symlink, not a regular file: $file" >&2; rm -f "$tmp"; exit 2; }
  [[ -f "$file" && -r "$file" ]] || { echo "secret-scan: unreadable or non-regular file: $file" >&2; rm -f "$tmp"; exit 2; }
  rc=0; grep -Iq . "$file" 2>/dev/null || rc=$?; [[ $rc -le 1 ]] || { echo "secret-scan: cannot read: $file" >&2; rm -f "$tmp"; exit 2; }
  scanned=$((scanned + 1))
  # Credential assignments.
  rc=0; grep -niE "$cred_re" "$file" >"$tmp" 2>/dev/null || rc=$?
  [[ $rc -le 1 ]] || { echo "secret-scan: grep failed on: $file" >&2; rm -f "$tmp"; exit 2; }
  while IFS= read -r match; do
    [[ -n "$match" ]] || continue
    line_no="${match%%:*}"; rest="${match#*:}"
    if [[ "$rest" =~ $cred_re ]]; then
      key="${BASH_REMATCH[1]}"; raw="${BASH_REMATCH[2]}"
      if [[ "$raw" == \"*\" || "$raw" == \'*\' ]]; then
        lit="${raw:1:${#raw}-2}"
        [[ "$lit" == *'%'* ]] && continue
        [[ -n "$lit" ]] || continue
        case "$key" in *password*|*passwd*|*passphrase*) : ;; *) (( ${#lit} >= 4 )) || continue ;; esac
        is_placeholder "$lit" && continue
        echo "secret-scan: $file:$line_no matched rule CREDENTIAL_ASSIGNMENT (value redacted)"
        fail=1; findings=$((findings + 1))
      else
        [[ "$raw" =~ ^[A-Za-z0-9_+/=-]*[0-9][A-Za-z0-9_+/=-]*[A-Za-z] ]] || continue
        echo "secret-scan: $file:$line_no matched rule CREDENTIAL_ASSIGNMENT (value redacted)"
        fail=1; findings=$((findings + 1))
      fi
    fi
  done <"$tmp"
  rc=0; grep -nE -e "${patterns[0]}" -e "${patterns[1]}" -e "${patterns[2]}" -e "${patterns[3]}" "$file" >"$tmp" 2>/dev/null || rc=$?
  [[ $rc -le 1 ]] || { echo "secret-scan: grep failed on: $file" >&2; rm -f "$tmp"; exit 2; }
  while IFS= read -r match; do
    [[ -n "$match" ]] || continue
    echo "secret-scan: $file:${match%%:*} matched rule TOKEN_PATTERN (value redacted)"
    fail=1; findings=$((findings + 1))
  done <"$tmp"
  rm -f "$tmp"
}

if [[ "$mode" == "tracked" ]]; then
  command -v git >/dev/null 2>&1 || { echo "secret-scan: git not found (required for tracked mode)" >&2; exit 2; }
  git rev-parse --is-inside-work-tree >/dev/null 2>&1 || { echo "secret-scan: not inside a Git work tree" >&2; exit 2; }
  inventory="$(mktemp)" || exit 2
  if ! git ls-files -z >"$inventory" 2>/dev/null; then echo "secret-scan: git ls-files failed" >&2; rm -f "$inventory"; exit 2; fi
  [[ -s "$inventory" ]] || { echo "secret-scan: empty tracked inventory" >&2; rm -f "$inventory"; exit 2; }
  while IFS= read -r -d '' file; do
    if is_excluded_path "$file"; then excluded=$((excluded + 1)); continue; fi
    scan_file "$file"
  done <"$inventory"
  rm -f "$inventory"
  echo "secret-scan: scanned=$scanned excluded=$excluded findings=$findings mode=tracked"
else
  excluded=0
  while IFS= read -r -d '' _f; do excluded=$((excluded + 1)); done < <(find . -type d \( -name .git -o -name build -o -name out -o -name managed_components \) -prune -print0 2>/dev/null | while IFS= read -r -d '' d; do find "$d" -type f -print0 2>/dev/null; done)
  while IFS= read -r -d '' file; do
    if is_excluded_path "${file#./}"; then excluded=$((excluded + 1)); continue; fi
    scan_file "$file"
  done < <(find . \( -type d \( -name .git -o -name build -o -name out -o -name managed_components \) -prune \) -o -type f -print0 2>/dev/null)
  [[ $scanned -gt 0 || $excluded -gt 0 ]] || { echo "secret-scan: no files found" >&2; exit 2; }
  echo "secret-scan: scanned=$scanned excluded=$excluded findings=$findings mode=local"
fi

if [[ "$fail" -ne 0 ]]; then
  echo "secret-scan: FAILED - review findings above (values were not printed)"
  exit 1
fi
echo "secret-scan: clean"
