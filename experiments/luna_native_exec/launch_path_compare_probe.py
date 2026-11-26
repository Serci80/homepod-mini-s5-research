#!/usr/bin/env python3
"""Compare DVT ProcessControl launch vs CoreDevice AppService launch (SoundBoard lever)."""
from __future__ import annotations

import argparse
import asyncio
import json
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.core_device.app_service import AppServiceService
from pymobiledevice3.services.dvt.instruments.device_info import DeviceInfo
from pymobiledevice3.services.dvt.instruments.dvt_provider import DvtProvider
from pymobiledevice3.services.dvt.instruments.process_control import ProcessControl
from pymobiledevice3.tunneld.api import get_tunneld_devices

TUNNEL = ("127.0.0.1", 49151)


async def dvt_launch(rsd, bundle: str) -> dict:
    row = {"path": "dvt_processcontrol"}
    try:
        async with DvtProvider(rsd) as dvt, ProcessControl(dvt) as pc:
            row["pid_before"] = await pc.process_identifier_for_bundle_identifier(bundle)
            pid = await pc.launch(bundle, kill_existing=False, start_suspended=False)
            row["launch_pid"] = pid
            row["ok"] = bool(pid)
    except Exception as e:
        row["ok"] = False
        row["error"] = f"{type(e).__name__}: {e}"
    return row


async def coredevice_launch(rsd, bundle: str) -> dict:
    row = {"path": "coredevice_appservice"}
    try:
        async with AppServiceService(rsd) as appsvc:
            resp = await appsvc.launch_application(bundle, kill_existing=False, start_suspended=False)
        tok = resp.get("processToken") or {}
        row["appservice"] = resp
        row["launch_pid"] = tok.get("processIdentifier")
        row["ok"] = bool(row["launch_pid"])
    except Exception as e:
        row["ok"] = False
        row["error"] = f"{type(e).__name__}: {e}"
    return row


async def pid_snapshot(rsd, bundle: str) -> dict:
    short = bundle.split(".")[-1]
    async with DvtProvider(rsd) as dvt, DeviceInfo(dvt) as di:
        procs = await di.proclist()
    hits = [
        {k: p.get(k) for k in ("pid", "name", "realAppName", "isApplication")}
        for p in procs
        if short in (p.get("name") or "") or bundle in (p.get("realAppName") or "")
    ]
    return {"proclist_hits": hits}


async def main_async(bundles: list[str]) -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith("00008006")), rsds[0])
    report = {
        "schema": "luna.launch_path_compare.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "hypothesis": "CoreDevice launchapplication bypasses DVT processcontrol policy for allowlisted bundles",
        "bundles": [],
    }
    try:
        async with AppServiceService(rsd) as appsvc:
            if not bundles:
                apps = await appsvc.list_apps(include_internal_apps=True, include_hidden_apps=True)
                bundles = sorted(a["bundleIdentifier"] for a in apps)
        for bundle in bundles:
            block = {
                "bundle": bundle,
                "dvt": await dvt_launch(rsd, bundle),
                "coredevice": await coredevice_launch(rsd, bundle),
                "after": await pid_snapshot(rsd, bundle),
            }
            block["divergence"] = block["dvt"]["ok"] != block["coredevice"]["ok"]
            report["bundles"].append(block)
    finally:
        await rsd.close()
    report["summary"] = {
        "coredevice_ok": [b["bundle"] for b in report["bundles"] if b["coredevice"].get("ok")],
        "dvt_ok": [b["bundle"] for b in report["bundles"] if b["dvt"].get("ok")],
        "divergent": [b["bundle"] for b in report["bundles"] if b.get("divergence")],
    }
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("bundles", nargs="*", help="Default: all installed apps")
    args = ap.parse_args()
    report = asyncio.run(main_async(args.bundles))
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps(report["summary"], indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())