#!/usr/bin/env python3
"""
Recovery: Apple-signierte RestoreRamDisk hochladen + iBoot `ramdisk` — **ohne** bootx/RestoreOS.

Rückweg: irecovery -n. Kein Erase (kein boot-args nand-reformat).
"""
from __future__ import annotations

import argparse
import asyncio
import json
import os
import subprocess
import time
from datetime import datetime, timezone
from pathlib import Path

from ipsw_parser.ipsw import IPSW
from pymobiledevice3.irecv import IRecv
from pymobiledevice3.restore.base_restore import Behavior
from pymobiledevice3.restore.device import Device
from pymobiledevice3.restore.recovery import Recovery
from pymobiledevice3.services.restore_service import RestoreService
from pymobiledevice3.tunneld.api import get_tunneld_devices

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_IPSW = Path(
    "/Users/serci/Library/Group Containers/K36BKF7T3D.group.com.apple.configurator/"
    "Library/Caches/Firmware/AudioAccessory5,1_27.2.1_24K157_Restore.ipsw"
)
ECID = int(os.environ.get("HOMEPOD_ECID", "0x001c83020c03402e"), 0)
UDID_PFX = "00008006"
TUNNEL = ("127.0.0.1", 49151)


def sh(cmd: list[str], timeout: float = 90) -> dict:
    p = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
    return {"cmd": cmd, "rc": p.returncode, "stderr_tail": (p.stderr or "")[-300:]}


async def ensure_recovery(enter_if_booted: bool) -> dict:
    row: dict = {}
    try:
        irecv = IRecv(ecid=ECID, timeout=8)
        row["already_recovery"] = True
        row["mode"] = str(irecv.mode)
        return row
    except Exception:
        row["already_recovery"] = False
    if not enter_if_booted:
        return {"error": "not_in_recovery_and_no_enter"}
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith(UDID_PFX)), None)
    if rsd is None:
        return {"error": "no_rsd_for_enter"}
    async with RestoreService(rsd) as rs:
        await rs.enter_recovery()
    await rsd.close()
    await asyncio.sleep(10)
    row["enter_recovery"] = "ok"
    row["irecovery_q"] = sh(["irecovery", "-q"])
    return row


async def ramdisk_window(ipsw_path: Path, behavior: Behavior) -> dict:
    irecv = IRecv(ecid=ECID, timeout=20)
    pre = {
        "mode": str(irecv.mode),
        "ramdisk_size": (irecv.getenv("ramdisk-size") or b"").decode(errors="replace"),
        "build_version": (irecv.getenv("build-version") or b"").split(b"\x00")[0].decode(errors="replace"),
    }
    ipsw = IPSW.create_from_path(str(ipsw_path))
    device = Device(irecv=irecv)
    recovery = Recovery(ipsw, device, behavior=behavior)
    await recovery.fetch_tss_record()
    await recovery.send_component("RestoreRamDisk")
    ramdisk_err = None
    try:
        irecv.send_command("ramdisk")
    except Exception as e:
        ramdisk_err = f"{type(e).__name__}: {e}"
    rdelay = irecv.getenv("ramdisk-delay")
    wait_s = 35.0
    if rdelay:
        try:
            wait_s = max(35.0, int(rdelay) / 1000.0 + 15.0)
        except (TypeError, ValueError):
            pass
    await asyncio.sleep(wait_s)
    post = sh(["irecovery", "-q"])
    return {
        "pre": pre,
        "behavior": str(behavior),
        "component": "RestoreRamDisk",
        "iboot_command": "ramdisk",
        "ramdisk_command_error": ramdisk_err,
        "ramdisk_stall_expected_on_homepod": ramdisk_err is not None,
        "settle_s": wait_s,
        "post_irecovery_q": post,
        "stop_before": "RestoreKernelCache+bootx",
        "evidence_ref": "t8006_restoreos_boot_001_attempt3 send_ramdisk_homepod",
    }


async def main_async(args: argparse.Namespace) -> dict:
    stamp = datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
    out = args.out or (ROOT / "experiments/luna_native_exec/first_code_runs" / f"ramdisk_window_{stamp}")
    out.mkdir(parents=True, exist_ok=True)
    report = {
        "schema": "luna.iboot_ramdisk_window.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "ecid": ECID,
        "device_erase_performed": False,
        "restoreos_bootx": False,
        "phases": {},
    }
    report["phases"]["ensure"] = await ensure_recovery(args.i_consent_enter_recovery)
    if report["phases"]["ensure"].get("error"):
        return report
    try:
        report["phases"]["window"] = await ramdisk_window(args.ipsw, Behavior.Update)
    except Exception as e:
        report["phases"]["window"] = {"fatal": f"{type(e).__name__}: {e}"}
    if args.i_consent_exit:
        report["phases"]["exit"] = sh(["irecovery", "-i", str(ECID), "-n"])
        time.sleep(25)
        try:
            rsds = await get_tunneld_devices(TUNNEL)
            report["phases"]["tunnel_after_exit"] = any(r.udid.startswith(UDID_PFX) for r in rsds)
            for r in rsds:
                if r.udid.startswith(UDID_PFX):
                    await r.close()
        except Exception as e:
            report["phases"]["tunnel_after_exit"] = str(e)
    out.joinpath("report.json").write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    report["wrote"] = str(out / "report.json")
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path)
    ap.add_argument("--ipsw", type=Path, default=DEFAULT_IPSW)
    ap.add_argument("--i-consent-enter-recovery", action="store_true")
    ap.add_argument("--i-consent-exit", action="store_true", default=True)
    args = ap.parse_args()
    if not args.i_consent_enter_recovery:
        print(json.dumps({"error": "need --i-consent-enter-recovery"}))
        return 2
    report = asyncio.run(main_async(args))
    print(json.dumps({k: report.get(k) for k in ("wrote", "phases")}, indent=2, default=str)[:4000])
    return 0 if "window" in report.get("phases", {}) else 1


if __name__ == "__main__":
    raise SystemExit(main())