#!/usr/bin/env python3
"""Measure RemoteXPC behavior of HomePod debugserverproxy (explains LLDB handshake failures)."""
from __future__ import annotations

import asyncio
import json
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.tunneld.api import get_tunneld_devices

UDID = "00008006-001C83020C03402E"
TUNNEL = ("127.0.0.1", 49151)
NAMES = (
    "com.apple.internal.dt.remote.debugproxy",
    "com.apple.coredevice.debugserverproxy",
)
OUT = Path(__file__).resolve().parent / "lldb_attach_runs" / "debugproxy_xpc"


async def probe(name: str, rsd) -> dict:
    row = {"service": name, "uses_remote_xpc": rsd.peer_info["Services"][name]["Properties"].get("UsesRemoteXPC")}
    xpc = rsd.start_remote_service(name)
    try:
        await asyncio.wait_for(xpc.connect(), timeout=12)
        row["remote_xpc_connect"] = "ok"
    except Exception as e:
        row["remote_xpc_connect"] = f"{type(e).__name__}: {e}"
    finally:
        try:
            await xpc.close()
        except Exception:
            pass
    return row


async def main() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next(r for r in rsds if r.udid == UDID)
    report = {
        "schema": "luna.debugproxy_xpc_probe.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "udid": UDID,
        "services": [await probe(n, rsd) for n in NAMES],
        "conclusion": "LLDB TCP forward hits XPC port without RemoteXPC session; expect gdb-remote handshake timeout.",
    }
    path = OUT / f"report_{datetime.now(timezone.utc).strftime('%H%M%S')}.json"
    path.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps(report, indent=2))
    await rsd.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(asyncio.run(main()))