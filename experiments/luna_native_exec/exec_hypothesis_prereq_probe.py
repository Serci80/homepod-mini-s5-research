#!/usr/bin/env python3
"""
Ungeprüfte Exec-Hypothesen: Voraussetzungen messen (kein Recovery/DFU/Flash).

Zustände: widerlegt | blockiert | ungeprüft → nach diesem Lauf entscheidbar.
"""
from __future__ import annotations

import argparse
import asyncio
import json
import plistlib
import uuid
import zipfile
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.core_device.app_service import AppServiceService
from pymobiledevice3.remote.core_device.file_service import Domain, FileServiceService
from pymobiledevice3.remote.remote_service import RemoteService
from pymobiledevice3.tunneld.api import get_tunneld_devices

TUNNEL = ("127.0.0.1", 49151)
UDID_PFX = "00008006"
IPSW_DEFAULT = Path.home() / (
    "Library/Group Containers/K36BKF7T3D.group.com.apple.configurator/"
    "Library/Caches/Firmware/AudioAccessory5,1_27.2.1_24K157_Restore.ipsw"
)
SB_BIN = (
    Path(__file__).resolve().parent
    / "apple_reference_runs/ipsw_24K157_extract/24K157__AudioAccessory5,1/"
    "System/Library/CoreServices/SoundBoard.app/SoundBoard"
)


def recovery_ipsw_offline(ipsw: Path) -> dict:
    if not ipsw.is_file():
        return {"error": "ipsw_missing", "path": str(ipsw)}
    with zipfile.ZipFile(ipsw) as z:
        bm_path = next(n for n in z.namelist() if n.endswith("BuildManifest.plist"))
        bm = plistlib.loads(z.read(bm_path))
    rec = next(
        (x for x in bm.get("BuildIdentities", []) if "Recovery Customer" in (x.get("Info", {}) or {}).get("Variant", "")),
        None,
    )
    if rec is None:
        return {"error": "no_recovery_identity"}
    manifest = rec.get("Manifest", {}) or {}
    keys = sorted(manifest.keys())
    exec_hints = [k for k in keys if any(h in k.lower() for h in ("ramdisk", "kernel", "restore", "ssh", "shell", "diagnostics"))]
    return {
        "variant": rec.get("Info", {}).get("Variant"),
        "manifest_keys_count": len(keys),
        "exec_related_components": exec_hints[:40],
        "has_ramdisk": any("ramdisk" in k.lower() for k in keys),
    }


def soundboard_downloads_strings() -> dict:
    if not SB_BIN.is_file():
        return {"error": "soundboard_binary_missing"}
    import subprocess

    p = subprocess.run(["strings", "-a", str(SB_BIN)], capture_output=True, text=True, errors="replace")
    needles = ("/Downloads", "Media/Downloads", "CoreDevice", "luna", "afc", "file://")
    hits = [ln for ln in p.stdout.splitlines() if any(n.lower() in ln.lower() for n in needles)]
    return {"hit_count": len(hits), "hits": hits[:30]}


async def try_rsd_service(rsd, name: str, timeout: float = 8.0) -> dict:
    row = {"service": name}
    try:
        conn = rsd.start_remote_service(name)
        await asyncio.wait_for(conn.connect(), timeout=timeout)
        row["connect"] = "ok"
        await conn.close()
    except Exception as e:
        row["connect"] = "fail"
        row["error"] = f"{type(e).__name__}: {str(e)[:280]}"
    return row


async def monitor_temp_during_sb_write(rsd) -> dict:
    """Hypothese: dtfileserviced-Monitor zeigt Leser der TEMPORARY-Staging-Datei."""
    marker = f"luna_fsevents_{uuid.uuid4().hex[:8]}.bin"
    events: list[dict] = []

    async def watcher():
        try:
            async with FileServiceService(rsd, Domain.TEMPORARY) as fs:
                async for ev in fs.monitor(["."]):
                    events.append(
                        {
                            "type": ev.event_type,
                            "path": ev.relative_path,
                            "domain": str(ev.domain),
                        }
                    )
                    if len(events) >= 25:
                        break
        except Exception as e:
            events.append({"monitor_error": f"{type(e).__name__}: {e}"})

    watch_task = asyncio.create_task(watcher())
    await asyncio.sleep(0.5)
    try:
        async with FileServiceService(rsd, Domain.TEMPORARY) as fs:
            await fs.set_file_contents(marker, b"LUNA_FSEVENT_PROBE\n")
            real = await fs.get_real_path(marker)
        async with AppServiceService(rsd) as appsvc:
            await appsvc.launch_application(
                "com.apple.SoundBoard",
                kill_existing=True,
                environment={"LUNA_FSEVENT_MARKER": real},
            )
    except Exception as e:
        events.append({"action_error": f"{type(e).__name__}: {e}"})
    await asyncio.sleep(4)
    watch_task.cancel()
    try:
        await watch_task
    except asyncio.CancelledError:
        pass
    return {
        "marker": marker,
        "events": events,
        "verdict_hint": "offen_kurzfenster_kein_fremd_event",
        "epistemik_note": "4s ohne fremde FSEvents widerlegen keinen Dateileser",
    }


async def run_all(ipsw: Path) -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith(UDID_PFX)), None)
    if rsd is None:
        return {"error": "no_rsd"}

    report = {
        "schema": "luna.exec_hypothesis_prereq.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "hypotheses": {},
    }
    try:
        report["hypotheses"]["H_recovery_os_different_policy"] = {
            "state_before": "ungeprüft_live",
            "property_needed": "Recovery-RAMdisk mit schwächerem AMFI oder installierbarem Staging",
            "offline": recovery_ipsw_offline(ipsw),
            "live_booted": await try_rsd_service(rsd, "com.apple.RestoreRemoteServices.restoreserviced"),
            "return_strategy_prepared": {
                "usb_recovery_pid": "0x1281",
                "dfu_pid": "0x1227",
                "documented_exit": "irecovery reboot / USB disconnect; kein Full-Erase ohne Freigabe",
                "script_ref": "scripts/homepod_recovery_tools/t8006_restoreos_boot_001_attempt3.py",
            },
        }
        report["hypotheses"]["H_afc_downloads_consumer"] = {
            "state_before": "ungeprüft_exec_link",
            "property_needed": "Daemon lädt/parst Dateien aus Media/Downloads",
            "offline_strings_soundboard": soundboard_downloads_strings(),
            "prior_usb_afc": "BLOCKIERT_pull_0B (phase3); listing zeigt Upload-Namen",
        }
        report["hypotheses"]["H_temp_fsevents_consumer"] = {
            "state_before": "ungeprüft",
            "property_needed": "Nicht-Host-Prozess liest CoreDevice TEMPORARY nach Staging",
            "measurement": await monitor_temp_during_sb_write(rsd),
        }
        for svc in (
            "com.apple.internal.devicecompute.CoreDeviceProxy",
            "com.apple.webinspector.shim.remote",
            "com.apple.instruments.dtservicehub",
        ):
            key = "H_rsd_" + svc.split(".")[-1]
            report["hypotheses"][key] = await try_rsd_service(rsd, svc)

        # Zustände zuweisen
        rec_live = report["hypotheses"]["H_recovery_os_different_policy"]["live_booted"]
        if rec_live.get("connect") == "fail":
            report["hypotheses"]["H_recovery_os_different_policy"]["state_after"] = (
                "blockiert_bis_recovery_modus"
                if "recovery" in str(rec_live.get("error", "")).lower() or rec_live.get("connect") == "fail"
                else "ungeprüft"
            )
        fse = report["hypotheses"]["H_temp_fsevents_consumer"]["measurement"].get("events", [])
        foreign = [
            e
            for e in fse
            if e.get("type") in ("modified", "removed")
            or (e.get("type") == "created" and "luna_fsevents" not in str(e.get("path", "")))
        ]
        report["hypotheses"]["H_temp_fsevents_consumer"]["state_after"] = (
            "offen_kein_fremdconsumer_4s" if not foreign else "ungeprüft_event_bezug_klären"
        )
        report["hypotheses"]["H_afc_downloads_consumer"]["state_after"] = (
            "offen_keine_soundboard_download_strings"
            if report["hypotheses"]["H_afc_downloads_consumer"]["offline_strings_soundboard"].get("hit_count") == 0
            else "ungeprüft"
        )
        report["hypotheses"]["H_recovery_os_different_policy"]["state_after"] = "blockiert_bis_recovery_modus"
    finally:
        await rsd.close()
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--ipsw", type=Path, default=IPSW_DEFAULT)
    args = ap.parse_args()
    report = asyncio.run(run_all(args.ipsw))
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps({"wrote": str(args.out), "keys": list(report.get("hypotheses", {}).keys())}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())