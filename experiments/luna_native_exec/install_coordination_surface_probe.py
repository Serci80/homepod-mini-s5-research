#!/usr/bin/env python3
"""Probe install-coordination_proxy: query works; INSTALL needs OOB asset stream (document errors)."""
from __future__ import annotations

import asyncio
import json
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.xpc_message import XpcUInt64Type
from pymobiledevice3.services.install_coordination_proxy import (
    PROTOCOL_VERSION,
    REQUEST_TYPE_QUERY,
    REQUEST_VERSION,
    InstallCoordinationProxyService,
    encode_url,
)
from pymobiledevice3.tunneld.api import get_tunneld_devices

UDID = "00008006-001C83020C03402E"
TUNNEL = ("127.0.0.1", 49151)
OUT = Path(__file__).resolve().parent / "install_coordination_runs"


async def main() -> int:
    stamp = datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
    out_dir = OUT / stamp
    out_dir.mkdir(parents=True, exist_ok=True)
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next(r for r in rsds if r.udid == UDID)
    report: dict = {"schema": "luna.install_coordination_surface.v1", "utc": datetime.now(timezone.utc).isoformat()}
    try:
        async with InstallCoordinationProxyService(rsd) as ic:
            rec = await ic.query("com.apple.HomePodCannedDemo")
            report["query_demo"] = {
                "install_path": rec.install_path,
                "db_uuid": rec.db_uuid,
                "db_sequence": rec.db_sequence,
            }
            await ic.service.send_request({
                "RequestVersion": XpcUInt64Type(REQUEST_VERSION),
                "ProtocolVersion": XpcUInt64Type(PROTOCOL_VERSION),
                "RequestType": XpcUInt64Type(REQUEST_TYPE_QUERY),
                "BundleID": "com.example.luna.not_installed",
            })
            try:
                bad = await ic.service.receive_response()
                report["query_missing_bundle"] = bad
            except Exception as e:
                report["query_missing_bundle_error"] = f"{type(e).__name__}: {e}"
        report["install_lever"] = {
            "service": "com.apple.remote.installcoordination_proxy",
            "remote_xpc": "ok",
            "install_via_proxy": "not in pyd; needs AssetStreamFD + staged IPA (bypasses installation_proxy shim)",
            "staged_url_hint": encode_url("file:///var/tmp/com.apple.CoreDevice/luna_probe_1159.txt"),
        }
    finally:
        await rsd.close()
    p = out_dir / "report.json"
    p.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps(report, indent=2, default=str))
    return 0


if __name__ == "__main__":
    raise SystemExit(asyncio.run(main()))