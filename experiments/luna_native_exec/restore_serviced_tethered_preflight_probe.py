#!/usr/bin/env python3
"""Booted OS: restoreserviced tethered preflight (Rose) — TSS-Request bauen, kein Flash."""
from __future__ import annotations

import argparse
import asyncio
import json
from datetime import datetime, timezone
from pathlib import Path

from ipsw_parser.ipsw import IPSW
from pymobiledevice3.restore.preflight import UPDATER_FIRMWARE_PREFIXES, build_tethered_preflight_payload
from pymobiledevice3.services.restore_service import RestoreService
from pymobiledevice3.tunneld.api import get_tunneld_devices

DEFAULT_IPSW = Path(
    "/Users/serci/Library/Group Containers/K36BKF7T3D.group.com.apple.configurator/"
    "Library/Caches/Firmware/AudioAccessory5,1_27.2.1_24K157_Restore.ipsw"
)
TUNNEL = ("127.0.0.1", 49151)


def pick_erase_identity(ipsw: IPSW) -> dict:
    for bi in ipsw.build_manifest.build_identities:
        info = bi.get("Info", {})
        if info.get("RestoreBehavior") == "Erase":
            return dict(bi)
    return dict(ipsw.build_manifest.build_identities[0])


async def main_async(ipsw_path: Path, updaters: list[str]) -> dict:
    ipsw = IPSW.create_from_path(str(ipsw_path))
    bi = pick_erase_identity(ipsw)
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith("00008006")), None)
    if rsd is None:
        return {"error": "no_rsd"}
    report = {
        "schema": "luna.tethered_preflight.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "ipsw_build": ipsw.build_manifest.product_build_version,
        "variant": bi.get("Info", {}).get("Variant"),
        "updaters": updaters,
        "device_flash": False,
    }
    merged_requests: dict = {}
    merged_tags: dict = {}
    failures: dict = {}
    try:
        async with RestoreService(rsd) as svc:
            plain = await svc.get_preflightinfo()
            report["plain_getpreflightinfo_keys"] = sorted((plain.get("preflightinfo") or plain).keys())
            for updater in updaters:
                if updater not in UPDATER_FIRMWARE_PREFIXES:
                    failures[updater] = "unknown_updater"
                    continue
                payload = build_tethered_preflight_payload(ipsw, bi, updater)
                fw_bytes = sum(len(v) for v in payload.get(updater, {}).values())
                row = {"firmware_bytes_sent": fw_bytes, "manifest_tags": list(payload.get(updater, {}).keys())}
                try:
                    info = await svc.get_device_side_preflightinfo(payload)
                    row["ok"] = True
                    if updater in info.get("DeviceInfoRequests", {}):
                        merged_requests[updater] = {
                            "keys": sorted(info["DeviceInfoRequests"][updater].keys())
                            if isinstance(info["DeviceInfoRequests"][updater], dict)
                            else str(type(info["DeviceInfoRequests"][updater]))
                        }
                    if updater in info.get("DeviceInfoTags", {}):
                        merged_tags[updater] = info["DeviceInfoTags"][updater]
                    row["failures"] = info.get("DeviceInfoFailures")
                except Exception as e:
                    row["ok"] = False
                    row["error"] = f"{type(e).__name__}: {e}"
                report[f"updater_{updater}"] = row
    finally:
        await rsd.close()
    report["DeviceInfoRequests_summary"] = merged_requests
    report["DeviceInfoTags_summary"] = merged_tags
    report["DeviceInfoFailures"] = failures
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--ipsw", type=Path, default=DEFAULT_IPSW)
    ap.add_argument("--updaters", default="Rose", help="Comma-separated updater names")
    args = ap.parse_args()
    ups = [u.strip() for u in args.updaters.split(",") if u.strip()]
    report = asyncio.run(main_async(args.ipsw, ups))
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps({"wrote": str(args.out), "error": report.get("error")}, indent=2))
    return 0 if "error" not in report else 1


if __name__ == "__main__":
    raise SystemExit(main())