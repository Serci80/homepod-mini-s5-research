#!/usr/bin/env python3
"""Pre-flight InstallCoordination: query luna bundle, detect IX busy, short install probe without 90s blind wait."""
from __future__ import annotations

import argparse
import asyncio
import json
from datetime import datetime, timezone
from pathlib import Path
import sys

LAB = Path(__file__).resolve().parent
sys.path.insert(0, str(LAB))

from pymobiledevice3.remote.xpc_message import FileTransferType, XpcUInt64Type
from pymobiledevice3.services.install_coordination_proxy import (
    PROTOCOL_VERSION,
    REQUEST_TYPE_INSTALL,
    REQUEST_TYPE_UNINSTALL,
    REQUEST_VERSION,
    InstallCoordinationProxyService,
    _describe_error_data,
)
from pymobiledevice3.tunneld.api import get_tunneld_devices
from streaming_zip_asset_builder import build_streaming_zip_for_app

TUNNEL = ("127.0.0.1", 49151)
UDID = "00008006-001C83020C03402E"


def summarize_ix_msg(msg: dict) -> dict:
    slim = {k: v for k, v in msg.items() if k != "ErrorData"}
    if isinstance(msg.get("ErrorData"), bytes):
        slim["ErrorText"] = _describe_error_data(msg["ErrorData"])
    return slim


async def query_bundle(rsd, bundle: str) -> dict:
    try:
        async with InstallCoordinationProxyService(rsd) as ic:
            rec = await ic.query(bundle)
        return {"ok": True, "path": rec.install_path, "db_sequence": rec.db_sequence}
    except Exception as e:
        return {"ok": False, "error": str(e)}


async def probe_install(rsd, bundle: str, app_dir: Path, listen_s: float) -> dict:
    from lib.provisioning_hunt import best_profile_bytes

    blob = build_streaming_zip_for_app(app_dir)
    prof, meta = best_profile_bytes(UDID, bundle)
    events = []
    async with InstallCoordinationProxyService(rsd) as ic:
        conn = ic.service
        tid = 1
        await conn.send_request({
            "RequestVersion": XpcUInt64Type(REQUEST_VERSION),
            "ProtocolVersion": XpcUInt64Type(PROTOCOL_VERSION),
            "RequestType": XpcUInt64Type(REQUEST_TYPE_INSTALL),
            "AssetSize": XpcUInt64Type(len(blob)),
            "AssetStreamFD": FileTransferType(transfer_size=len(blob), transfer_id=tid),
            "RemoteInstallOptions": {
                "BundleID": bundle,
                "LocalizedName": "LunaProbe",
                "InstallMode": XpcUInt64Type(1),
                "Importance": XpcUInt64Type(1),
                "InstallableType": XpcUInt64Type(1),
                "StoreMetadata": {"IsDeveloperInstall": True},
                "SINFData": b"",
                "ProvisioningProfiles": [prof] if prof else [],
            },
        })
        await conn.send_file_transfer(tid, blob)
        deadline = asyncio.get_event_loop().time() + listen_s
        while asyncio.get_event_loop().time() < deadline:
            try:
                msg = await asyncio.wait_for(conn.receive_response(), timeout=2)
            except asyncio.TimeoutError:
                continue
            events.append(summarize_ix_msg(msg))
            if msg.get("Success") is True or "ErrorData" in msg:
                break
    return {"asset_bytes": len(blob), "provisioning": meta.as_brief() if meta else None, "events": events}


async def main_async(args: argparse.Namespace) -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith(UDID[:8])), rsds[0])
    report = {
        "schema": "luna.ix_session_diagnostic.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "bundle": args.bundle,
    }
    try:
        report["ls_query_before"] = await query_bundle(rsd, args.bundle)
        if args.uninstall_probe:
            async with InstallCoordinationProxyService(rsd) as ic:
                await ic.service.send_request({
                    "RequestVersion": XpcUInt64Type(REQUEST_VERSION),
                    "ProtocolVersion": XpcUInt64Type(PROTOCOL_VERSION),
                    "RequestType": XpcUInt64Type(REQUEST_TYPE_UNINSTALL),
                    "BundleID": args.bundle,
                })
                uninstall_resp = await asyncio.wait_for(ic.service.receive_response(), timeout=10)
            report["uninstall_probe"] = summarize_ix_msg(uninstall_resp)
        if args.install_probe:
            report["install_probe"] = await probe_install(rsd, args.bundle, args.app, args.listen)
            report["ls_query_after"] = await query_bundle(rsd, args.bundle)
    finally:
        await rsd.close()
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--bundle", default="com.luna.processwatch01")
    ap.add_argument("--app", type=Path, default=LAB / "minimal_probe_app" / "LunaProbe.app")
    ap.add_argument("--listen", type=float, default=8.0)
    ap.add_argument("--install-probe", action="store_true")
    ap.add_argument("--uninstall-probe", action="store_true")
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    report = asyncio.run(main_async(args))
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps({
        "wrote": str(args.out),
        "ls_before": report.get("ls_query_before"),
        "install_events": len((report.get("install_probe") or {}).get("events") or []),
    }, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())