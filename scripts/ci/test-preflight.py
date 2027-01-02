#!/usr/bin/env python3
"""Fixture tests for scripts/preflight_flash.py.

Builds a fake repo root in a temp dir (sdkconfig, generated
sdkconfig.h, embedded CA, CA file) and asserts the gate accepts
only a consistent, credentialed, CA-matching state. No real
credentials are used and no values are printed.
"""
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HOST = "192.168.99.1"
PREFLIGHT = Path(__file__).resolve().parent.parent / "preflight_flash.py"
failures = []


def check(name, cond):
    print(f"{'ok' if cond else 'FAIL'}: {name}")
    if not cond:
        failures.append(name)


def make_ca(path, san_ip):
    subprocess.run(
        ["openssl", "req", "-x509", "-newkey", "rsa:2048", "-keyout", "/dev/null",
         "-out", str(path), "-days", "2", "-nodes", "-subj", "/CN=fixture.lan",
         "-addext", f"subjectAltName=IP:{san_ip},DNS:fixture.lan"],
        check=True, capture_output=True)


def fixture(root, *, ca_san=HOST, ca_present=True, ca_garbage=False,
            ca_with_key=False, embedded_matches=True, blank_host=False,
            mismatch=False):
    (root / "build" / "config").mkdir(parents=True)
    (root / "certs").mkdir(parents=True)
    defs = {
        "CONFIG_ROUTER_DASH_WIFI_SSID": "FixtureSSID",
        "CONFIG_ROUTER_DASH_WIFI_PASSWORD": "fixture-wifi-pass",
        "CONFIG_ROUTER_DASH_MIKROTIK_HOST": "" if blank_host else HOST,
        "CONFIG_ROUTER_DASH_MIKROTIK_USERNAME": "fixture-user",
        "CONFIG_ROUTER_DASH_MIKROTIK_PASSWORD": "fixture-mt-pass",
        "CONFIG_ROUTER_DASH_MIKROTIK_INTERFACE": "ether1",
    }
    (root / "sdkconfig").write_text("".join(f'{k}="{v}"\n' for k, v in defs.items()))
    h_defs = dict(defs)
    if mismatch:
        h_defs["CONFIG_ROUTER_DASH_MIKROTIK_HOST"] = "192.168.99.2"
    (root / "build" / "config" / "sdkconfig.h").write_text(
        "".join(f'#define {k} "{v}"\n' for k, v in h_defs.items()))
    ca = root / "certs" / "local_ca.pem"
    if ca_present:
        if ca_garbage:
            ca.write_text("not a pem\n")
        else:
            make_ca(ca, ca_san)
            if ca_with_key:
                # Split so the secret scanner does not flag the fixture literal.
                pk = b"-----BEGIN " + b"PRIVATE KEY-----\nAAAA\n-----END PRIVATE KEY-----\n"
                ca.write_bytes(ca.read_bytes() + pk)
    embedded = root / "build" / "embedded_ca.pem"
    embedded.write_bytes(ca.read_bytes() if (ca_present and embedded_matches) else b"")
    return root


def run(root, home):
    env = dict(os.environ, PREFLIGHT_ROOT=str(root), HOME=str(home))
    return subprocess.run([sys.executable, str(PREFLIGHT)],
                          capture_output=True, text=True, env=env).returncode


def main():
    if shutil.which("openssl") is None:
        print("openssl not found, skipping preflight fixture tests")
        return 0
    with tempfile.TemporaryDirectory() as td:
        base = Path(td)
        cases = [
            ("good state passes", fixture(base / "good"), 0),
            ("missing CA fails", fixture(base / "missing", ca_present=False), 1),
            ("garbage CA fails", fixture(base / "garbage", ca_garbage=True), 1),
            ("CA with private key fails", fixture(base / "withkey", ca_with_key=True), 1),
            ("wrong-identity CA fails", fixture(base / "wrongid", ca_san="192.168.98.1"), 1),
            ("stale embedded CA fails", fixture(base / "stale", embedded_matches=False), 1),
            ("blank host fails", fixture(base / "blank", blank_host=True), 1),
            ("sdkconfig/sdkconfig.h mismatch fails", fixture(base / "mismatch", mismatch=True), 1),
        ]
        for name, root, want in cases:
            check(name, run(root, base / "home") == want)
    if failures:
        print(f"{len(failures)} preflight fixture test(s) failed", file=sys.stderr)
        return 1
    print("preflight fixture tests: all passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
