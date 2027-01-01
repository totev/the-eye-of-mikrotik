# MikroTik Setup

> **Independent project.** This page describes configuring a
> MikroTik router for an unofficial third-party display. It is not
> affiliated with, endorsed by, or supported by MikroTik.
>
> Scope: firmware behaviour and the RouterOS manual pages linked
> below. This page has not been tested against live RouterOS
> hardware; confirm each setting on the router before flashing.

Synthetic examples only: host `192.0.2.10` (TEST-NET-1),
interface `ether1`, username `example-eye-user`.

Authoritative RouterOS documentation (manual.mikrotik.com):

- [API overview](https://manual.mikrotik.com/docs/developer-guides/api/) — API ports 8728/8729, API-SSL certificate requirement
- [`/ip/service` CLI reference](https://manual.mikrotik.com/docs/cli-reference/ip/service/) — `api` / `api-ssl` listeners, port, addresses, certificate
- [User](https://manual.mikrotik.com/docs/authentication-authorization-accounting/user/) — users and groups (`/user/group`) and policies
- [Certificates](https://manual.mikrotik.com/docs/authentication-authorization-accounting/certificates/) and [`/certificate` CLI reference](https://manual.mikrotik.com/docs/cli-reference/certificate/) — import, sign, and assign certificates

## How the device connects

- RouterOS **binary API-SSL**, default port **8729**
  (`CONFIG_ROUTER_DASH_MIKROTIK_API_PORT`). The manual states
  the API uses TCP ports 8728 and 8729 (secure).
- One login, then a persistent `/interface/monitor-traffic`
  stream for the configured interface. No REST polling and no
  per-sample TLS handshakes.
- The firmware accepts only port 8729 (verified TLS) or port
  8728 (plaintext, only with explicit build-time opt-in). Any
  other port is rejected at runtime.
- Reconnect uses backoff: 1 s base, 10 s cap.

## Least-privilege user

Create a dedicated user in a restricted group. The device only
logs in and reads traffic for one interface; it does not need
write, SSH, Winbox, or other service access.

1. Create a user group with the minimum policy needed for API
   access and read access only. Check the policy names for your
   RouterOS version in the
   [User](https://manual.mikrotik.com/docs/authentication-authorization-accounting/user/)
   documentation before saving.
2. Create a user in that group with a strong, unique password.
   Use this name as the device username (below).

Do not reuse the `admin` account. The default username is empty;
set it to the dedicated user.

## Enable api-ssl

Enable the API service in RouterOS. The manual states the API
service must be enabled before a connection, with
`/ip/service set api disabled=no`, and that API-SSL with no
certificate configured offers only anonymous Diffie-Hellman
ciphers that current TLS clients reject. Assign a certificate
to `api-ssl` (see Trusted CA below) and confirm it listens on
port 8729 before flashing. See the
[`/ip/service` reference](https://manual.mikrotik.com/docs/cli-reference/ip/service/)
for port, address, and certificate settings.

## Firewall

Do not expose port 8729 to untrusted networks. Restrict the
source addresses accepted for `api-ssl` to the display, and
check the filter rules for your RouterOS version in the manual.

## Trusted CA

The device verifies the router's `api-ssl` certificate against a
local CA PEM embedded at build time. **No router certificate is
bundled with the project.** If no CA file is found, an empty
placeholder is embedded and verified connections fail closed —
there is no automatic fallback.

Build-time CA selection (see [installation.md](installation.md)):

- Default: `certs/local_ca.pem`
- Override: `ROUTER_DASH_CA_PEM=/path/to/your-ca.pem make build`

### Create a local CA and server certificate

Generate a private CA and a server certificate whose identity
matches the address the device uses (IP and/or DNS name). The
firmware sets the configured host as the expected common name,
so the certificate must carry that host or verification fails.

Then, in RouterOS, import the server private key and
certificate and assign the imported certificate to the
`api-ssl` service. Follow the
[Certificates](https://manual.mikrotik.com/docs/authentication-authorization-accounting/certificates/)
and
[`/certificate` import reference](https://manual.mikrotik.com/docs/cli-reference/certificate/import/)
for your RouterOS version.

Notes:

- `certs/local_ca.pem` is gitignored. Keep `*.key` files on your
  workstation only — never commit them.
- Live CA validation against a router has not been tested yet.

## Device configuration

`menuconfig` → Router Dash → MikroTik:

| Setting | Example |
|---|---|
| Host | `192.0.2.10` (no scheme) |
| Username | `example-eye-user` |
| Password | the dedicated user's password |
| Interface | `ether1` — exactly as named in the RouterOS interface list |
| API port | `8729` |
| TLS insecure | off (default) |

Leave the host empty to run without live data. On first boot
these values seed NVS; afterwards NVS wins (see
[installation.md](installation.md)).

## Insecure / plaintext modes — not recommended

Both require **two** explicit opt-ins and are disabled by default:

| Mode | Runtime flag | Build-time gate |
|---|---|---|
| Skip certificate verification (8729) | `CONFIG_ROUTER_DASH_MIKROTIK_TLS_INSECURE` | `CONFIG_ROUTER_DASH_MIKROTIK_ALLOW_INSECURE_TLS` |
| Plaintext API (8728) | API port `8728` | `CONFIG_ROUTER_DASH_MIKROTIK_ALLOW_PLAINTEXT` |

Without the gate, the runtime TLS policy rejects the connection
with no fallback. Plaintext sends credentials in clear text.
Treat these as temporary diagnostics only, never as a deployment
default.

## Safety

- Personal builds, logs, and `sdkconfig` may contain credentials.
  Do not publish them. Use synthetic examples in any shared
  documentation or bug report.
- Rotate the dedicated user's password if it is ever shared or
  leaked; re-importing a CA does not change the API password.
