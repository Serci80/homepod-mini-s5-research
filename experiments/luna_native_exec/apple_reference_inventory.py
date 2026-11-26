#!/usr/bin/env python3
"""Inventory installed bundles on HomePod and compare install-coordination records (Apple reference)."""
from __future__ import annotations

import argparse
import asyncio
import json
import subprocess
from collections import Counter
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.services.install_coordination_proxy import InstallCoordinationProxyService
from pymobiledevice3.tunneld.api import get_tunneld_devices

TUNNEL = ("127.0.0.1", 49151)
LAB = Path(__file__).resolve().parent


async def list_apps_cli(rsd) -> list[dict]:
    """Use pyd core-device list-apps via tunnel provider."""
    from pymobiledevice3.remote.remote_service_discovery import RemoteServiceDiscoveryService

    assert isinstance(rsd, RemoteServiceDiscoveryService)
    from pymobiledevice3.remote.core_device.app_service import AppServiceService

    async with AppServiceService(rsd) as svc:
        return await svc.list_apps(include_internal_apps=True, include_hidden_apps=True)


async def install_record(rsd, bundle: str) -> dict:
    try:
        async with InstallCoordinationProxyService(rsd) as ic:
            rec = await ic.query(bundle)
            return {
                "ok": True,
                "install_path": rec.install_path,
                "db_uuid": rec.db_uuid,
                "db_sequence": rec.db_sequence,
            }
    except Exception as e:
        return {"ok": False, "error": f"{type(e).__name__}: {e}"}


def classify_path(path: str | None) -> str:
    if not path:
        return "unknown"
    p = path.replace("file://", "")
    if p.startswith("/Applications/"):
        return "applications_volume"
    if "/System/Library/" in p or p.startswith("/System/"):
        return "system_image"
    if "/private/var/containers/" in p:
        return "user_container_install"
    return "other"


async def main_async(args: argparse.Namespace) -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith("00008006")), rsds[0])
    report: dict = {
        "schema": "luna.apple_reference_inventory.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "udid": rsd.udid,
        "product": getattr(rsd, "product_type", None),
        "os": getattr(rsd, "product_version", None),
    }
    try:
        apps = await list_apps_cli(rsd)
        report["app_count"] = len(apps)
        paths = Counter()
        dev_flags = Counter()
        samples: list[dict] = []
        for app in sorted(apps, key=lambda a: a.get("bundleIdentifier", "")):
            bid = app.get("bundleIdentifier", "")
            path = app.get("path")
            bucket = "applications" if (path or "").startswith("/Applications") else "system_or_other"
            paths[bucket] += 1
            if app.get("isDeveloperApp"):
                dev_flags["developer"] += 1
            else:
                dev_flags["not_developer"] += 1
            rec = await install_record(rsd, bid) if args.with_records else {"skipped": True}
            row = {
                "bundleIdentifier": bid,
                "path": path,
                "name": app.get("name"),
                "isRemovable": app.get("isRemovable"),
                "isFirstParty": app.get("isFirstParty"),
                "isDeveloperApp": app.get("isDeveloperApp"),
                "install_record": rec,
                "path_class": classify_path(rec.get("install_path") if isinstance(rec, dict) else None),
            }
            if args.full or bucket == "applications" or bid.startswith("com.apple.HomePod"):
                samples.append(row)
        report["path_buckets"] = dict(paths)
        report["developer_app_flags"] = dict(dev_flags)
        report["samples"] = samples if args.full else samples[: args.limit]
        local_app = LAB / "minimal_probe_app" / "LunaProbe.app"
        if local_app.is_dir():
            cs = subprocess.run(
                ["codesign", "-d", "--verbose=4", str(local_app / "LunaProbe")],
                capture_output=True,
                text=True,
            )
            ent = subprocess.run(
                ["codesign", "-d", "--entitlements", ":-", str(local_app / "LunaProbe")],
                capture_output=True,
                text=True,
            )
            report["our_probe_codesign"] = {
                "verbose_rc": cs.returncode,
                "verbose_tail": (cs.stderr or cs.stdout)[-1500:],
                "entitlements_rc": ent.returncode,
                "entitlements_xml": (ent.stdout or "")[:4000],
            }
    finally:
        await rsd.close()
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--with-records", action="store_true", default=True)
    ap.add_argument("--full", action="store_true")
    ap.add_argument("--limit", type=int, default=40)
    args = ap.parse_args()
    report = asyncio.run(main_async(args))
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({"wrote": str(args.out), "apps": report.get("app_count"), "samples": len(report.get("samples", []))}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())