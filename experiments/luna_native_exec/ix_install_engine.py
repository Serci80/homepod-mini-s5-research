#!/usr/bin/env python3
"""
InstallCoordination install path: clear stuck IX state, streaming-zip asset, event harvest.
"""
from __future__ import annotations

import argparse
import asyncio
import json
import time
from datetime import datetime, timezone
from pathlib import Path
import sys

LAB = Path(__file__).resolve().parent
sys.path.insert(0, str(LAB))

from lib.provisioning_hunt import best_profile_bytes  # noqa: E402
from pymobiledevice3.remote.xpc_message import FileTransferType, XpcUInt64Type
from pymobiledevice3.services.install_coordination_proxy import (
    PROTOCOL_VERSION,
    REQUEST_TYPE_INSTALL,
    REQUEST_TYPE_REVERT_STASH,
    REQUEST_TYPE_UNINSTALL,
    REQUEST_VERSION,
    InstallCoordinationProxyService,
    _describe_error_data,
)
from pymobiledevice3.tunneld.api import get_tunneld_devices
from streaming_zip_asset_builder import build_streaming_zip_for_app

TUNNEL = ("127.0.0.1", 49151)


def slim_msg(msg: dict) -> dict:
    out = {}
    for k, v in msg.items():
        if k == "ErrorData" and isinstance(v, bytes):
            out["ErrorData"] = _describe_error_data(v)
        elif k not in ("AssetStreamFD",):
            out[k] = v
    return out


async def ix_request(rsd, req: dict, timeout: float = 30) -> dict:
    async with InstallCoordinationProxyService(rsd) as ic:
        await ic.service.send_request(req)
        try:
            return await asyncio.wait_for(ic.service.receive_response(), timeout=timeout)
        except asyncio.TimeoutError:
            return {"Success": False, "ErrorData": b"", "note": "timeout"}


async def clear_ix_state(rsd, bundle: str) -> dict:
    base = {
        "RequestVersion": XpcUInt64Type(REQUEST_VERSION),
        "ProtocolVersion": XpcUInt64Type(PROTOCOL_VERSION),
    }
    steps = {}
    steps["revert_stash"] = slim_msg(
        await ix_request(rsd, {**base, "RequestType": XpcUInt64Type(REQUEST_TYPE_REVERT_STASH)})
    )
    steps["uninstall"] = slim_msg(
        await ix_request(
            rsd,
            {**base, "RequestType": XpcUInt64Type(REQUEST_TYPE_UNINSTALL), "BundleID": bundle},
        )
    )
    return steps


async def query_bundle(rsd, bundle: str) -> dict:
    try:
        async with InstallCoordinationProxyService(rsd) as ic:
            rec = await ic.query(bundle)
        return {"ok": True, "install_path": rec.install_path, "db_sequence": rec.db_sequence}
    except Exception as e:
        return {"ok": False, "error": str(e)}


async def install_streaming_app(
    rsd,
    bundle: str,
    app_dir: Path,
    profiles: list[bytes] | None,
    listen_s: float = 120.0,
) -> dict:
    blob = build_streaming_zip_for_app(app_dir)
    tid = int(time.time_ns() % (2**31 - 1)) | 1
    events = []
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
                "LocalizedName": "LunaProbe",
                "InstallMode": XpcUInt64Type(1),
                "Importance": XpcUInt64Type(1),
                "InstallableType": XpcUInt64Type(1),
                "StoreMetadata": {"IsDeveloperInstall": True},
                "SINFData": b"",
                "ProvisioningProfiles": profiles or [],
            },
        })
        await conn.send_file_transfer(tid, blob)
        deadline = asyncio.get_event_loop().time() + listen_s
        while asyncio.get_event_loop().time() < deadline:
            try:
                msg = await asyncio.wait_for(conn.receive_response(), timeout=15)
            except asyncio.TimeoutError:
                events.append({"listen": "idle"})
                continue
            events.append(slim_msg(msg))
            if msg.get("Success") is True:
                return {"ok": True, "asset_bytes": len(blob), "events": events}
            if msg.get("ErrorData"):
                return {
                    "ok": False,
                    "asset_bytes": len(blob),
                    "events": events,
                    "error": slim_msg(msg).get("ErrorData"),
                }
    return {"ok": False, "asset_bytes": len(blob), "events": events, "note": "listen_exhausted"}


async def main_async(args: argparse.Namespace) -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next(
        (r for r in rsds if r.udid == args.udid or r.udid.startswith(args.udid[:8])),
        rsds[0] if rsds else None,
    )
    if rsd is None:
        raise SystemExit("no RSD")

    profiles: list[bytes] = []
    prov_meta = {}
    if args.provisioning_hunt:
        blob, summary = best_profile_bytes(args.udid, args.bundle)
        if blob:
            profiles.append(blob)
            prov_meta = summary.as_brief() if summary else {}
        else:
            prov_meta = {"error": "no_profile"}

    report = {
        "schema": "luna.ix_install_engine.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "bundle": args.bundle,
        "provisioning": prov_meta,
    }
    try:
        report["ls_before"] = await query_bundle(rsd, args.bundle)
        if args.clear:
            report["clear"] = await clear_ix_state(rsd, args.bundle)
        if args.install:
            report["install"] = await install_streaming_app(
                rsd, args.bundle, args.app, profiles, listen_s=args.listen
            )
            report["ls_after"] = await query_bundle(rsd, args.bundle)
    finally:
        await rsd.close()
    return report


def main() -> int:
    ap = argparse.ArgumentParser(description="IX clear + streaming-zip install")
    ap.add_argument("--udid", default="00008006-001C83020C03402E")
    ap.add_argument("--bundle", default="com.luna.processwatch01")
    ap.add_argument(
        "--app",
        type=Path,
        default=LAB / "minimal_probe_app" / "LunaProbe.app",
    )
    ap.add_argument("--listen", type=float, default=90.0)
    ap.add_argument("--clear", action="store_true", default=True)
    ap.add_argument("--no-clear", action="store_false", dest="clear")
    ap.add_argument("--install", action="store_true", default=True)
    ap.add_argument("--provisioning-hunt", action="store_true", default=True)
    ap.add_argument("--no-provisioning-hunt", action="store_false", dest="provisioning_hunt")
    ap.add_argument("--out", type=Path)
    args = ap.parse_args()
    report = asyncio.run(main_async(args))
    text = json.dumps(report, indent=2, default=str)
    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(text, encoding="utf-8")
        print(json.dumps({"wrote": str(args.out), "install_ok": (report.get("install") or {}).get("ok")}, indent=2))
    else:
        print(text)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())