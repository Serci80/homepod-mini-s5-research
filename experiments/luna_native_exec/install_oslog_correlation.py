#!/usr/bin/env python3
"""Correlate InstallCoordination attempts with filtered device syslog (new hypothesis per run)."""
from __future__ import annotations

import argparse
import asyncio
import json
import subprocess
import sys
import time
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.xpc_message import FileTransferType, XpcUInt64Type
from pymobiledevice3.services.install_coordination_proxy import (
    PROTOCOL_VERSION,
    REQUEST_TYPE_INSTALL,
    REQUEST_VERSION,
    InstallCoordinationProxyService,
    _describe_error_data,
)
from pymobiledevice3.tunneld.api import get_tunneld_devices

TUNNEL = ("127.0.0.1", 49151)
LAB = Path(__file__).resolve().parent


async def install_once(
    bundle: str,
    blob: bytes,
    installable_type: int,
    listen_s: float,
) -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith("00008006")), rsds[0])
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
                        "StoreMetadata": {"ApplicationType": "Developer"},
                        "SINFData": b"",
                        "ProvisioningProfiles": [],
                    },
                }
            )
            await conn.send_file_transfer(tid, blob)
            deadline = time.monotonic() + listen_s
            while time.monotonic() < deadline:
                try:
                    msg = await asyncio.wait_for(conn.receive_response(), timeout=2.5)
                except asyncio.TimeoutError:
                    continue
                slim = {k: v for k, v in msg.items() if k != "ErrorData"}
                if isinstance(msg.get("ErrorData"), bytes):
                    slim["ErrorText"] = _describe_error_data(msg["ErrorData"])
                events.append(slim)
                if msg.get("Success") is True or (
                    msg.get("InstallMessageType") == 4 and "ErrorData" in msg
                ):
                    break
    finally:
        await rsd.close()
    return {
        "bundle": bundle,
        "installable_type": installable_type,
        "asset_bytes": len(blob),
        "xpc_events": events,
    }


def run_syslog(udid: str, out: Path, duration_s: float) -> None:
    proc = subprocess.Popen(
        [
            sys.executable,
            "-m",
            "pymobiledevice3",
            "syslog",
            "live",
            "--tunnel",
            udid,
            "-o",
            str(out),
            "-mi",
            "ix",
        ],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    try:
        time.sleep(duration_s)
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()


async def main_async(args: argparse.Namespace) -> dict:
    sys.path.insert(0, str(LAB))
    from streaming_zip_asset_builder import build_streaming_zip_for_app

    app = args.app
    import plistlib
    import subprocess

    subprocess.run(
        ["/usr/libexec/PlistBuddy", "-c", f"Set :CFBundleIdentifier {args.bundle}", str(app / "Info.plist")],
        check=True,
    )
    blob = build_streaming_zip_for_app(app)
    log_path = args.out / "syslog_ix.log"
    args.out.mkdir(parents=True, exist_ok=True)

    loop = asyncio.get_event_loop()
    log_task = loop.run_in_executor(None, run_syslog, args.udid, log_path, args.listen + 5)
    await asyncio.sleep(1.0)
    install_report = await install_once(args.bundle, blob, args.installable_type, args.listen)
    await log_task
    install_report["syslog_path"] = str(log_path)
    if log_path.is_file():
        text = log_path.read_text(errors="replace")
        install_report["syslog_lines"] = len(text.splitlines())
        keys = [
            "kIXRemoteInstallableTypeEmbedded",
            "installableType must be",
            "InvalidCodeSignature",
            "kIXUserPresentableInvalidCodeSignatureError",
            "ManagedConfiguration",
            "IXRemoteErrorDomain",
            args.bundle,
        ]
        install_report["syslog_hits"] = {k: text.count(k) for k in keys if k in text}
        install_report["syslog_sample"] = "\n".join(
            [ln for ln in text.splitlines() if any(h in ln for h in keys)][:40]
        )
    return install_report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--udid", default="00008006-001C83020C03402E")
    ap.add_argument("--bundle", required=True)
    ap.add_argument("--app", type=Path, default=LAB / "minimal_probe_app/LunaProbe.app")
    ap.add_argument("--installable-type", type=int, default=1)
    ap.add_argument("--listen", type=float, default=25)
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    report = asyncio.run(main_async(args))
    report["utc"] = datetime.now(timezone.utc).isoformat()
    report["hypothesis"] = args.bundle
    out_json = args.out / "correlation.json"
    out_json.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps(report, indent=2)[:12000])
    return 0


if __name__ == "__main__":
    raise SystemExit(main())