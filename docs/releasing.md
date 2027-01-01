# Releasing

## Secret scan

Run the scanner in the mode that matches the tree:

- **Tracked mode (default, CI):** run `scripts/ci/scan-secrets.sh`
  inside a Git checkout. It scans `git ls-files` only and fails
  closed (exit 2) on missing git, no repository, git errors, an
  empty inventory, or unreadable input. Exit 1 means findings.
- **Local mode (standalone / source-only exports):** run
  `scripts/ci/scan-secrets.sh --local` outside Git. It scans regular
  files only, does not follow symlinks, and excludes `.git` and
  generated build directories (`build/`, `out/`, `managed_components/`).
  It reports scanned/excluded/finding counts and never secret values.

Do not use tracked mode on a source-only export: it fails closed
instead of reporting clean. Use `--local` there.

## Pre-release checks

- `./scripts/ci/test-scan.sh` — scanner and credential-free regressions.
- Build from the published, credential-free configuration (empty
  password fields). Personal binaries may embed live secrets; see
  `SECURITY.md`.
