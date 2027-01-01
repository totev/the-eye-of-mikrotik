# Troubleshooting

> Symptom descriptions come from the source code and Kconfig
> help text. Remedies marked **[unverified]** were not exercised
> on hardware for this documentation set.

## Safety first

Do not paste real Wi-Fi or MikroTik passwords, private keys, CA
files, `sdkconfig`, or raw serial logs into public reports.
Redact credentials; use synthetic values (`192.0.2.10`,
`example-*`) in shared examples.

## No display / wrong colours

| Symptom | Check |
|---|---|
| Blank display | Power (3.3 V on VCC, GND connected), CS/DC/RST wiring, RST not floating. See [hardware.md](hardware.md). |
| Wrong colours / mirrored image | `menuconfig` → Router Dash → Hardware: `mirror_x`, `mirror_y`, `swap_xy`, `color_invert`, SPI clock. Check `sdkconfig` first — a stale local value overrides defaults. Change one variable at a time. |
| Garbled text | Try the colour-cycle smoke test (`menuconfig` → Router Dash → Hardware) to isolate panel vs. rendering. |
| Display works in simulator but not on hardware | The simulator has no HAL; confirm firmware was built after the last `menuconfig` change. |

## No serial output / flash fails

- Confirm the board is plugged in and `make flash PORT=<port>`
  matches the actual device (`/dev/cu.usbmodem*`,
  `/dev/cu.wchusbserial*`, or `/dev/cu.SLAB*`).
- `make flash` builds first; fix build errors before flashing.
- Do not delete `sdkconfig` to fix a Kconfig error — fix the
  value in place. `make menuconfig` backs it up first.

## Wi-Fi will not connect

- SSID empty → Wi-Fi is intentionally not started.
- Check SSID/password in `menuconfig`; after first boot, NVS
  wins over `menuconfig` — erase flash and reflash to reseed
  (see [installation.md](installation.md)).
- Logs showing `init -> auth -> init` with disconnect
  `reason=202 (auth failed)` and sane credentials: check the
  AP/STA security profile first (the firmware uses a
  WPA3-capable profile; see `src/net/wifi_manager.c`).
- Reconnect uses 1 s base, doubling, 30 s cap — wait through
  several retries before concluding it is stuck.

## MikroTik connection fails

| Log / symptom | Likely cause |
|---|---|
| `API connection rejected by TLS policy ... no fallback` | Port is not 8728/8729, or 8729 without a CA, or an insecure/plaintext setting without its build-time gate. Fix the setting; do not expect a fallback. |
| Connect succeeds, then stream ends repeatedly | Router, firewall, or certificate problem; the task reconnects with 1 s base, 10 s cap. |
| Login fails | Wrong host/username/password, or the dedicated user lacks the `api` policy. |
| No live data, dashboard waits | Host empty (mock mode), Wi-Fi down, or `REQUIRE_MIKROTIK_BEFORE_DASHBOARD` is on and no sample has arrived yet. |
| Certificate verification fails | Server cert SAN does not match the configured host, or the embedded CA does not match the CA that signed the server cert. Rebuild with the correct `certs/local_ca.pem` or `ROUTER_DASH_CA_PEM`. |

## Built without a CA

If you flashed without `certs/local_ca.pem` (or
`ROUTER_DASH_CA_PEM`), the firmware embeds an empty placeholder
and verified connections fail closed. Place the CA file and
rebuild + flash — no code change is needed.

## Build errors

- Run `./scripts/ci/install-idf.sh` and confirm the printed
  `IDF_*` paths, or pass explicit `IDF_ACTIVATE` / `IDF_PYTHON` /
  `IDF_PATH` to `make` (see [installation.md](installation.md)).
- `idf_component.yml` requires ESP-IDF `>=5.1`; the build scripts
  pin v6.1.1. `espressif/esp_lcd_gc9a01` is pinned to `2.0.4`
  (`dependencies.lock` resolves 2.0.4).
- `make lint` needs a generated `sdkconfig.h`; the lint script
  reconfigures if it is missing.

## Still stuck?

Collect, with credentials redacted: the exact `make` target and
error output, the ESP-IDF version printed by your install, the
relevant `menuconfig` values (not passwords), and the serial
log lines around the failure. State clearly whether the failure
is in the simulator, the build, or on hardware.
