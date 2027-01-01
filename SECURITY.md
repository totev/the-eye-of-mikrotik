# Security notes

## Plaintext Wi-Fi and router passwords in NVS

Wi-Fi and router credentials are stored in NVS as plaintext
(`src/app/settings.c`). There is no encryption at rest for these
values in the current firmware. Anyone with physical access to the
flash can read them with a flash dump (e.g. via the serial/bootloader
interface). The same applies to personal build artifacts that embed
configuration, and to backups or copies of flash images: treat any
personal binary, `sdkconfig`, or flash dump as containing live
secrets.

TLS does not change this. TLS protects credentials and traffic in
transit to the router; it provides no protection for values at rest
on the device, in backups, or in personal binaries. Do not rely on
TLS as a substitute for at-rest protection.

This document makes no claim that any setting encrypts NVS or that
any procedure securely erases flash. No encryption setting is
changed by this project, and no secure-erasure claim is made.

## Practical mitigations

- Keep personal builds, `sdkconfig`, certificates, and flash dumps
  out of Git and out of shared backups. Use `--local` secret scanning
  on standalone exports (see `docs/releasing.md`).
- Use a unique, strong Wi-Fi password and a unique router password;
  rotate them if a device or backup is lost or shared.
- Keep physical access to deployed devices restricted.
- Before sharing a binary, confirm it was built from the published,
  credential-free configuration (empty password fields).
- Scan with `scripts/ci/scan-secrets.sh` (tracked mode in CI;
  `--local` for source-only exports). Findings report location and
  rule only, never secret values.
