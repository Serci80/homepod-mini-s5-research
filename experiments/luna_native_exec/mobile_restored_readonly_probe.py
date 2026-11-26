#!/usr/bin/env python3
"""USB ``com.apple.mobile.restored`` (0x12AC) — QueryType/QueryValue ohne StartRestore."""
from __future__ import annotations

import argparse
import asyncio
import json
import os
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.exceptions import NoDeviceConnectedError, PyMobileDevice3Exception
from pymobiledevice3.lockdown import DEFAULT_LABEL
from pymobiledevice3.restore.restore_options import SUPPORTED_DATA_TYPES, SUPPORTED_MESSAGE_TYPES
from pymobiledevice3.service_connection import ServiceConnection
from pymobiledevice3.usbmux import select_devices_by_connection_type

ECID = int(os.environ.get("HOMEPOD_ECID", "0x001c83020c03402e"), 0)
PORT = 62078
TIMEOUT_S = 12.0

QUERY_KEYS = [
    None,
    "HardwareInfo",
    "SavedDebugInfo",
    "BuildVersion",
    "ProductType",
    "ProductVersion",
    "HardwareModel",
    "UniqueChipID",
    "ApParameters",
    "PreflightInfo",
    "FirmwarePreflightInfo",
    "SupportedDevices",
    "AllowUntetheredRestore",
    "SupportsBootedOSUSB",
    "RequiresNonceInSemiRestore",
    "Nonce",
    "IMG4Support",
]


async def _query_value(service: ServiceConnection, key: str | None) -> dict:
    req: dict = {"Request": "QueryValue", "Label": DEFAULT_LABEL}
    if key:
        req["QueryKey"] = key
    return await asyncio.wait_for(service.send_recv_plist(req), timeout=TIMEOUT_S)


async def connect_restored(ecid: int) -> tuple[ServiceConnection, dict]:
    for mux in await select_devices_by_connection_type("USB"):
        if mux.ecid is not None and mux.ecid != ecid:
            continue
        service = await asyncio.wait_for(
            ServiceConnection.create_using_usbmux(mux.serial, PORT, connection_type=mux.connection_type),
            timeout=TIMEOUT_S,
        )
        qt = await asyncio.wait_for(service.send_recv_plist({"Request": "QueryType"}), timeout=TIMEOUT_S)
        if qt.get("Type") != "com.apple.mobile.restored":
            await service.close()
            continue
        hi = await _query_value(service, "HardwareInfo")
        hw = hi.get("HardwareInfo") or {}
        chip = hw.get("UniqueChipID", 0) & 0xFFFFFFFFFFFFFFFF
        if chip != ecid:
            await service.close()
            continue
        meta = {"query_type": qt, "udid": mux.serial, "hardware_info": hw}
        return service, meta
    raise NoDeviceConnectedError()


async def probe(ecid: int) -> dict:
    report: dict = {
        "schema": "luna.mobile_restored_readonly.v2",
        "utc": datetime.now(timezone.utc).isoformat(),
        "start_restore_called": False,
        "ecid": ecid,
        "host_capability_catalog": {
            "SUPPORTED_DATA_TYPES_true": sorted(k for k, v in SUPPORTED_DATA_TYPES.items() if v),
            "SUPPORTED_MESSAGE_TYPES_true": sorted(k for k, v in SUPPORTED_MESSAGE_TYPES.items() if v),
        },
    }
    _, meta = await connect_restored(ecid)
    report.update(meta)
    report["protocol_version"] = meta["query_type"].get("RestoreProtocolVersion")
    report["query_values"] = {}
    report["note"] = "One fresh USB session per QueryKey (restored drops follow-up on same socket)."
    for key in QUERY_KEYS:
        label = key or "__all__"
        try:
            service, _ = await connect_restored(ecid)
            try:
                report["query_values"][label] = await _query_value(service, key)
            finally:
                await service.close()
        except asyncio.TimeoutError:
            report["query_values"][label] = {"error": "timeout"}
        except PyMobileDevice3Exception as e:
            report["query_values"][label] = {"error": str(e)}
        except Exception as e:
            report["query_values"][label] = {"error": f"{type(e).__name__}: {e}"}
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--ecid", type=lambda x: int(x, 0), default=ECID)
    args = ap.parse_args()
    try:
        report = asyncio.run(probe(args.ecid))
    except NoDeviceConnectedError as e:
        report = {"error": "no_restored_device", "detail": str(e), "hint": "need USB 0x12AC"}
        args.out.write_text(json.dumps(report, indent=2), encoding="utf-8")
        print(json.dumps(report))
        return 1
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    interesting = {
        "protocol": report.get("protocol_version"),
        "keys_ok": [k for k, v in report.get("query_values", {}).items() if "error" not in str(v)],
        "ap_in_hardware": "ApParameters" in str(report.get("hardware_info")),
    }
    print(json.dumps({"wrote": str(args.out), **interesting}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())