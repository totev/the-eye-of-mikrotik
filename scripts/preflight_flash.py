#!/usr/bin/env python3
"""Preflight gate for `make flash` (local hardware only, not `make build`).

Catches the two ways a flash silently went bad once before:
  1. sdkconfig / generated sdkconfig.h carrying blank credentials after
     `idf.py reconfigure` reset default-marked values.
  2. No local CA, so the build embedded an empty placeholder and the
     device fail-closed on TLS before ever connecting.

Never prints credential values. Exits non-zero without flashing.
"""
import hashlib
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(os.environ.get("PREFLIGHT_ROOT", Path(__file__).resolve().parent.parent))
REQUIRED_NONEMPTY = [
    "CONFIG_ROUTER_DASH_WIFI_SSID",
    "CONFIG_ROUTER_DASH_MIKROTIK_HOST",
    "CONFIG_ROUTER_DASH_MIKROTIK_USERNAME",
    "CONFIG_ROUTER_DASH_MIKROTIK_INTERFACE",
]
# MikroTik password must be set. Wi-Fi password may be empty (open network).
REQUIRED_PASSWORD = "CONFIG_ROUTER_DASH_MIKROTIK_PASSWORD"


def fail(msg):
    print(f"preflight: FAIL: {msg}", file=sys.stderr)
    sys.exit(1)


def parse_sdkconfig(path):
    vals = {}
    for line in Path(path).read_text(errors="replace").splitlines():
        m = re.match(r'^([A-Z0-9_]+)="([^"]*)"', line)
        if m:
            vals[m.group(1)] = m.group(2)
    return vals


def parse_sdkconfig_h(path):
    vals = {}
    for line in Path(path).read_text(errors="replace").splitlines():
        m = re.match(r'^#define\s+([A-Z0-9_]+)\s+"([^"]*)"', line)
        if m:
            vals[m.group(1)] = m.group(2)
    return vals


def check_values(vals, where):
    for key in REQUIRED_NONEMPTY + [REQUIRED_PASSWORD]:
        if not vals.get(key):
            fail(f"{where}: {key} is empty")


def ca_sans(ca_path):
    out = subprocess.run(
        ["openssl", "x509", "-noout", "-ext", "subjectAltName", "-in", str(ca_path)],
        capture_output=True, text=True,
    )
    if out.returncode != 0:
        fail(f"cannot parse CA with openssl: {ca_path}")
    ips = set(re.findall(r"IP Address:([0-9a-fA-F.:]+)", out.stdout))
    dns = set(re.findall(r"DNS:([^\s,]+)", out.stdout))
    return ips, dns


def main():
    sdkconfig = ROOT / "sdkconfig"
    generated = ROOT / "build" / "config" / "sdkconfig.h"
    embedded = ROOT / "build" / "embedded_ca.pem"
    for p in (sdkconfig, generated, embedded):
        if not p.is_file():
            fail(f"missing {p.relative_to(ROOT)} — run `make build` first")

    src_vals = parse_sdkconfig(sdkconfig)
    gen_vals = parse_sdkconfig_h(generated)
    check_values(src_vals, "sdkconfig")
    check_values(gen_vals, "build/config/sdkconfig.h")
    for key in REQUIRED_NONEMPTY + [REQUIRED_PASSWORD]:
        if src_vals.get(key) != gen_vals.get(key):
            fail(f"{key} differs between sdkconfig and generated sdkconfig.h")

    ca_env = os.environ.get("ROUTER_DASH_CA_PEM")
    ca_path = Path(ca_env).expanduser() if ca_env else ROOT / "certs" / "local_ca.pem"
    if not ca_path.is_file():
        fail(f"CA not found: {ca_path} (build would embed an empty placeholder)")
    data = ca_path.read_bytes()
    if not data.strip():
        fail(f"CA is empty: {ca_path}")
    if b"-----BEGIN CERTIFICATE-----" not in data:
        fail(f"CA contains no certificate: {ca_path}")
    if b"PRIVATE KEY" in data:
        fail(f"CA contains a private key: {ca_path} (certificate-only PEM required)")
    if hashlib.sha256(data).hexdigest() != hashlib.sha256(embedded.read_bytes()).hexdigest():
        fail("embedded CA in build/ does not match the CA file — rebuild before flashing")
    ips, dns = ca_sans(ca_path)
    host = src_vals["CONFIG_ROUTER_DASH_MIKROTIK_HOST"]
    if re.fullmatch(r"[0-9.]+", host):
        if host not in ips:
            fail("CA SAN has no IP Address entry for the configured MikroTik host")
    elif host not in dns:
        fail("CA SAN has no DNS entry for the configured MikroTik host")

    # Keep a verified copy outside the checkout, mode 0600, atomically.
    dest = Path.home() / ".cache" / "the-eye-of-mikrotik" / "sdkconfig.last-good"
    dest.parent.mkdir(parents=True, exist_ok=True)
    tmp = dest.with_suffix(".tmp")
    shutil.copyfile(sdkconfig, tmp)
    os.chmod(tmp, 0o600)
    os.replace(tmp, dest)

    print("preflight: OK (credentials present, CA matches configured host, embedded CA current)")


if __name__ == "__main__":
    main()
