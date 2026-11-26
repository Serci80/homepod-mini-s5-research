#!/usr/bin/env python3
"""Try CoreDevice AppService launch on Apple reference bundles (measurable success/fail)."""
from __future__ import annotations

import argparse
import asyncio
import json
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.core_device.app_service import AppServiceService
from pymobiledevice3.services.dvt.instruments.device_info import DeviceInfo
from pymobiledevice3.services.dvt.instruments.dvt_provider import DvtProvider
from pymobiledevice3.tunneld.api import get_tunneld_devices

TUNNEL = ("127.0.0.1", 49151)


async def try_launch(bundle: str) -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith("00008006")), rsds[0])
    row = {"bundle": bundle}
    try:
        async with AppServiceService(rsd) as appsvc:
            row["appservice"] = await appsvc.launch_application(bundle, kill_existing=False, start_suspended=False)
        async with DvtProvider(rsd) as dvt, DeviceInfo(dvt) as di:
            pid = None
            for ent in await di.proclist():
                if ent.get("name") == bundle.split(".")[-1] or bundle in (ent.get("realAppName") or ""):
                    pid = ent.get("pid")
            row["pid_heuristic"] = pid
        tok = (row.get("appservice") or {}).get("processToken") or {}
        row["ok"] = bool(tok.get("processIdentifier"))
        if row["ok"]:
            row["launch_pid"] = tok.get("processIdentifier")
    except Exception as e:
        row["ok"] = False
        row["error"] = f"{type(e).__name__}: {e}"
    finally:
        await rsd.close()
    return row


async def main_async(bundles: list[str]) -> dict:
    return {
        "schema": "luna.apple_launch_matrix.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "attempts": [await try_launch(b) for b in bundles],
    }


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("bundles", nargs="*", default=[
        "com.apple.HomePodCannedDemo",
        "com.apple.SoundBoard",
        "com.apple.assistivetouchd",
        "com.apple.Music",
    ])
    args = ap.parse_args()
    report = asyncio.run(main_async(args.bundles))
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps(report, indent=2)[:8000])
    return 0


if __name__ == "__main__":
    raise SystemExit(main())