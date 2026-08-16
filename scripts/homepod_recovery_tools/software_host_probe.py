#!/usr/bin/env python3
"""software_host_probe.py — Soft-only Host↔HomePod inventory (BootedOS).

Read-mostly probe: USB PID, lockdown keys, domains, AFC root, mounter status,
MRE dylib presence. Optional --try-automount attempts DeveloperDiskImage mount.

Usage:
  source tools/env_mobile.sh
  python3 tools/software_host_probe.py
  python3 tools/software_host_probe.py --try-automount
"""
from __future__ import annotations

import argparse
import asyncio
import json
import os
import re
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
UDID_DEFAULT = "<REDACTED_DEVICE_ID>"
MRE_PATH = "/Library/Apple/usr/appleinternal/lib/libMobileRestoreInternalExtensions.dylib"

PID_MAP = {
    0x12B0: "BootedOS",
    0x1281: "Recovery",
    0x12AC: "RestoreOS",
    0x1227: "SecureROM_DFU",
}


def usb_apple() -> list[dict]:
    out = subprocess.check_output(["ioreg", "-p", "IOUSB", "-l", "-w0"], text=True, errors="replace")
    devices = []
    for b in re.split(r"\+-o\s+", out):
        mvid = re.search(r'"idVendor"\s*=\s*(\d+)', b)
        if not mvid or int(mvid.group(1)) != 0x05AC:
            continue
        mpid = re.search(r'"idProduct"\s*=\s*(\d+)', b)
        if not mpid:
            continue
        pid = int(mpid.group(1))
        mprod = re.search(r'"USB Product Name"\s*=\s*"([^"]*)"', b)
        devices.append(
            {
                "idProduct": f"0x{pid:04X}",
                "idProduct_dec": pid,
                "mapped": PID_MAP.get(pid, "OTHER"),
                "product": mprod.group(1) if mprod else None,
            }
        )
    return devices


def mre_present() -> bool:
    return Path(MRE_PATH).is_file()


async def probe_lockdown(udid: str) -> dict:
    from pymobiledevice3.lockdown import create_using_usbmux

    ld = await create_using_usbmux(serial=udid)
    result: dict = {
        "paired": getattr(ld, "paired", None),
        "product_type": getattr(ld, "product_type", None),
        "product_version": getattr(ld, "product_version", None),
    }
    keys = [
        "ActivationState",
        "BrickState",
        "DeviceName",
        "ProductType",
        "ProductVersion",
        "BuildVersion",
        "HardwareModel",
        "HostAttached",
        "TrustedHostAttached",
        "UniqueDeviceID",
        "SerialNumber",
        "ProductionSOC",
    ]
    vals = {}
    for k in keys:
        try:
            vals[k] = await ld.get_value(key=k)
        except Exception as e:
            vals[k] = f"ERR:{type(e).__name__}:{e}"
    result["values"] = vals

    domains = {}
    for dom in (
        "com.apple.mobile.battery",
        "com.apple.mobile.software_behavior",
        "com.apple.mobile.software_update",
        "com.apple.disk_usage",
        "com.apple.mobile.iTunes",
        "com.apple.mobile.internal",
    ):
        try:
            v = await ld.get_value(domain=dom)
            if isinstance(v, dict):
                domains[dom] = {"keys": list(v.keys())[:40], "n": len(v)}
            else:
                domains[dom] = {"value": str(v)[:200]}
        except Exception as e:
            domains[dom] = {"err": f"{type(e).__name__}:{e}"}
    result["domains"] = domains
    return result


async def probe_afc(udid: str) -> dict:
    from pymobiledevice3.lockdown import create_using_usbmux
    from pymobiledevice3.services.afc import AfcService

    ld = await create_using_usbmux(serial=udid)
    async with AfcService(lockdown=ld) as afc:
        entries = await afc.listdir("/")
        return {"root": list(entries)[:50]}


def run_cli(args: list[str]) -> dict:
    try:
        p = subprocess.run(args, capture_output=True, text=True, timeout=120)
        return {"rc": p.returncode, "stdout": p.stdout[-4000:], "stderr": p.stderr[-2000:]}
    except Exception as e:
        return {"rc": -1, "err": f"{type(e).__name__}:{e}"}


async def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--udid", default=os.environ.get("UDID", UDID_DEFAULT))
    ap.add_argument("--try-automount", action="store_true", help="Attempt mounter auto-mount (may change device)")
    ap.add_argument("--out", default="", help="Write JSON report path")
    args = ap.parse_args()

    report = {
        "utc": datetime.now(timezone.utc).isoformat(),
        "udid": args.udid,
        "usb": usb_apple(),
        "mre_dylib_present": mre_present(),
        "mre_path": MRE_PATH,
    }

    try:
        report["lockdown"] = await probe_lockdown(args.udid)
    except Exception as e:
        report["lockdown"] = {"err": f"{type(e).__name__}:{e}"}

    try:
        report["afc"] = await probe_afc(args.udid)
    except Exception as e:
        report["afc"] = {"err": f"{type(e).__name__}:{e}"}

    report["mounter_list"] = run_cli(["pymobiledevice3", "mounter", "list"])
    report["developer_mode_status"] = run_cli(
        ["pymobiledevice3", "mounter", "query-developer-mode-status"]
    )
    report["personalization_identifiers"] = run_cli(
        ["pymobiledevice3", "mounter", "query-personalization-identifiers"]
    )

    if args.try_automount:
        report["auto_mount"] = run_cli(["pymobiledevice3", "mounter", "auto-mount"])

    # verdict
    usb = report["usb"]
    mapped = usb[0]["mapped"] if usb else "none"
    brick = None
    act = None
    if isinstance(report.get("lockdown"), dict):
        vals = report["lockdown"].get("values") or {}
        brick = vals.get("BrickState")
        act = vals.get("ActivationState")

    report["verdict"] = {
        "usb_state": mapped,
        "activation": act,
        "brick_state": brick,
        "ddi_mountable_hint": "CoreDevice showed connected (no DDI); auto-mount needs matching personalized image",
        "putintodfu_soft": "blocked — MRE dylib absent" if not report["mre_dylib_present"] else "MRE present — review before use",
        "software_only_pid_changes": True,
    }

    text = json.dumps(report, indent=2, default=str)
    print(text)

    out = Path(args.out) if args.out else ROOT / "evidence" / "runs" / f"{datetime.now().strftime('%Y%m%d_%H%M%S')}_software_host_probe" / "report.json"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(text)
    print(f"\nWROTE {out}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    raise SystemExit(asyncio.run(main()))
