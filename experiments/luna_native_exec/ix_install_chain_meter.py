#!/usr/bin/env python3
"""
IX install chain measurements — where does the pipeline stop?

Outputs evidence only (no assumed root cause labels).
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
from pymobiledevice3.exceptions import PyMobileDevice3Exception
from pymobiledevice3.remote.core_device.app_service import AppServiceService
from pymobiledevice3.remote.xpc_message import FileTransferType, XpcUInt64Type
from pymobiledevice3.services.install_coordination_proxy import (
    PROTOCOL_VERSION,
    REQUEST_TYPE_INSTALL,
    REQUEST_TYPE_QUERY,
    REQUEST_TYPE_UNINSTALL,
    REQUEST_VERSION,
    InstallCoordinationProxyService,
    _describe_error_data,
)
from pymobiledevice3.tunneld.api import get_tunneld_devices
from streaming_zip_asset_builder import build_streaming_zip_for_app

TUNNEL = ("127.0.0.1", 49151)
UDID = "00008006-001C83020C03402E"
INSTALL_PROC_HINTS = (
    "installd",
    "installcoordination",
    "mobileinstallation",
    "misagent",
    "amfid",
    "containermanager",
)


def slim_ix(msg: dict) -> dict:
    out = {}
    for k, v in msg.items():
        if k == "ErrorData" and isinstance(v, bytes):
            out[k] = _describe_error_data(v)
        elif k != "AssetStreamFD":
            out[k] = v
    return out


async def rsd_for(udid: str):
    rsds = await get_tunneld_devices(TUNNEL)
    for r in rsds:
        if r.udid == udid or r.udid.startswith(udid[:8]):
            return r
    return rsds[0] if rsds else None


async def ix_op(rsd, request_type: int, extra: dict | None = None, timeout: float = 25) -> dict:
    base = {
        "RequestVersion": XpcUInt64Type(REQUEST_VERSION),
        "ProtocolVersion": XpcUInt64Type(PROTOCOL_VERSION),
        "RequestType": XpcUInt64Type(request_type),
    }
    if extra:
        base.update(extra)
    t0 = time.monotonic()
    async with InstallCoordinationProxyService(rsd) as ic:
        await ic.service.send_request(base)
        try:
            resp = await asyncio.wait_for(ic.service.receive_response(), timeout=timeout)
        except asyncio.TimeoutError:
            return {"op_ms": round((time.monotonic() - t0) * 1000), "timeout": True}
    return {"op_ms": round((time.monotonic() - t0) * 1000), **slim_ix(resp)}


async def ix_query(rsd, bundle: str) -> dict:
    try:
        async with InstallCoordinationProxyService(rsd) as ic:
            rec = await ic.query(bundle)
        return {"ok": True, "path": rec.install_path, "db_sequence": rec.db_sequence}
    except Exception as e:
        return {"ok": False, "error": str(e)}


async def process_snapshot(rsd) -> dict:
    t0 = time.monotonic()
    try:
        async with AppServiceService(rsd) as appsvc:
            tokens = await appsvc.list_processes()
    except Exception as e:
        return {"error": f"{type(e).__name__}: {e}", "ms": round((time.monotonic() - t0) * 1000)}
    hits = []
    for t in tokens:
        blob = json.dumps(t, default=str).lower()
        if any(h in blob for h in INSTALL_PROC_HINTS):
            hits.append(
                {
                    "pid": t.get("processIdentifier"),
                    "name": (t.get("executableURL") or {}).get("relative"),
                    "bundle": t.get("bundleIdentifier"),
                }
            )
    return {
        "ms": round((time.monotonic() - t0) * 1000),
        "install_related_count": len(hits),
        "install_related": hits[:12],
        "total_processes": len(tokens),
    }


async def meter_install(
    rsd,
    bundle: str,
    blob: bytes,
    profiles: list[bytes],
    listen_s: float,
    transfer_id: int,
    asset_size_announced: int | None,
    poll_s: float,
) -> dict:
    """Instrumented INSTALL on one persistent connection."""
    announced = asset_size_announced if asset_size_announced is not None else len(blob)
    report: dict = {
        "bundle": bundle,
        "blob_len": len(blob),
        "asset_size_announced": announced,
        "transfer_id": transfer_id,
    }
    report["snapshots"] = {"t0_before_request": await process_snapshot(rsd)}

    events: list[dict] = []
    t_install_start = time.monotonic()

    async with InstallCoordinationProxyService(rsd) as ic:
        conn = ic.service
        await conn.send_request(
            {
                "RequestVersion": XpcUInt64Type(REQUEST_VERSION),
                "ProtocolVersion": XpcUInt64Type(PROTOCOL_VERSION),
                "RequestType": XpcUInt64Type(REQUEST_TYPE_INSTALL),
                "AssetSize": XpcUInt64Type(announced),
                "AssetStreamFD": FileTransferType(transfer_size=announced, transfer_id=transfer_id),
                "RemoteInstallOptions": {
                    "BundleID": bundle,
                    "LocalizedName": "LunaProbe",
                    "InstallMode": XpcUInt64Type(1),
                    "Importance": XpcUInt64Type(1),
                    "InstallableType": XpcUInt64Type(1),
                    "StoreMetadata": {"IsDeveloperInstall": True},
                    "SINFData": b"",
                    "ProvisioningProfiles": profiles,
                },
            }
        )
        report["request_sent_ms"] = round((time.monotonic() - t_install_start) * 1000)

        t_xfer = time.monotonic()
        transfer_error = None
        xfer_bytes = blob if len(blob) >= announced else blob  # short payload when announced > len(blob)
        try:
            await conn.send_file_transfer(transfer_id, xfer_bytes)
            report["transfer"] = {
                "ok": True,
                "ms": round((time.monotonic() - t_xfer) * 1000),
                "bytes_sent": min(announced, len(blob)),
            }
        except Exception as e:
            transfer_error = f"{type(e).__name__}: {e}"
            report["transfer"] = {
                "ok": False,
                "ms": round((time.monotonic() - t_xfer) * 1000),
                "error": transfer_error,
            }

        report["snapshots"]["t1_after_transfer"] = await process_snapshot(rsd)

        first_msg_ms = None
        deadline = time.monotonic() + listen_s
        next_poll = time.monotonic() + poll_s
        poll_idx = 0
        while time.monotonic() < deadline:
            wait = min(8.0, deadline - time.monotonic(), max(0.1, next_poll - time.monotonic()))
            try:
                msg = await asyncio.wait_for(conn.receive_response(), timeout=wait)
            except asyncio.TimeoutError:
                if time.monotonic() >= next_poll:
                    poll_idx += 1
                    report["snapshots"][f"t_poll_{poll_idx}_{round(time.monotonic()-t_install_start)}s"] = (
                        await process_snapshot(rsd)
                    )
                    next_poll += poll_s
                continue
            ev = slim_ix(msg)
            ev["since_install_start_ms"] = round((time.monotonic() - t_install_start) * 1000)
            events.append(ev)
            if first_msg_ms is None:
                first_msg_ms = ev["since_install_start_ms"]
            if msg.get("Success") is True:
                report["terminal"] = "success"
                break
            if msg.get("ErrorData"):
                report["terminal"] = "error_xpc"
                break
        else:
            report["terminal"] = "listen_timeout"

    report["xpc"] = {
        "event_count": len(events),
        "first_message_ms": first_msg_ms,
        "events": events,
    }
    report["total_install_phase_ms"] = round((time.monotonic() - t_install_start) * 1000)
    return report


async def run_battery(args: argparse.Namespace) -> dict:
    rsd = await rsd_for(args.udid)
    if rsd is None:
        raise SystemExit("no RSD")

    app_blob = build_streaming_zip_for_app(args.app)
    prof: list[bytes] = []
    if args.provisioning_hunt:
        pb, _ = best_profile_bytes(args.udid, args.bundle)
        if pb:
            prof.append(pb)

    out: dict = {
        "schema": "luna.ix_install_chain_meter.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "udid": args.udid,
        "bundle_primary": args.bundle,
        "note_epistemik": "Stille Phase != Transfer-Ende; Reboot != Session-Heilung ohne Gegenprobe",
    }

    try:
        out["baseline"] = {
            "query_primary": await ix_query(rsd, args.bundle),
            "uninstall_primary": await ix_op(
                rsd, REQUEST_TYPE_UNINSTALL, {"BundleID": args.bundle}
            ),
            "query_primary_after_uninstall": await ix_query(rsd, args.bundle),
            "query_apple_prefs": await ix_query(rsd, "com.apple.Preferences"),
        }

        if args.case_wrong_size:
            tid = (int(time.time()) % 100000) * 2 + 3
            wrong = len(app_blob) + 4096
            out["install_wrong_announced_size"] = await meter_install(
                rsd,
                args.bundle + ".wrongsize",
                app_blob,
                prof,
                listen_s=min(45, args.listen),
                transfer_id=tid,
                asset_size_announced=wrong,
                poll_s=args.poll,
            )

        if args.case_tiny_asset:
            tiny = app_blob[:2048]
            tid = (int(time.time()) % 100000) * 2 + 5
            out["install_tiny_truncated_zip"] = await meter_install(
                rsd,
                args.bundle + ".tiny",
                tiny,
                prof,
                listen_s=min(45, args.listen),
                transfer_id=tid,
                asset_size_announced=len(tiny),
                poll_s=args.poll,
            )

        if args.case_alt_bundle:
            alt = args.alt_bundle
            tid = (int(time.time()) % 100000) * 2 + 7
            out["install_alt_bundle"] = await meter_install(
                rsd,
                alt,
                app_blob,
                prof,
                listen_s=min(60, args.listen),
                transfer_id=tid,
                asset_size_announced=None,
                poll_s=args.poll,
            )
            out["query_alt_bundle"] = await ix_query(rsd, alt)

        if args.case_install_normal:
            tid = (int(time.time()) % 100000) * 2 + 1
            out["install_normal"] = await meter_install(
                rsd,
                args.bundle,
                app_blob,
                prof,
                listen_s=args.listen,
                transfer_id=tid,
                asset_size_announced=None,
                poll_s=args.poll,
            )
            out["post_install_immediate"] = {
                "query": await ix_query(rsd, args.bundle),
                "uninstall": await ix_op(rsd, REQUEST_TYPE_UNINSTALL, {"BundleID": args.bundle}),
            }
            tid2 = tid + 10
            out["install_repeat_short_listen"] = await meter_install(
                rsd,
                args.bundle,
                app_blob,
                prof,
                listen_s=12,
                transfer_id=tid2,
                asset_size_announced=None,
                poll_s=6,
            )

    finally:
        await rsd.close()
    return out


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--udid", default=UDID)
    ap.add_argument("--bundle", default="com.luna.processwatch01")
    ap.add_argument("--alt-bundle", default="com.luna.meter.alt01")
    ap.add_argument("--app", type=Path, default=LAB / "minimal_probe_app" / "LunaProbe.app")
    ap.add_argument("--listen", type=float, default=90)
    ap.add_argument("--poll", type=float, default=20)
    ap.add_argument("--provisioning-hunt", action="store_true", default=True)
    ap.add_argument("--no-provisioning-hunt", action="store_false", dest="provisioning_hunt")
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--install-normal", action="store_true", default=True)
    ap.add_argument("--no-install-normal", action="store_false", dest="case_install_normal")
    ap.add_argument("--wrong-size", action="store_true", default=True)
    ap.add_argument("--no-wrong-size", action="store_false", dest="case_wrong_size")
    ap.add_argument("--tiny", action="store_true", default=True)
    ap.add_argument("--no-tiny", action="store_false", dest="case_tiny_asset")
    ap.add_argument("--alt-bundle-case", action="store_true", default=True)
    ap.add_argument("--no-alt-bundle-case", action="store_false", dest="case_alt_bundle")
    args = ap.parse_args()
    report = asyncio.run(run_battery(args))
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    summary = {
        "wrote": str(args.out),
        "transfer_normal_ok": (report.get("install_normal") or {}).get("transfer", {}).get("ok"),
        "terminal_normal": (report.get("install_normal") or {}).get("terminal"),
        "first_xpc_ms": (report.get("install_normal") or {}).get("xpc", {}).get("first_message_ms"),
        "baseline_uninstall_success": (report.get("baseline") or {})
        .get("uninstall_primary", {})
        .get("Success"),
    }
    print(json.dumps(summary, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())