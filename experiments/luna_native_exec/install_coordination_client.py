#!/usr/bin/env python3
"""InstallCoordination client. Prefer --app-dir (streaming zip); raw --ipa often triggers IX handler errors."""
from __future__ import annotations

import asyncio
import json
import time
from datetime import datetime, timezone
from pathlib import Path
import sys

LAB = Path(__file__).resolve().parent
if str(LAB) not in sys.path:
    sys.path.insert(0, str(LAB))

from pymobiledevice3.remote.xpc_message import FileTransferType, XpcUInt64Type
from lib.provisioning_hunt import best_profile_bytes  # noqa: E402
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


def _error_detail(msg: dict) -> str | None:
    data = msg.get("ErrorData")
    if isinstance(data, bytes):
        return _describe_error_data(data)
    return None


async def uninstall(rsd, bundle: str) -> dict:
    async with InstallCoordinationProxyService(rsd) as ic:
        await ic.service.send_request({
            "RequestVersion": XpcUInt64Type(REQUEST_VERSION),
            "ProtocolVersion": XpcUInt64Type(PROTOCOL_VERSION),
            "RequestType": XpcUInt64Type(REQUEST_TYPE_UNINSTALL),
            "BundleID": bundle,
        })
        return await asyncio.wait_for(ic.service.receive_response(), timeout=30)


async def install_ipa(
    rsd,
    ipa: Path,
    bundle: str,
    name: str,
    installable_type: int = 1,
    developer: bool = True,
    provisioning_profiles: list[bytes] | None = None,
) -> dict:
    blob = ipa.read_bytes()
    tid = int(time.time_ns() % (2**31 - 1)) | 1
    async with InstallCoordinationProxyService(rsd) as ic:
        conn = ic.service
        await conn.send_request({
            "RequestVersion": XpcUInt64Type(REQUEST_VERSION),
            "ProtocolVersion": XpcUInt64Type(PROTOCOL_VERSION),
            "RequestType": XpcUInt64Type(REQUEST_TYPE_INSTALL),
            "AssetSize": XpcUInt64Type(len(blob)),
            "AssetStreamFD": FileTransferType(transfer_size=len(blob), transfer_id=tid),
            "RemoteInstallOptions": {
                "BundleID": bundle,
                "LocalizedName": name,
                "InstallMode": XpcUInt64Type(1),
                "Importance": XpcUInt64Type(1),
                "InstallableType": XpcUInt64Type(installable_type),
                "StoreMetadata": {"IsDeveloperInstall": developer},
                "SINFData": b"",
                "ProvisioningProfiles": provisioning_profiles or [],
            },
        })
        await conn.send_file_transfer(tid, blob)
        events = []
        for _ in range(80):
            try:
                msg = await asyncio.wait_for(conn.receive_response(), timeout=120)
            except asyncio.TimeoutError:
                events.append({"timeout_index": len(events)})
                break
            row = {k: (v if k != "ErrorData" else _error_detail(msg)) for k, v in msg.items()}
            events.append(row)
            if msg.get("Success") is True:
                return {"ok": True, "events": events}
            if msg.get("ErrorData"):
                return {"ok": False, "events": events, "error_detail": row.get("ErrorData")}
        return {"ok": False, "events": events, "note": "no_terminal_event"}


async def main() -> int:
    import argparse

    ap = argparse.ArgumentParser()
    ap.add_argument("--udid", required=True)
    ap.add_argument("--ipa", type=Path)
    ap.add_argument("--app-dir", type=Path, help="LunaProbe.app → Xcode streaming zip (recommended)")
    ap.add_argument("--installable-type", type=int, default=1)
    ap.add_argument("--customer", action="store_true", help="Non-developer install metadata")
    ap.add_argument("--bundle", default="com.luna.research.probe")
    ap.add_argument("--uninstall-first", action="store_true")
    ap.add_argument("--provisioning-profile", type=Path, action="append", default=[])
    ap.add_argument(
        "--provisioning-hunt",
        action="store_true",
        help="Attach best host .mobileprovision for --udid and --bundle",
    )
    args = ap.parse_args()

    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next(
        (r for r in rsds if r.udid == args.udid or r.udid.startswith(args.udid[:8])),
        rsds[0] if rsds else None,
    )
    if rsd is None:
        raise SystemExit("no tunneld RSD for udid")
    profiles: list[bytes] = []
    prov_meta: dict = {}
    for p in args.provisioning_profile:
        profiles.append(p.read_bytes())
    if args.provisioning_hunt:
        blob, summary = best_profile_bytes(args.udid, args.bundle)
        if blob:
            profiles.append(blob)
            prov_meta = summary.as_brief() if summary else {}
        else:
            prov_meta = {"error": "no_matching_profile"}
    out: dict = {"utc": datetime.now(timezone.utc).isoformat(), "provisioning": prov_meta}
    try:
        if args.uninstall_first:
            out["uninstall"] = await uninstall(rsd, args.bundle)
        asset = args.ipa
        if args.app_dir:
            tmp = Path("/tmp/luna_ix_streaming.zip")
            tmp.write_bytes(build_streaming_zip_for_app(args.app_dir))
            asset = tmp
        if asset:
            out["install"] = await install_ipa(
                rsd,
                asset,
                args.bundle,
                "LunaProbe",
                installable_type=args.installable_type,
                developer=not args.customer,
                provisioning_profiles=profiles or None,
            )
    finally:
        await rsd.close()
    print(json.dumps(out, indent=2, default=lambda o: o.hex() if isinstance(o, bytes) else str(o)))
    return 0


if __name__ == "__main__":
    raise SystemExit(asyncio.run(main()))