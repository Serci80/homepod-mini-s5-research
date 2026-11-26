#!/usr/bin/env python3
"""Read-only restoreserviced on booted OS (no enter_recovery)."""
from __future__ import annotations

import argparse
import asyncio
import json
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.services.restore_service import RestoreService
from pymobiledevice3.tunneld.api import get_tunneld_devices


async def main_async() -> dict:
    rsd = (await get_tunneld_devices(("127.0.0.1", 49151)))[0]
    report = {
        "schema": "luna.restore_serviced_safe_probe.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "mode": "booted_os",
        "explicitly_not_called": ["enter_recovery", "getnonces", "reboot"],
    }
    try:
        async with RestoreService(rsd) as rs:
            try:
                pf = await rs.get_preflightinfo()
                report["getpreflightinfo"] = {"ok": True, "keys": sorted((pf.get("preflightinfo") or pf).keys())}
            except Exception as e:
                report["getpreflightinfo"] = {"ok": False, "error": f"{type(e).__name__}: {e}"}
            try:
                ap = await rs.get_app_parameters()
                report["getappparameters"] = {"ok": True, "response_keys": sorted(ap.keys())}
            except Exception as e:
                report["getappparameters"] = {"ok": False, "error": f"{type(e).__name__}: {e}"}
    finally:
        await rsd.close()
    report["recovery_hypothesis"] = {
        "needed_property": "Recovery-RAMdisk aktiv + andere Policy",
        "state": "blockiert_bis_enter_recovery_mit_freigabe",
        "booted_preflight_ok": report.get("getpreflightinfo", {}).get("ok"),
    }
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    report = asyncio.run(main_async())
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps({"wrote": str(args.out), "preflight": report.get("getpreflightinfo", {}).get("ok")}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())