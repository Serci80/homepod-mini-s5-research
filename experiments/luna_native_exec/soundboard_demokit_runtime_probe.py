#!/usr/bin/env python3
"""After SoundBoard CoreDevice launch: does HomePodCannedDemo appear in proclist?"""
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
WATCH = (
    "SoundBoard",
    "HomePodCannedDemo",
    "HomePodChannelDemoKit",
    "backboardd",
    "dtappserviced",
    "frontboard",
)


async def proclist_names(rsd) -> list[dict]:
    async with DvtProvider(rsd) as dvt, DeviceInfo(dvt) as di:
        procs = await di.proclist()
    return [
        {k: p.get(k) for k in ("pid", "name", "realAppName", "isApplication", "startDate")}
        for p in procs
        if any(w.lower() in (p.get("name") or "").lower() or w.lower() in (p.get("realAppName") or "").lower() for w in WATCH)
    ]


async def main_async(args: argparse.Namespace) -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith(args.udid_prefix)), None)
    if not rsd:
        return {"error": "no_rsd"}
    report = {
        "schema": "luna.soundboard_demokit_runtime.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "udid": rsd.udid,
        "before": await proclist_names(rsd),
        "launch": None,
        "after": None,
        "canned_demo_spawned": None,
        "own_code_executed": "NEIN",
    }
    try:
        async with AppServiceService(rsd) as appsvc:
            report["launch"] = await appsvc.launch_application(
                "com.apple.SoundBoard",
                kill_existing=args.kill_existing,
                environment={"LUNA_RUNTIME_PROBE": datetime.now(timezone.utc).isoformat()},
                arguments=[],
            )
        await asyncio.sleep(args.wait_s)
        report["after"] = await proclist_names(rsd)
        before_names = {p.get("name") for p in report["before"]}
        after_names = {p.get("name") for p in report["after"]}
        report["canned_demo_spawned"] = "HomePodCannedDemo" in after_names and "HomePodCannedDemo" not in before_names
        report["new_process_names"] = sorted(after_names - before_names)
    except Exception as e:
        report["error"] = f"{type(e).__name__}: {e}"
    finally:
        await rsd.close()
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--udid-prefix", default="00008006")
    ap.add_argument("--wait-s", type=float, default=5.0)
    ap.add_argument("--kill-existing", action="store_true", default=True)
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    report = asyncio.run(main_async(args))
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps({
        "wrote": str(args.out),
        "canned_demo_spawned": report.get("canned_demo_spawned"),
        "own_code_executed": report.get("own_code_executed"),
    }, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())