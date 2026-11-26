#!/usr/bin/env python3
"""
mobile.restored DataRequest-Kette kartieren — minimal antworten, vor Flash/ASR stoppen.
"""
from __future__ import annotations

import argparse
import asyncio
import json
import os
import time
from datetime import datetime, timezone
from pathlib import Path

from ipsw_parser.ipsw import IPSW
from pymobiledevice3.exceptions import NoDeviceConnectedError, PyMobileDevice3Exception
from pymobiledevice3.restore.restore_options import RestoreOptions
from pymobiledevice3.lockdown import DEFAULT_LABEL
from pymobiledevice3.service_connection import ServiceConnection
from pymobiledevice3.usbmux import select_devices_by_connection_type


from pymobiledevice3.restore.restored_client import RestoredClient

ECID = int(os.environ.get("HOMEPOD_ECID", "0x001c83020c03402e"), 0)
DEFAULT_TICKET = Path(
    "/Users/serci/homepod-mini-s5-research/experiments/luna_native_exec/"
    "first_code_runs/restored_probe_20261126_150209/restore_boot/ApImg4Ticket.der"
)
DEFAULT_IPSW = Path(
    "/Users/serci/Library/Group Containers/K36BKF7T3D.group.com.apple.configurator/"
    "Library/Caches/Firmware/AudioAccessory5,1_27.2.1_24K157_Restore.ipsw"
)

STOP_TYPES = frozenset(
    {
        "SystemImageData",
        "RecoveryOSASRImage",
        "RecoveryOSImage",
        "PersonalizedData",
        "NORData",
        "BasebandData",
        "KernelCache",
        "FileData",
    }
)
PREFLIGHT_TYPES = frozenset({"FirmwareUpdaterPreflight", "DeviceRestoreInfoPreflight"})


def pick_erase_identity(ipsw: IPSW) -> dict:
    for bi in ipsw.build_manifest.build_identities:
        if bi.get("Info", {}).get("RestoreBehavior") == "Erase":
            return dict(bi)
    return dict(ipsw.build_manifest.build_identities[0])


class MinimalRestored:
    def __init__(self, service: ServiceConnection, version: str, udid: str):
        self.service = service
        self.version = version
        self.udid = udid

    async def start_restore(self, opts: RestoreOptions) -> None:
        await self.service.send_plist(
            {
                "Request": "StartRestore",
                "Label": DEFAULT_LABEL,
                "RestoreProtocolVersion": self.version,
                "RestoreOptions": opts.to_dict(),
            }
        )

    async def recv(self) -> dict:
        return await self.service.recv_plist()

    async def send(self, message: dict) -> None:
        await self.service.send_plist(message)


async def service_for_request(client: MinimalRestored, message: dict) -> ServiceConnection:
    port = message.get("DataPort")
    if port is None:
        return client.service
    return await ServiceConnection.create_using_usbmux(client.udid, port, connection_type="USB")


async def respond(
    client: MinimalRestored,
    message: dict,
    ticket: bytes,
    build_identity: dict,
    allow_destructive: bool,
) -> str:
    dtype = message.get("DataType", "")
    if dtype == "RootTicket":
        svc = await service_for_request(client, message)
        await svc.send_plist({"RootTicketData": ticket})
        if svc is not client.service:
            await svc.close()
        return "answered_root_ticket"
    if dtype == "HostSystemTime":
        await client.send({"SetHostTimeOnDevice": time.time()})
        return "answered_host_time"
    if dtype in PREFLIGHT_TYPES:
        svc = await service_for_request(client, message)
        await svc.send_plist({})
        if svc is not client.service:
            await svc.close()
        return "answered_preflight_empty"
    if dtype == "BuildIdentityDict":
        svc = await service_for_request(client, message)
        variant = (message.get("Arguments") or {}).get("Variant", "Erase")
        await svc.send_plist({"BuildIdentityDict": dict(build_identity), "Variant": variant})
        if svc is not client.service:
            await svc.close()
        return "answered_build_identity"
    if dtype == "ReceiptManifest":
        await client.send({"ReceiptManifest": build_identity.get("Manifest", {})})
        return "answered_receipt_manifest"
    if dtype in STOP_TYPES and not allow_destructive:
        return "stop_before_destructive"
    if dtype in STOP_TYPES:
        return "destructive_not_implemented"
    return "unhandled"


async def run_mapper(
    ecid: int,
    ticket_path: Path,
    ipsw_path: Path,
    max_messages: int,
    wait_s: float,
    allow_destructive: bool,
) -> dict:
    ticket = ticket_path.read_bytes()
    ipsw = IPSW.create_from_path(str(ipsw_path))
    build_identity = pick_erase_identity(ipsw)
    restored = await RestoredClient.create(ecid)
    client = MinimalRestored(restored.service, restored.version, restored.udid)
    await client.start_restore(RestoreOptions())
    timeline: list[dict] = []
    stop_reason: str | None = None
    for _ in range(max_messages):
        try:
            msg = await asyncio.wait_for(client.recv(), timeout=wait_s)
        except asyncio.TimeoutError:
            timeline.append({"event": "timeout"})
            break
        entry = {"raw_keys": sorted(msg.keys()) if isinstance(msg, dict) else []}
        msg_type = msg.get("MsgType") or msg.get("Request")
        entry["MsgType"] = msg_type
        if msg_type == "RestoreAttestation":
            await client.send({"RestoreShouldAttest": False})
            entry["host_action"] = "attest_false"
        elif msg_type == "RestoreProtocol":
            entry["host_action"] = "observe_mux"
        if msg_type in ("DataRequestMsg", "AsyncDataRequestMsg") or msg.get("DataType"):
            dtype = msg.get("DataType", "?")
            entry["DataType"] = dtype
            entry["Arguments"] = msg.get("Arguments")
            action = await respond(client, msg, ticket, build_identity, allow_destructive)
            entry["host_action"] = action
            if action == "stop_before_destructive":
                stop_reason = dtype
                timeline.append(entry)
                break
            if action in ("unhandled", "destructive_not_implemented"):
                entry["host_action"] = action
                if dtype in STOP_TYPES:
                    stop_reason = dtype
                    timeline.append(entry)
                    break
        if msg_type == "StatusMsg":
            entry["Status"] = msg.get("Status")
            entry["ErrorCode"] = msg.get("ErrorCode")
        timeline.append(entry)
        if msg_type == "StatusMsg" and msg.get("ErrorCode", 0) != 0:
            stop_reason = f"status_error_{msg.get('ErrorCode')}"
            break
    await client.service.close()
    return {
        "schema": "luna.restored_data_request_mapper.v2",
        "allow_destructive": allow_destructive,
        "utc": datetime.now(timezone.utc).isoformat(),
        "ecid": ecid,
        "hardware_info": restored.hardware_info,
        "ticket_bytes": len(ticket),
        "ticket_path": str(ticket_path),
        "build_variant": build_identity.get("Info", {}).get("Variant"),
        "stop_reason": stop_reason,
        "timeline": timeline,
        "data_types_seen": sorted({e.get("DataType") for e in timeline if e.get("DataType")}),
    }


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--ecid", type=lambda x: int(x, 0), default=ECID)
    ap.add_argument("--ticket", type=Path, default=DEFAULT_TICKET)
    ap.add_argument("--ipsw", type=Path, default=DEFAULT_IPSW)
    ap.add_argument("--max-messages", type=int, default=250)
    ap.add_argument("--wait-s", type=float, default=8.0)
    ap.add_argument(
        "--allow-destructive-types",
        action="store_true",
        help="Nicht bei STOP_TYPES abbrechen (liefert trotzdem keine ASR/FS-Antwort)",
    )
    args = ap.parse_args()
    try:
        report = asyncio.run(
            run_mapper(
                args.ecid,
                args.ticket,
                args.ipsw,
                args.max_messages,
                args.wait_s,
                args.allow_destructive_types,
            )
        )
    except (NoDeviceConnectedError, PyMobileDevice3Exception) as e:
        report = {"error": f"{type(e).__name__}: {e}"}
        args.out.write_text(json.dumps(report, indent=2), encoding="utf-8")
        return 1
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(
        json.dumps(
            {
                "wrote": str(args.out),
                "types": report.get("data_types_seen"),
                "stop": report.get("stop_reason"),
            },
            indent=2,
        )
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())