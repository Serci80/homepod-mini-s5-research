#!/usr/bin/env python3
"""
Reversible experiment: stage marker in CoreDevice TEMPORARY, optionally correlate via
FileService monitor (iOS 27+) or oslog substring search after SoundBoard launch.
Does NOT claim code execution — hunts for consumers of staged files.
"""
from __future__ import annotations

import asyncio
import json
import subprocess
import uuid
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.core_device.app_service import AppServiceService
from pymobiledevice3.remote.core_device.file_service import Domain, FileServiceService
from pymobiledevice3.tunneld.api import get_tunneld_devices

TUNNEL = ("127.0.0.1", 49151)
UDID_PREFIX = "00008006"
MARK = f"LUNA_MARKER_{uuid.uuid4().hex[:12]}"


async def stage_marker(rsd) -> dict:
    name = f"{MARK}.txt"
    body = (MARK + "\n").encode()
    async with FileServiceService(rsd, Domain.TEMPORARY) as fs:
        await fs.set_file_contents(name, body)
        real = await fs.get_real_path(name)
        return {"name": name, "device_path": real, "marker": MARK}


async def try_monitor_reads(rsd, rel_name: str, seconds: float) -> dict:
    row = {"attempted": True, "events": []}
    try:
        async with FileServiceService(rsd, Domain.TEMPORARY) as fs:
            deadline = asyncio.get_event_loop().time() + seconds

            async def collect():
                async for ev in fs.monitor([rel_name]):
                    row["events"].append({
                        "type": ev.event_type,
                        "path": ev.relative_path,
                        "domain": str(ev.domain),
                    })
                    if asyncio.get_event_loop().time() > deadline:
                        break

            try:
                await asyncio.wait_for(collect(), timeout=seconds + 1)
            except asyncio.TimeoutError:
                pass
    except Exception as e:
        row["attempted"] = False
        row["error"] = f"{type(e).__name__}: {e}"
    return row


async def launch_soundboard_with_marker_env(rsd, device_path: str) -> dict:
    try:
        async with AppServiceService(rsd) as appsvc:
            resp = await appsvc.launch_application(
                "com.apple.SoundBoard",
                kill_existing=False,
                environment={"LUNA_MARKER_PATH": device_path, "LUNA_MARKER": MARK},
            )
        return {"ok": True, "resp_tail": str(resp)[:400]}
    except Exception as e:
        return {"ok": False, "error": f"{type(e).__name__}: {e}"}


def oslog_grep(marker: str, seconds: int = 6) -> dict:
    """Short oslog capture; filter for marker on host."""
    cmd = [
        "python3", "-m", "pymobiledevice3", "developer", "dvt", "oslog",
        "--tunnel", "00008006-001C83020C03402E", "--format", "json",
    ]
    try:
        proc = subprocess.run(cmd, capture_output=True, text=True, timeout=seconds + 4)
        hits = [ln for ln in (proc.stdout or "").splitlines() if marker in ln]
        return {"rc": proc.returncode, "marker_hits": len(hits), "samples": hits[:5]}
    except subprocess.TimeoutExpired:
        return {"timeout": True, "marker_hits": 0}
    except Exception as e:
        return {"error": str(e), "marker_hits": 0}


async def main_async(args) -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith(UDID_PREFIX)), None)
    if not rsd:
        return {"error": "no_rsd"}
    report = {
        "schema": "luna.first_execution_marker_probe.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "marker": MARK,
        "own_code_executed": "NEIN",
        "hypothesis": "Some daemon reads CoreDevice temp or reacts to LUNA_MARKER env",
    }
    try:
        staged = await stage_marker(rsd)
        report["staged"] = staged
        rel = staged["name"]
        report["monitor"] = await try_monitor_reads(rsd, rel, args.monitor_s)
        if args.launch_soundboard:
            report["soundboard_launch"] = await launch_soundboard_with_marker_env(
                rsd, staged["device_path"]
            )
        if args.oslog:
            await asyncio.sleep(0.5)
            report["oslog"] = oslog_grep(MARK, args.oslog_s)
        report["verdict"] = {
            "file_consumer_seen": bool(report.get("monitor", {}).get("events")),
            "marker_in_oslog": (report.get("oslog") or {}).get("marker_hits", 0) > 0,
            "proves_own_code_execution": False,
        }
    finally:
        await rsd.close()
    return report


def main() -> int:
    import argparse

    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--monitor-s", type=float, default=3.0)
    ap.add_argument("--launch-soundboard", action="store_true", default=True)
    ap.add_argument("--oslog", action="store_true", default=True)
    ap.add_argument("--oslog-s", type=int, default=5)
    args = ap.parse_args()
    report = asyncio.run(main_async(args))
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({
        "wrote": str(args.out),
        "own_code_executed": report.get("own_code_executed"),
        "verdict": report.get("verdict"),
    }, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())