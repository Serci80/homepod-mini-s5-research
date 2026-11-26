#!/usr/bin/env python3
"""Discover installroot XPC schema; stage arm64 binary on device temp; reversible."""
from __future__ import annotations

import argparse
import asyncio
import json
import uuid
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.core_device.app_service import AppServiceService
from pymobiledevice3.remote.core_device.file_service import Domain, FileServiceService
from pymobiledevice3.tunneld.api import get_tunneld_devices

TUNNEL = ("127.0.0.1", 49151)
UDID_PREFIX = "00008006"
PROBE_BIN = Path(__file__).resolve().parent / "artifacts/LUNAExecProbe.app/LUNAExecProbe"


async def main_async(staged_name: str) -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if getattr(r, "udid", "").startswith(UDID_PREFIX)), None)
    if not rsd:
        return {"error": "no_rsd"}
    report = {"utc": datetime.now(timezone.utc).isoformat(), "attempts": []}
    payload = PROBE_BIN.read_bytes() if PROBE_BIN.is_file() else b"\xcf\xfa\xed\xfe" + b"\x00" * 32
    device_rel = staged_name
    async with FileServiceService(rsd, Domain.TEMPORARY) as fs:
        await fs.set_file_contents(device_rel, payload)
        device_path = await fs.get_real_path(device_rel)

    variants = (
        {
            "rootPoint": {"_0": {"relative": "/"}},
            "pathOnRemoteDevice": {"_0": {"relative": device_path}},
        },
        {
            "rootPoint": {"relative": "/"},
            "pathOnRemoteDevice": {"relative": device_path},
        },
        {
            "rootPoint": {"relative": "/"},
            "pathOnRemoteDevice": {"relative": device_rel},
        },
        {
            "rootPoint": {"relative": "developer"},
            "pathOnRemoteDevice": {"relative": device_path},
            "bundleIdentifier": "com.luna.research.s5exec",
        },
        {
            "rootPoint": {"relative": "/private/var/tmp/com.apple.CoreDevice"},
            "pathOnRemoteDevice": {"relative": device_rel},
            "bundleIdentifier": "com.luna.research.s5exec",
        },
    )
    try:
        async with AppServiceService(rsd) as appsvc:
            for i, args in enumerate(variants):
                row = {"i": i, "args_keys": list(args), "device_path": device_path}
                try:
                    row["response"] = await appsvc.invoke(
                        "com.apple.coredevice.feature.installroot", args
                    )
                    row["ok"] = True
                except Exception as e:
                    row["ok"] = False
                    row["error"] = f"{type(e).__name__}: {e}"[:800]
                report["attempts"].append(row)
            # list installed apps with internal
            try:
                apps = await appsvc.list_apps(include_internal_apps=True, include_hidden_apps=True)
                luna = [a for a in apps if "luna" in str(a).lower()]
                report["luna_apps"] = luna[:5]
                report["app_count"] = len(apps)
                xctestish = [
                    a
                    for a in apps
                    if "xctest" in str(a).lower() or "webdriver" in str(a).lower()
                ]
                report["xctest_candidates"] = xctestish[:15]
            except Exception as e:
                report["list_apps_error"] = f"{type(e).__name__}: {e}"
    finally:
        await rsd.close()
    report["own_code_executed"] = "NEIN"
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--name", default=f"luna_root_{uuid.uuid4().hex[:8]}")
    args = ap.parse_args()
    report = asyncio.run(main_async(args.name))
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps({"wrote": str(args.out), "any_ok": any(a.get("ok") for a in report.get("attempts", []))}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())