#!/usr/bin/env python3
"""Experimental INSTALL via com.apple.remote.installcoordination_proxy (AssetStream as FileTransfer)."""
from __future__ import annotations

import asyncio
import json
import plistlib
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.xpc_message import FileTransferType, XpcUInt64Type
from pymobiledevice3.services.install_coordination_proxy import (
    PROTOCOL_VERSION,
    REQUEST_TYPE_INSTALL,
    REQUEST_VERSION,
    InstallCoordinationProxyService,
)
from pymobiledevice3.tunneld.api import get_tunneld_devices

UDID = "00008006-001C83020C03402E"
TUNNEL = ("127.0.0.1", 49151)
IPA = Path(__file__).resolve().parent / "minimal_probe_app" / "LunaProbe.ipa"
BUNDLE = "com.luna.research.probe"
OUT = Path(__file__).resolve().parent / "install_coordination_runs"


async def try_install(install_mode: int, installable_type: int) -> dict:
    ipa = IPA.read_bytes()
    transfer_id = 1
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next(r for r in rsds if r.udid == UDID)
    row: dict = {"install_mode": install_mode, "installable_type": installable_type, "ipa_bytes": len(ipa)}
    try:
        async with InstallCoordinationProxyService(rsd) as ic:
            conn = ic.service
            req = {
                "RequestVersion": XpcUInt64Type(REQUEST_VERSION),
                "ProtocolVersion": XpcUInt64Type(PROTOCOL_VERSION),
                "RequestType": XpcUInt64Type(REQUEST_TYPE_INSTALL),
                "AssetSize": XpcUInt64Type(len(ipa)),
                "AssetStreamFD": FileTransferType(transfer_size=len(ipa), transfer_id=transfer_id),
                "RemoteInstallOptions": {
                    "BundleID": BUNDLE,
                    "LocalizedName": "LunaProbe",
                    "InstallMode": XpcUInt64Type(install_mode),
                    "Importance": XpcUInt64Type(1),
                    "InstallableType": XpcUInt64Type(installable_type),
                    "StoreMetadata": {},
                    "SINFData": b"",
                    "ProvisioningProfiles": [],
                },
            }
            await conn.send_request(req)
            await conn.send_file_transfer(transfer_id, ipa)
            responses = []
            for _ in range(30):
                try:
                    msg = await asyncio.wait_for(conn.receive_response(), timeout=45)
                except asyncio.TimeoutError:
                    row["timeout_after_responses"] = len(responses)
                    break
                responses.append(msg)
                if msg.get("Success") is True:
                    row["success"] = True
                    break
                if msg.get("Success") is False and msg.get("ErrorData"):
                    row["error_response"] = msg
                    break
                if "PercentComplete" in msg or "Phase" in msg or "Progress" in msg:
                    continue
            row["responses"] = responses
    finally:
        await rsd.close()
    return row


async def main() -> int:
    stamp = datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
    out_dir = OUT / f"install_attempt_{stamp}"
    out_dir.mkdir(parents=True, exist_ok=True)
    report = {
        "schema": "luna.install_coordination_install.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "bundle": BUNDLE,
        "attempts": [],
    }
    for mode, itype in [(0, 0), (1, 0), (0, 1), (1, 1)]:
        attempt = await try_install(mode, itype)
        report["attempts"].append(attempt)
        if attempt.get("success"):
            break
    # verify install record
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next(r for r in rsds if r.udid == UDID)
    try:
        async with InstallCoordinationProxyService(rsd) as ic:
            try:
                rec = await ic.query(BUNDLE)
                report["post_query"] = {"install_path": rec.install_path, "db_sequence": rec.db_sequence}
            except Exception as e:
                report["post_query_error"] = f"{type(e).__name__}: {e}"
    finally:
        await rsd.close()

    def default(o):
        if isinstance(o, bytes):
            return {"$hex": o[:200].hex() + ("…" if len(o) > 200 else "")}
        return str(o)

    path = out_dir / "report.json"
    path.write_text(json.dumps(report, indent=2, default=default), encoding="utf-8")
    print(json.dumps({"wrote": str(path), "success": any(a.get("success") for a in report["attempts"])}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(asyncio.run(main()))