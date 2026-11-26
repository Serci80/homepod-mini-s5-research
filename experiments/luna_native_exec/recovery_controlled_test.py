#!/usr/bin/env python3
"""
Kontrollierter Recovery-Test: Moduswechsel + lesende Abfragen.

Phase 1 Vorbereitung: Baseline + Rückweg-Check (ohne Recovery).
Phase 2 nur mit --i-consent-enter-recovery.
Phase 3 Exit nur mit --i-consent-exit-recovery (oder nach Phase 2 automatisch anbieten).

Ausgeschlossen: Flash, Erase, Restore, Ramdisk, getnonces, iBEC/iBSS-Upload.
"""
from __future__ import annotations

import argparse
import asyncio
import json
import subprocess
import time
import uuid
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.remote_service import RemoteService
from pymobiledevice3.services.restore_service import RestoreService
from pymobiledevice3.tunneld.api import get_tunneld_devices

TUNNEL = ("127.0.0.1", 49151)
UDID = "00008006-001C83020C03402E"
ECID_DEC = 8025344162611246  # aus devicectl 2026-11-26


def sh(cmd: list[str], timeout: float = 60) -> dict:
    p = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
    return {
        "cmd": cmd,
        "rc": p.returncode,
        "stdout_tail": (p.stdout or "")[-1200:],
        "stderr_tail": (p.stderr or "")[-600:],
    }


def usb_apple_pids() -> list[dict]:
    p = subprocess.run(
        ["system_profiler", "SPUSBDataType", "-json"],
        capture_output=True,
        text=True,
        timeout=90,
    )
    if p.returncode != 0:
        return [{"error": "system_profiler_failed"}]
    try:
        data = json.loads(p.stdout)
    except json.JSONDecodeError:
        return [{"error": "usb_json_parse"}]

    hits = []

    def walk(obj):
        if isinstance(obj, dict):
            if "_items" in obj:
                for it in obj["_items"]:
                    name = str(it.get("_name", ""))
                    vid = it.get("vendor_id", "")
                    pid = it.get("product_id", "")
                    if vid and "0x05ac" in str(vid).lower() or "homepod" in name.lower():
                        hits.append(
                            {
                                "name": name,
                                "vendor_id": vid,
                                "product_id": pid,
                                "serial": it.get("serial_num"),
                            }
                        )
                    walk(it)
            for v in obj.values():
                walk(v)
        elif isinstance(obj, list):
            for x in obj:
                walk(x)

    walk(data)
    return hits


async def rsd_service_catalog(rsd) -> dict:
    peer = getattr(rsd, "peer_info", {}) or {}
    services = peer.get("Services") or {}
    names = sorted(services.keys()) if isinstance(services, dict) else []
    interesting = [
        n
        for n in names
        if any(
            k in n.lower()
            for k in ("restore", "recovery", "install", "appservice", "debug", "fileservice", "cryptex")
        )
    ]
    return {"count": len(names), "interesting": interesting}


async def try_connect(rsd, name: str, timeout: float = 10) -> dict:
    row = {"service": name}
    try:
        conn = rsd.start_remote_service(name)
        await asyncio.wait_for(conn.connect(), timeout=timeout)
        row["ok"] = True
        await conn.close()
    except Exception as e:
        row["ok"] = False
        row["error"] = f"{type(e).__name__}: {str(e)[:240]}"
    return row


async def baseline_booted() -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith("00008006")), None)
    if rsd is None:
        return {"error": "no_rsd_tunnel"}
    snap = {
        "utc": datetime.now(timezone.utc).isoformat(),
        "phase": "baseline_booted",
        "udid": rsd.udid,
        "usb": usb_apple_pids(),
        "irecovery_q": sh(["irecovery", "-q"]),
        "rsd_catalog": await rsd_service_catalog(rsd),
        "restore_safe": {},
    }
    async with RestoreService(rsd) as rs:
        try:
            snap["restore_safe"]["getpreflightinfo"] = await rs.get_preflightinfo()
        except Exception as e:
            snap["restore_safe"]["getpreflightinfo_error"] = str(e)
    await rsd.close()
    return snap


async def enter_recovery_mode() -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith("00008006")), None)
    if rsd is None:
        return {"error": "no_rsd_before_enter"}
    row = {"utc": datetime.now(timezone.utc).isoformat(), "phase": "enter_recovery"}
    async with RestoreService(rsd) as rs:
        try:
            await rs.enter_recovery()
            row["enter"] = {"ok": True}
        except Exception as e:
            row["enter"] = {"ok": False, "error": f"{type(e).__name__}: {e}"}
    await rsd.close()
    await asyncio.sleep(8)
    row["usb_after"] = usb_apple_pids()
    row["irecovery_q"] = sh(["irecovery", "-q"])
    row["irecovery_m"] = sh(["irecovery", "-m"])
    return row


async def observe_recovery_readonly(wait_s: float = 15) -> dict:
    """Nach Moduswechsel: USB + irecovery, kein TSS/Restore."""
    await asyncio.sleep(wait_s)
    obs = {
        "utc": datetime.now(timezone.utc).isoformat(),
        "phase": "observe_recovery",
        "usb": usb_apple_pids(),
        "irecovery_q": sh(["irecovery", "-q"]),
        "irecovery_n_query_only": sh(["irecovery", "-i", str(ECID_DEC), "-q"]),
    }
    pid1281 = any("0x1281" in str(u.get("product_id", "")) for u in obs["usb"])
    obs["has_usb_recovery_pid_1281"] = pid1281
    obs["tunnel_probe"] = {}
    try:
        rsds = await get_tunneld_devices(TUNNEL)
        obs["tunnel_probe"]["rsd_count"] = len(rsds)
        obs["tunnel_probe"]["homepod_udid_visible"] = any(r.udid.startswith("00008006") for r in rsds)
    except Exception as e:
        obs["tunnel_probe"]["error"] = str(e)
    return obs


def exit_recovery_to_normal() -> dict:
    """Rückweg laut pymobiledevice3/irecovery — kein Restore."""
    steps = []
    steps.append(sh(["irecovery", "-i", str(ECID_DEC), "-n"], timeout=120))
    time.sleep(20)
    steps.append({"wait_s": 20, "usb": usb_apple_pids()})
    steps.append(sh(["irecovery", "-q"]))
    return {"utc": datetime.now(timezone.utc).isoformat(), "phase": "exit_recovery", "steps": steps}


async def post_exit_normal(wait_s: float = 45) -> dict:
    deadline = time.time() + wait_s
    tunnel_ok = False
    while time.time() < deadline:
        try:
            rsds = await get_tunneld_devices(TUNNEL)
            if any(r.udid.startswith("00008006") for r in rsds):
                tunnel_ok = True
                for r in rsds:
                    if r.udid.startswith("00008006"):
                        await r.close()
                break
        except Exception:
            pass
        await asyncio.sleep(5)
    return {
        "utc": datetime.now(timezone.utc).isoformat(),
        "phase": "post_exit_normal",
        "tunnel_back_within_s": wait_s,
        "tunnel_ok": tunnel_ok,
        "usb": usb_apple_pids(),
        "irecovery_q": sh(["irecovery", "-q"]),
    }


async def main_async(args: argparse.Namespace) -> dict:
    run_id = uuid.uuid4().hex[:8]
    report = {
        "schema": "luna.recovery_controlled_test.v1",
        "run_id": run_id,
        "udid": UDID,
        "ecid_dec": ECID_DEC,
        "excluded": ["flash", "erase", "restore", "ramdisk_upload", "getnonces", "ibec", "ibss", "bootx"],
        "consent_enter": args.i_consent_enter_recovery,
        "consent_exit": args.i_consent_exit_recovery,
        "phases": {},
    }
    report["phases"]["prepare_baseline"] = await baseline_booted()
    report["return_path_verified_offline"] = {
        "primary": "irecovery -i <ecid> -n",
        "alt_doc": "pymobiledevice3/cli/restore.py leave Recovery (irecv.reboot)",
        "manual": "USB-Trennung + Netzteil (Nutzer)",
        "verify_normal": "tunneld RSD für UDID + devicectl bootState=booted",
        "note_irecovery_booted": "irecovery -q im Normalbetrieb erwartbar FAIL (heute gemessen)",
    }
    if args.i_consent_enter_recovery:
        report["phases"]["enter"] = await enter_recovery_mode()
        report["phases"]["observe"] = await observe_recovery_readonly(args.observe_s)
        if args.i_consent_exit_recovery:
            report["phases"]["exit"] = exit_recovery_to_normal()
            report["phases"]["post_exit"] = await post_exit_normal(args.wait_tunnel_s)
    else:
        report["awaiting"] = "Nutzer-Freigabe: --i-consent-enter-recovery"
    return report


def main() -> int:
    ap = argparse.ArgumentParser(description="Recovery-Test (Vorbereitung standard)")
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--observe-s", type=float, default=12)
    ap.add_argument("--wait-tunnel-s", type=float, default=90)
    ap.add_argument(
        "--i-consent-enter-recovery",
        action="store_true",
        help="Gesonderte Freigabe für RestoreService.enter_recovery()",
    )
    ap.add_argument(
        "--i-consent-exit-recovery",
        action="store_true",
        help="irecovery -n nach Beobachtung",
    )
    args = ap.parse_args()
    report = asyncio.run(main_async(args))
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(
        json.dumps(
            {
                "wrote": str(args.out),
                "prepare_only": not args.i_consent_enter_recovery,
                "baseline_tunnel": "error" not in report["phases"]["prepare_baseline"],
            },
            indent=2,
        )
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())