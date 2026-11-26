#!/usr/bin/env python3
"""
StartRestore senden, eingehende restored-Plists bis Timeout sammeln — **keine** DataRequest-Antworten.

Nur in RestoreOS (0x12AC). Kann Restore-State auf dem Gerät vorbereiten; kein Host-Flash gestartet.
"""
from __future__ import annotations

import argparse
import asyncio
import json
import os
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.exceptions import NoDeviceConnectedError
from pymobiledevice3.restore.restore_options import RestoreOptions
from pymobiledevice3.restore.restored_client import RestoredClient

ECID = int(os.environ.get("HOMEPOD_ECID", "0x001c83020c03402e"), 0)


async def peek(ecid: int, rounds: int, wait_s: float) -> dict:
    client = await RestoredClient.create(ecid)
    opts = RestoreOptions()
    await client.start_restore(opts)
    received: list[dict] = []
    for _ in range(rounds):
        try:
            msg = await asyncio.wait_for(client.recv(), timeout=wait_s)
            received.append(msg)
            kind = msg.get("MessageType") or msg.get("Request")
            if kind in ("DataRequestMsg", "AsyncDataRequestMsg"):
                received[-1]["_host_response"] = "none_by_design"
                break
        except asyncio.TimeoutError:
            break
    await client.service.close()
    return {
        "schema": "luna.restored_start_peek.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "ecid": ecid,
        "protocol_version": client.version,
        "hardware_info": client.hardware_info,
        "messages_received": received,
        "start_restore_sent": True,
        "data_supplied": False,
    }


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--ecid", type=lambda x: int(x, 0), default=ECID)
    ap.add_argument("--rounds", type=int, default=25)
    ap.add_argument("--wait-s", type=float, default=2.0)
    args = ap.parse_args()
    try:
        report = asyncio.run(peek(args.ecid, args.rounds, args.wait_s))
    except NoDeviceConnectedError as e:
        report = {"error": str(e)}
        args.out.write_text(json.dumps(report, indent=2), encoding="utf-8")
        return 1
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps({"wrote": str(args.out), "n": len(report.get("messages_received", []))}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())