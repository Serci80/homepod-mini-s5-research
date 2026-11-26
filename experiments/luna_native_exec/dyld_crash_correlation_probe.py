#!/usr/bin/env python3
"""After DYLD_INSERT on SoundBoard, check crash log domain for dyld/AMFI signals."""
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


async def main_async() -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if getattr(r, "udid", "").startswith(UDID_PREFIX)), None)
    if not rsd:
        return {"error": "no_rsd"}
    report = {"utc": datetime.now(timezone.utc).isoformat()}
    fake = f"bogus_{uuid.uuid4().hex[:8]}.dylib"
    try:
        async with FileServiceService(rsd, Domain.TEMPORARY) as fs:
            await fs.set_file_contents(fake, b"\xca\xfe\xba\xbe" * 4)
            path = await fs.get_real_path(fake)
        report["staged"] = path
        async with AppServiceService(rsd) as appsvc:
            procs_before = await appsvc.list_processes()
            sb_before = [p for p in procs_before if "SoundBoard" in str(p)]
            launch = await appsvc.launch_application(
                "com.apple.SoundBoard",
                kill_existing=True,
                environment={"DYLD_INSERT_LIBRARIES": path},
            )
            report["launch"] = str(launch)[:300]
            await asyncio.sleep(2)
            procs_after = await appsvc.list_processes()
            sb_after = [p for p in procs_after if "SoundBoard" in str(p)]
            report["soundboard_tokens_before"] = sb_before[:2]
            report["soundboard_tokens_after"] = sb_after[:2]
        async with FileServiceService(rsd, Domain.SYSTEM_CRASH_LOGS) as cl:
            names = []
            try:
                # list via get_file_contents on common pattern — best-effort
                for guess in ("SoundBoard", "dyld", "latest"):
                    try:
                        data = await cl.get_file_contents(guess)
                        if data:
                            names.append({"name": guess, "len": len(data)})
                    except Exception:
                        pass
            except Exception as e:
                report["crash_log_error"] = f"{type(e).__name__}: {e}"
            report["crash_samples"] = names
    finally:
        await rsd.close()
    report["own_code_executed"] = "NEIN"
    report["verdict"] = (
        "dyld insert ignored or blocked silently"
        if report.get("soundboard_tokens_after")
        else "launch may have failed"
    )
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    report = asyncio.run(main_async())
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps(report, indent=2)[:800])
    return 0


if __name__ == "__main__":
    raise SystemExit(main())