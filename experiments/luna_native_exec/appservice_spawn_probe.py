#!/usr/bin/env python3
"""Probe com.apple.coredevice.appservice spawnexecutable (non-install execution path)."""
from __future__ import annotations

import asyncio
import json
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.core_device.app_service import AppServiceService
from pymobiledevice3.tunneld.api import get_tunneld_devices

UDID_PREFIX = "00008006"
TUNNEL = ("127.0.0.1", 49151)
OUT = Path(__file__).resolve().parent / "appservice_spawn_runs"


async def try_spawn(executable: str, argv: list[str]) -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith(UDID_PREFIX)), rsds[0])
    row = {"executable": executable, "argv": argv}
    try:
        async with AppServiceService(rsd) as appsvc:
            row["result"] = await appsvc.spawn_executable(executable, argv)
            row["ok"] = True
    except Exception as e:
        row["ok"] = False
        row["error"] = f"{type(e).__name__}: {e}"
    finally:
        await rsd.close()
    return row


async def main() -> int:
    stamp = datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
    OUT.mkdir(parents=True, exist_ok=True)
    candidates = [
        ("/usr/bin/uptime", []),
        ("/bin/echo", ["luna_spawn_probe"]),
        ("/usr/libexec/logd_helper", []),
        ("/System/Developer/usr/libexec/dtdeviceinfod", []),
    ]
    report = {
        "schema": "luna.appservice_spawn_probe.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "attempts": [],
    }
    for exe, argv in candidates:
        report["attempts"].append(await try_spawn(exe, argv))
    path = OUT / f"spawn_{stamp}.json"
    path.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(asyncio.run(main()))