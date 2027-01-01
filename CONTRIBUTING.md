# Contributing

Thank you for considering a contribution to this ESP32-C6 / LVGL dashboard
project for a MikroTik router.

## Before you start

- Read `SECURITY.md` before reporting a vulnerability. Do not open a public
  issue for a security problem.
- Read `CODE_OF_CONDUCT.md` and follow it in issues, pull requests, and reviews.
- Search existing issues and pull requests first. Open a discussion only if
  the repository owner enables one; otherwise use an issue template.

## Report an issue

Use an issue template under `.github/ISSUE_TEMPLATE/`. Include only what is
needed to reproduce the problem.

### Never publish private data

Remove all of the following before posting:

- Wi-Fi SSIDs, passwords, and other network credentials
- Router hostnames, IP addresses, MAC addresses, serial numbers, and
  identifiers that identify a person or network
- Router configuration, API credentials, tokens, and keys
- Unredacted serial logs, packet captures, screenshots, or firmware dumps
- Firmware binaries or build artifacts from a private device

If you must show a log, redact identifiers first and keep only the lines
needed. If a safe reproduction is not possible without private data, describe
the steps in words instead.

## Contribute code

1. Fork the repository and create a focused branch.
2. Keep each change small and related to one issue or one behaviour.
3. Run the checks that apply to your change before opening a pull request:

   ```sh
   make test
   make sim-shot
   ./scripts/format.sh --check
   ./scripts/lint.sh
   ```

   These commands are the ones used by `.github/workflows/check.yml` and the
   helper scripts. `scripts/lint.sh` may need a local ESP-IDF installation
   to generate `sdkconfig.h`; say so in the pull request if you could not run
   it locally.
4. Open a pull request with `.github/pull_request_template.md` completed.

Do not commit generated font files under `src/ui/fonts/` by hand; they are
produced by `lv_font_conv`. Do not commit local tooling state such as
`eim_config.toml` changes that contain local paths unless the change is
intentional and reviewed.

## Pull request expectations

- State what changed, why, and how you tested it.
- Link the issue the change closes, if one exists.
- Call out hardware, firmware, or simulator behaviour you could not test.
- Keep formatting consistent with `scripts/format.sh`.
- Do not add secrets, private network data, or unredacted logs to the change.

## Questions

Use an issue template that fits the question. If no template fits, use the
blank issue only after checking that the repository enables it for that use.

Owners decide what is accepted. A contribution does not guarantee inclusion
or a response time.
