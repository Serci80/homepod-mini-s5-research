#!/usr/bin/env python3
"""Probe CoreDevice installroot with pathOnHost + configuration (XCTest/DarwinUp roots)."""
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
DDI = Path("/Volumes/Xcode_tvOS_Cryptex_DDI")
FEATURE = "com.apple.coredevice.feature.installroot"


def root_point_variants() -> list[dict]:
    return [
        {"relative": "developer"},
        {"relative": "/"},
        {"relative": "Xcode"},
    ]


async def main_async(out: Path) -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if getattr(r, "udid", "").startswith(UDID_PREFIX)), None)
    if not rsd:
        return {"error": "no_rsd"}
    host_roots = []
    if DDI.is_dir():
        for candidate in (DDI, DDI / "Developer", DDI / "usr"):
            if candidate.is_dir():
                host_roots.append(str(candidate.resolve()))
    host_roots.append(
        str((Path(__file__).resolve().parent / "artifacts/LUNAExecProbe.app").resolve())
    )

    report = {
        "schema": "luna.installroot_host_probe.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "own_code_executed": "NEIN",
        "attempts": [],
    }
    configs = ["developer", "Xcode", "com.apple.dt.DVT", "Default"]
    try:
        async with AppServiceService(rsd) as appsvc:
            # staged on-device copy of probe for pathOnRemoteDevice attempts
            rel = f"luna_root_{uuid.uuid4().hex[:8]}.app"
            device_path = ""
            async with FileServiceService(rsd, Domain.TEMPORARY) as fs:
                probe = Path(__file__).resolve().parent / "artifacts/LUNAExecProbe.app/LUNAExecProbe"
                if probe.is_file():
                    await fs.set_file_contents(rel, probe.read_bytes())
                    device_path = await fs.get_real_path(rel)

            for hp in host_roots[:4]:
                for rp in root_point_variants():
                    for cfg in configs[:2]:
                        for variant, extra in (
                            ("pathOnHost", {"pathOnHost": {"relative": hp}}),
                            ("pathOnHost_wrapped", {"pathOnHost": {"_0": {"relative": hp}}}),
                            (
                                "pathOnRemoteDevice",
                                {"pathOnRemoteDevice": {"relative": device_path or "/dev/null"}},
                            ),
                        ):
                            args = {
                                "rootPoint": rp,
                                "configuration": cfg,
                                "automation": False,
                                **extra,
                            }
                            row = {"variant": variant, "args": args}
                            try:
                                row["response"] = await appsvc.invoke(FEATURE, args)
                                row["ok"] = True
                            except Exception as e:
                                row["ok"] = False
                                row["error"] = f"{type(e).__name__}: {e}"[:500]
                            report["attempts"].append(row)
                            if row.get("ok"):
                                break
                        else:
                            continue
                        break
    finally:
        await rsd.close()
    report["any_ok"] = any(a.get("ok") for a in report["attempts"])
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    report = asyncio.run(main_async(args.out))
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps({"wrote": str(args.out), "any_ok": report.get("any_ok")}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())