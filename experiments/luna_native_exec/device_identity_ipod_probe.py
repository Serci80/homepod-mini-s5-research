#!/usr/bin/env python3
"""Collect device identity across usb/lockdown/devicectl/CoreDevice; hunt iPod mislabels."""
from __future__ import annotations

import argparse
import asyncio
import json
import re
import subprocess
from datetime import datetime, timezone
from pathlib import Path

UDID = "00008006-001C83020C03402E"
TUNNEL = ("127.0.0.1", 49151)

LOCKDOWN_KEYS = [
    "DeviceClass",
    "ProductType",
    "ProductName",
    "ProductVersion",
    "BuildVersion",
    "HardwareModel",
    "BoardId",
    "ChipID",
    "DeviceName",
    "ActivationState",
    "BrickState",
    "UniqueChipID",
    "SerialNumber",
    "MLBSerialNumber",
]


def ideviceinfo(udid: str) -> dict:
    out: dict = {}
    for k in LOCKDOWN_KEYS:
        p = subprocess.run(["ideviceinfo", "-u", udid, "-k", k], capture_output=True, text=True, timeout=12)
        out[k] = p.stdout.strip() if p.returncode == 0 else f"err:{(p.stderr or '')[:60]}"
    full = subprocess.run(["ideviceinfo", "-u", udid], capture_output=True, text=True, timeout=15)
    blob = (full.stdout or "") + (full.stderr or "")
    out["_ipod_string_hits"] = sorted(set(re.findall(r"(?i).{0,40}ipod.{0,40}", blob)))[:20]
    return out


def usbmux_list() -> list[dict]:
    p = subprocess.run(["python3", "-m", "pymobiledevice3", "usbmux", "list"], capture_output=True, text=True, timeout=20)
    try:
        return json.loads(p.stdout)
    except Exception:
        return [{"raw": p.stdout[:500], "stderr": p.stderr[:200]}]


def devicectl_list() -> dict:
    p = subprocess.run(["xcrun", "devicectl", "list", "devices"], capture_output=True, text=True, timeout=25)
    lines = p.stdout.splitlines()
    hits = [ln for ln in lines if re.search(r"ipod|homepod|audio|001[cC]8302", ln, re.I)]
    return {"exit": p.returncode, "ipod_or_bench_hits": hits, "stderr_tail": (p.stderr or "")[-300:]}


def ioreg_snippet() -> list[str]:
    p = subprocess.run(["ioreg", "-p", "IOUSB", "-w0", "-l"], capture_output=True, text=True, timeout=20)
    hits = []
    for line in p.stdout.splitlines():
        if re.search(r"HomePod|iPod|AudioAccessory|Product", line, re.I):
            hits.append(line.strip()[:200])
    return hits[:40]


async def coredevice_info(udid: str) -> dict:
    from pymobiledevice3.remote.core_device.app_service import AppServiceService
    from pymobiledevice3.tunneld.api import get_tunneld_devices

    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid == udid or r.udid.startswith("00008006")), None)
    if not rsd:
        return {"error": "no rsd"}
    row = {"udid": rsd.udid, "product_type": getattr(rsd, "product_type", None), "product_version": getattr(rsd, "product_version", None)}
    try:
        from pymobiledevice3.remote.core_device.core_device_service import CoreDeviceService

        class DevInfo(CoreDeviceService):
            SERVICE_NAME = "com.apple.coredevice.deviceinfo"

        async with DevInfo(rsd, DevInfo.SERVICE_NAME) as di:
            info = await di.invoke("com.apple.coredevice.feature.getdeviceinfo")
        row["get_device_info"] = info
        text = json.dumps(info, default=str)
        row["ipod_hits_in_json"] = "ipod" in text.lower()
    except Exception as e:
        row["get_device_info_error"] = f"{type(e).__name__}: {e}"
    try:
        async with AppServiceService(rsd) as appsvc:
            features = rsd.get_service_features(appsvc.service_name)
        row["appservice_features"] = sorted(features) if features else []
    except Exception as e:
        row["appservice_features_error"] = str(e)
    await rsd.close()
    return row


async def main_async(udid: str) -> dict:
    return {
        "schema": "luna.device_identity_ipod.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "udid": udid,
        "usbmux": usbmux_list(),
        "lockdown": ideviceinfo(udid),
        "devicectl": devicectl_list(),
        "ioreg_usb_hits": ioreg_snippet(),
        "coredevice": await coredevice_info(udid),
        "interpretation_notes": [
            "iPod label in AMP/Finder strings is often legacy UI; check if any API field actually returns iPod.",
            "Lockdown ProductName on bench often reads Apple TVOS for AudioAccessory5,1.",
        ],
    }


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--udid", default=UDID)
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    report = asyncio.run(main_async(args.udid))
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    ipod = report["lockdown"].get("_ipod_string_hits", [])
    print(json.dumps({
        "wrote": str(args.out),
        "ProductType": report["lockdown"].get("ProductType"),
        "ProductName": report["lockdown"].get("ProductName"),
        "DeviceClass": report["lockdown"].get("DeviceClass"),
        "ipod_in_lockdown": bool(ipod),
        "coredevice_ipod": report["coredevice"].get("ipod_hits_in_json"),
    }, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())