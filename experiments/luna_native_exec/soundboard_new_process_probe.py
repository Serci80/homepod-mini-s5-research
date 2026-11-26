#!/usr/bin/env python3
"""Measure whether CoreDevice launch creates a NEW SoundBoard process or reuses a running PID."""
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
BUNDLE = "com.apple.SoundBoard"
SIGKILL = 9


async def soundboard_pids(rsd) -> list[dict]:
    short = "SoundBoard"
    async with DvtProvider(rsd) as dvt, DeviceInfo(dvt) as di:
        procs = await di.proclist()
    return [
        {k: p.get(k) for k in ("pid", "name", "realAppName", "startDate")}
        for p in procs
        if short in (p.get("name") or "") or "SoundBoard.app" in (p.get("realAppName") or "")
    ]


async def coredevice_launch(rsd, kill_existing: bool) -> dict:
    async with AppServiceService(rsd) as appsvc:
        resp = await appsvc.launch_application(BUNDLE, kill_existing=kill_existing, start_suspended=False)
    tok = resp.get("processToken") or {}
    return {
        "kill_existing": kill_existing,
        "processIdentifier": tok.get("processIdentifier"),
        "processIdentifierVersion": tok.get("processIdentifierVersion"),
        "executableURL": tok.get("executableURL"),
    }


async def send_signal(rsd, pid: int) -> dict:
    """Use CoreDevice terminate API via pyd CLI pattern — invoke feature if available."""
    try:
        from pymobiledevice3.remote.core_device.core_device_service import CoreDeviceService

        class ProcCtl(CoreDeviceService):
            SERVICE_NAME = "com.apple.coredevice.processcontrolservice"

        async with ProcCtl(rsd, ProcCtl.SERVICE_NAME) as svc:
            await svc.invoke(
                "com.apple.coredevice.feature.sendSignaltoprocess",
                {"processIdentifier": pid, "signal": SIGKILL},
            )
        return {"ok": True, "pid": pid, "signal": SIGKILL}
    except Exception as e:
        return {"ok": False, "error": f"{type(e).__name__}: {e}"}


async def main_async(args: argparse.Namespace) -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith("00008006")), rsds[0])
    report = {
        "schema": "luna.soundboard_new_process.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "bundle": BUNDLE,
    }
    try:
        report["t0_proclist"] = await soundboard_pids(rsd)
        t0_pids = {p["pid"] for p in report["t0_proclist"]}
        if args.kill_running and t0_pids:
            for pid in sorted(t0_pids):
                report.setdefault("signals", []).append(await send_signal(rsd, pid))
            await asyncio.sleep(1.5)
            report["after_kill_proclist"] = await soundboard_pids(rsd)
        else:
            report["after_kill_proclist"] = report["t0_proclist"]

        before = {p["pid"] for p in report["after_kill_proclist"]}
        launch_a = await coredevice_launch(rsd, kill_existing=False)
        await asyncio.sleep(0.5)
        mid = await soundboard_pids(rsd)
        launch_b = await coredevice_launch(rsd, kill_existing=True)
        await asyncio.sleep(0.5)
        after = await soundboard_pids(rsd)

        report["launch_kill_existing_false"] = launch_a
        report["proclist_after_false"] = mid
        report["launch_kill_existing_true"] = launch_b
        report["proclist_after_true"] = after

        mid_pids = {p["pid"] for p in mid}
        after_pids = {p["pid"] for p in after}
        report["analysis"] = {
            "had_running_before": bool(before),
            "pid_reused_kill_false": launch_a["processIdentifier"] in before if launch_a.get("processIdentifier") else None,
            "pid_changed_after_kill_true": launch_b.get("processIdentifier") not in before if before else True,
            "version_false": launch_a.get("processIdentifierVersion"),
            "version_true": launch_b.get("processIdentifierVersion"),
            "new_pid_after_kill_launch": sorted(after_pids - before) if before else list(after_pids),
            "verdict_new_process_possible": bool(
                (not before and launch_a.get("processIdentifier"))
                or launch_b.get("processIdentifier") not in before
                or launch_a.get("processIdentifierVersion") != launch_b.get("processIdentifierVersion")
            ),
        }
    finally:
        await rsd.close()
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--kill-running", action="store_true", help="SIGKILL existing SoundBoard before tests")
    args = ap.parse_args()
    report = asyncio.run(main_async(args))
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps(report.get("analysis"), indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())