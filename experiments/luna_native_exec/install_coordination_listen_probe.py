#!/usr/bin/env python3
"""INSTALL with InstallableType=1 streaming zip; log every non-empty XPC response for up to N seconds."""
from __future__ import annotations

import argparse
import asyncio
import json
import plistlib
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
    REQUEST_VERSION,
    InstallCoordinationProxyService,
    _describe_error_data,
)
from pymobiledevice3.tunneld.api import get_tunneld_devices

TUNNEL = ("127.0.0.1", 49151)


async def install_stream(
    bundle: str,
    app_dir: Path,
    installable_type: int,
    listen_s: int,
    udid: str,
    provisioning_hunt: bool,
    profile_paths: list[Path],
) -> dict:
    from streaming_zip_asset_builder import build_streaming_zip_for_app

    blob = build_streaming_zip_for_app(app_dir)
    rsd = (await get_tunneld_devices(TUNNEL))[0]
    profiles: list[bytes] = [p.read_bytes() for p in profile_paths]
    prov_meta = {}
    if provisioning_hunt:
        data, summary = best_profile_bytes(udid, bundle)
        if data:
            profiles.append(data)
            prov_meta = summary.as_brief() if summary else {}
    events: list[dict] = []
    try:
        async with InstallCoordinationProxyService(rsd) as ic:
            conn = ic.service
            tid = 1
            await conn.send_request(
                {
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
                        "InstallableType": XpcUInt64Type(installable_type),
                        "StoreMetadata": {"IsDeveloperInstall": True},
                        "SINFData": b"",
                        "ProvisioningProfiles": profiles,
                    },
                }
            )
            await conn.send_file_transfer(tid, blob)
            deadline = asyncio.get_event_loop().time() + listen_s
            while asyncio.get_event_loop().time() < deadline:
                try:
                    msg = await asyncio.wait_for(conn.receive_response(), timeout=3)
                except asyncio.TimeoutError:
                    continue
                slim = dict(msg)
                if isinstance(slim.get("ErrorData"), bytes):
                    slim["ErrorText"] = _describe_error_data(slim["ErrorData"])
                    slim.pop("ErrorData", None)
                events.append(slim)
                if msg.get("Success") is True:
                    break
                if msg.get("InstallMessageType") == 4 and "ErrorData" in msg:
                    break
        return {
            "bundle": bundle,
            "asset_bytes": len(blob),
            "installable_type": installable_type,
            "provisioning": prov_meta,
            "events": events,
        }
    finally:
        await rsd.close()


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--bundle", required=True)
    ap.add_argument("--app", type=Path, required=True)
    ap.add_argument("--installable-type", type=int, default=1)
    ap.add_argument("--listen", type=int, default=120)
    ap.add_argument("--udid", default="00008006-001C83020C03402E")
    ap.add_argument("--provisioning-hunt", action="store_true")
    ap.add_argument("--provisioning-profile", type=Path, action="append", default=[])
    ap.add_argument("--out", type=Path)
    args = ap.parse_args()
    report = asyncio.run(
        install_stream(
            args.bundle,
            args.app,
            args.installable_type,
            args.listen,
            args.udid,
            args.provisioning_hunt,
            args.provisioning_profile,
        )
    )
    report["utc"] = datetime.now(timezone.utc).isoformat()
    text = json.dumps(report, indent=2)
    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(text, encoding="utf-8")
    print(text)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())