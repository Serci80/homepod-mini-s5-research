#!/usr/bin/env python3
"""Deep SoundBoard launch forensics: LS record bytes, list_processes, stdio console."""
from __future__ import annotations

import argparse
import asyncio
import base64
import json
import uuid
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.core_device.app_service import AppServiceService
from pymobiledevice3.remote.core_device.open_stdio_socket import OpenStdioSocketService
from pymobiledevice3.remote.xpc_message import XpcUInt64Type
from pymobiledevice3.services.install_coordination_proxy import (
    PROTOCOL_VERSION,
    REQUEST_TYPE_QUERY,
    REQUEST_VERSION,
    InstallCoordinationProxyService,
    decode_url,
)
from pymobiledevice3.services.dvt.instruments.device_info import DeviceInfo
from pymobiledevice3.services.dvt.instruments.dvt_provider import DvtProvider
from pymobiledevice3.tunneld.api import get_tunneld_devices

TUNNEL = ("127.0.0.1", 49151)
FOCUS = ("com.apple.SoundBoard", "com.apple.HomePodCannedDemo", "com.apple.assistivetouchd")


async def raw_query(rsd, bundle: str) -> dict:
    async with InstallCoordinationProxyService(rsd) as ic:
        await ic.service.send_request({
            "RequestVersion": XpcUInt64Type(REQUEST_VERSION),
            "ProtocolVersion": XpcUInt64Type(PROTOCOL_VERSION),
            "RequestType": XpcUInt64Type(REQUEST_TYPE_QUERY),
            "BundleID": bundle,
        })
        resp = await ic.service.receive_response()
    pid_bytes = resp.get("PersistentIdentifier")
    return {
        "success": resp.get("Success"),
        "install_path": decode_url(resp.get("InstallPath")),
        "db_uuid": resp.get("DBUUID"),
        "db_sequence": resp.get("DBSequence"),
        "persistent_identifier_b64": base64.b64encode(pid_bytes).decode() if isinstance(pid_bytes, bytes) else None,
        "persistent_identifier_len": len(pid_bytes) if isinstance(pid_bytes, bytes) else 0,
        "response_keys": sorted(resp.keys()),
    }


async def coredevice_process_tokens(rsd, bundle: str) -> dict:
    async with AppServiceService(rsd) as appsvc:
        tokens = await appsvc.list_processes()
    short = bundle.split(".")[-1]
    hits = [
        t for t in tokens
        if short.lower() in (t.get("executableURL", {}).get("relative", "") or "").lower()
        or bundle in json.dumps(t, default=str)
    ]
    return {"count_all": len(tokens), "hits": hits[:5]}


async def launch_with_stdio(rsd, bundle: str, wait_s: float) -> dict:
    async with OpenStdioSocketService(rsd) as stdio:
        stdio_id = stdio.identifier
        async with AppServiceService(rsd) as appsvc:
            try:
                launch = await appsvc.launch_application(
                    bundle,
                    kill_existing=True,
                    stdio_identifier=stdio_id,
                )
                ok = True
            except Exception as e:
                return {"ok": False, "error": f"{type(e).__name__}: {e}"}
        chunks: list[str] = []
        end = asyncio.get_event_loop().time() + wait_s
        while asyncio.get_event_loop().time() < end:
            data = await stdio.read(4096)
            if not data:
                await asyncio.sleep(0.1)
                continue
            chunks.append(data.decode("utf-8", "replace"))
        return {
            "ok": ok,
            "launch": launch,
            "stdio_lines": chunks[:40],
            "stdio_line_count": len(chunks),
        }


async def proclist_detail(rsd, bundle: str) -> list[dict]:
    short = bundle.split(".")[-1]
    async with DvtProvider(rsd) as dvt, DeviceInfo(dvt) as di:
        procs = await di.proclist()
    return [
        {k: p.get(k) for k in ("pid", "name", "realAppName", "isApplication", "startDate")}
        for p in procs
        if short in (p.get("name") or "") or bundle in (p.get("realAppName") or "")
    ]


async def main_async(args: argparse.Namespace) -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith("00008006")), rsds[0])
    bundles = args.bundles or list(FOCUS)
    report = {
        "schema": "luna.soundboard_launch_forensics.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "bundles": {},
    }
    try:
        for bundle in bundles:
            row = {
                "ls_query": await raw_query(rsd, bundle),
                "process_tokens_before": await coredevice_process_tokens(rsd, bundle),
            }
            if bundle == "com.apple.SoundBoard" or args.launch_all:
                row["launch_stdio"] = await launch_with_stdio(rsd, bundle, args.stdio_wait)
                row["proclist_after"] = await proclist_detail(rsd, bundle)
            report["bundles"][bundle] = row
        # diff persistent identifiers
        ids = {
            b: report["bundles"][b]["ls_query"].get("persistent_identifier_b64")
            for b in bundles
            if report["bundles"][b]["ls_query"].get("success")
        }
        report["persistent_id_unique"] = len(set(ids.values()))
        report["persistent_id_lengths"] = {
            b: report["bundles"][b]["ls_query"].get("persistent_identifier_len") for b in bundles
        }
    finally:
        await rsd.close()
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--bundles", nargs="*")
    ap.add_argument("--launch-all", action="store_true")
    ap.add_argument("--stdio-wait", type=float, default=2.0)
    args = ap.parse_args()
    report = asyncio.run(main_async(args))
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps({
        "wrote": str(args.out),
        "persistent_id_lengths": report.get("persistent_id_lengths"),
        "soundboard_stdio_lines": report.get("bundles", {}).get("com.apple.SoundBoard", {}).get("launch_stdio", {}).get("stdio_line_count"),
    }, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())