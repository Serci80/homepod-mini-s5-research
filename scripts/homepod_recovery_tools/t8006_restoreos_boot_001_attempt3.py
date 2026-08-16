#!/usr/bin/env python3
"""
T8006_RESTOREOS_BOOT_001 attempt3 — stock pymobiledevice3 enter_restore.

1) Refresh iBEC (clean slate after partial attempt2 ramdisk)
2) enter_restore() official path
3) USB watch via subprocess (no shared libusb) starting just before bootx
4) STOP on 0x12AC — no ASR/Ramrod
"""
from __future__ import annotations

import asyncio
import hashlib
import json
import logging
import subprocess
import sys
import time
from datetime import datetime, timezone
from pathlib import Path

import usb.core
from ipsw_parser.ipsw import IPSW
from usb.core import USBError

from pymobiledevice3.irecv import IRecv
from pymobiledevice3.restore.base_restore import Behavior
from pymobiledevice3.restore.device import Device
from pymobiledevice3.restore.recovery import Recovery

OUT = Path("/Users/<USER>/Desktop/HomePod_Recovery_Research/artifacts/t8006_restoreos_boot_001")
IPSW_PATH = Path(
    "/Users/<USER>/Library/iTunes/HomePod Software Updates/"
    "AudioAccessory5,1_26.6_23L773_Restore.ipsw"
)
ECID = int(__import__("os").environ.get("HOMEPOD_ECID", "0"), 0)  # set HOMEPOD_ECID=<YOUR_ECID>
APPLE_VID = 0x05AC
TARGET_PID = 0x12AC
WATCH_SCRIPT = Path("/Users/<USER>/Desktop/HomePod_Recovery_Research/tools/_usb_pid_watch_worker.py")

logging.basicConfig(level=logging.INFO, format="%(asctime)s %(levelname)s %(message)s")
log = logging.getLogger("restoreos_boot3")


def utc_now() -> str:
    return datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%S.%fZ")


def scan_apple_pids():
    out = []
    for d in usb.core.find(find_all=True, idVendor=APPLE_VID) or []:
        out.append({"idProduct": int(d.idProduct), "idProduct_hex": f"0x{int(d.idProduct):04x}"})
    return out


def capture_descriptors(pid: int, prefix: str) -> dict:
    meta = {"pid": f"0x{pid:04x}", "prefix": prefix, "utc": utc_now()}
    d = usb.core.find(idVendor=APPLE_VID, idProduct=pid)
    if d is None:
        meta["error"] = "device not found"
        return meta
    try:
        meta["product"] = d.product
        meta["serial_number"] = d.serial_number
    except Exception as e:
        meta["string_err"] = str(e)
    try:
        raw = bytes(d.ctrl_transfer(0x80, 6, 0x0100, 0, 18, 2000))
        (OUT / f"{prefix}_device_descriptor.bin").write_bytes(raw)
        meta["device_descriptor_hex"] = raw.hex()
        lang = bytes(d.ctrl_transfer(0x80, 6, 0x0300, 0, 4, 2000))
        langid = lang[2] | (lang[3] << 8)
        for idx_name, idx in (("iManufacturer", raw[14]), ("iProduct", raw[15]), ("iSerialNumber", raw[16])):
            if not idx:
                continue
            probe = bytes(d.ctrl_transfer(0x80, 6, 0x0300 | idx, langid, 2, 2000))
            s = bytes(d.ctrl_transfer(0x80, 6, 0x0300 | idx, langid, probe[0], 2000))
            text = "".join(chr(s[i]) for i in range(2, len(s), 2) if i + 1 < len(s) and s[i + 1] == 0)
            meta[idx_name] = text
            (OUT / f"{prefix}_string_{idx_name}.txt").write_text(text + "\n")
        cfg0 = bytes(d.ctrl_transfer(0x80, 6, 0x0200, 0, 9, 2000))
        wTotal = cfg0[2] | (cfg0[3] << 8)
        cfg = bytes(d.ctrl_transfer(0x80, 6, 0x0200, 0, wTotal, 2000))
        (OUT / f"{prefix}_config_descriptor.bin").write_bytes(cfg)
        meta["config_len"] = len(cfg)
    except Exception as e:
        meta["descriptor_err"] = str(e)
    return meta


def ensure_watch_worker():
    WATCH_SCRIPT.write_text(
        '''#!/usr/bin/env python3
import json, time, sys
from datetime import datetime, timezone
try:
    import usb.core
except Exception as e:
    print(json.dumps({"error": str(e)}))
    sys.exit(2)

out_path = sys.argv[1]
target = int(sys.argv[2], 0)
timeout_s = float(sys.argv[3])
events = []
t0 = time.perf_counter()
last = None
hit = None
while time.perf_counter() - t0 < timeout_s:
    try:
        pids = sorted(int(d.idProduct) for d in usb.core.find(find_all=True, idVendor=0x05AC) or [])
    except Exception as e:
        pids = [f"err:{e}"]
    if pids != last:
        ev = {
            "t_mono": time.perf_counter() - t0,
            "utc": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%S.%fZ"),
            "apple_pids": [f"0x{p:04x}" if isinstance(p, int) else p for p in pids],
        }
        events.append(ev)
        last = pids
        if target in [p for p in pids if isinstance(p, int)]:
            hit = ev
            break
    time.sleep(0.05)
open(out_path, "w").write(json.dumps({"events": events, "hit": hit}, indent=2) + "\\n")
sys.exit(0 if hit else 4)
'''
    )


async def amain() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    ensure_watch_worker()
    timeline = []

    irecv = IRecv(ecid=ECID, timeout=15)
    pre = {
        "utc": utc_now(),
        "mode": str(irecv.mode),
        "device_info": dict(irecv._device_info),
        "ap_nonce": irecv.ap_nonce.hex() if irecv.ap_nonce else None,
        "sep_nonce": irecv.sep_nonce.hex() if irecv.sep_nonce else None,
        "usb_apple": scan_apple_pids(),
        "attempt": 3,
        "strategy": "refresh_iBEC_then_stock_enter_restore",
    }
    try:
        bv = irecv.getenv("build-version")
        pre["build-version"] = bytes(bv).split(b"\x00", 1)[0].decode() if bv else None
    except Exception as e:
        pre["build-version_err"] = str(e)
    (OUT / "preflight.json").write_text(json.dumps(pre, indent=2) + "\n")
    if not irecv.mode.is_recovery or not any(x["idProduct"] == 0x1281 for x in pre["usb_apple"]):
        log.error("preflight failed: %s", pre)
        return 2

    ipsw = IPSW.create_from_path(str(IPSW_PATH))
    device = Device(irecv=irecv)
    recovery = Recovery(ipsw, device, behavior=Behavior.Erase)

    logo_note = {
        "RestoreLogo_present": recovery.build_identity.has_component("RestoreLogo"),
        "action": "document_only_skip_send",
    }
    (OUT / "restore_logo_note.json").write_text(json.dumps(logo_note, indent=2) + "\n")

    manifest = recovery.build_identity["Manifest"]
    loaded = [
        k
        for k, n in manifest.items()
        if n["Info"].get("IsLoadedByiBoot") and not n["Info"].get("IsLoadedByiBootStage1")
    ]
    identity = {
        "ipsw": str(IPSW_PATH),
        "ProductVersion": ipsw.build_manifest.product_version,
        "ProductBuildVersion": ipsw.build_manifest.product_build_version,
        "RestoreBehavior": recovery.build_identity["Info"].get("RestoreBehavior"),
        "Variant": recovery.build_identity["Info"].get("Variant"),
        "IsLoadedByiBoot": loaded,
        "RestoreLogo": logo_note,
        "paths": {
            k: manifest[k]["Info"].get("Path")
            for k in (
                "RestoreRamDisk",
                "RestoreDeviceTree",
                "RestoreKernelCache",
                "RestoreSEP",
                "RestoreTrustCache",
                "iBEC",
            )
            if k in manifest
        },
    }
    (OUT / "build_identity.json").write_text(json.dumps(identity, indent=2) + "\n")

    log.info("Fetching TSS...")
    tss = await recovery.fetch_tss_record()
    ticket = tss.get("ApImg4Ticket")
    tss_meta = {
        "ApImg4Ticket_len": len(ticket) if ticket else 0,
        "nonce_ap": pre["ap_nonce"],
        "nonce_sep": pre["sep_nonce"],
    }
    (OUT / "tss_meta.json").write_text(json.dumps(tss_meta, indent=2) + "\n")
    if ticket:
        (OUT / "ApImg4Ticket.der").write_bytes(ticket)

    # --- Refresh iBEC for clean slate ---
    log.info("Refreshing iBEC for clean slate...")
    ibec = await recovery.get_personalized_data("iBEC", tss=recovery.tss)
    (OUT / "iBEC.b520.personalized.img4").write_bytes(ibec)
    (OUT / "iBEC.personalized.sha256").write_text(hashlib.sha256(ibec).hexdigest() + f"\nlen={len(ibec)}\n")
    timeline.append({"utc": utc_now(), "event": "ibec_refresh_upload", "len": len(ibec)})
    device.irecv.send_buffer(ibec)
    try:
        device.irecv.send_command("go", b_request=1)
    except Exception as e:
        timeline.append({"utc": utc_now(), "event": "ibec_go_exc", "error": str(e)})
        log.warning("iBEC go: %s", e)

    log.info("Waiting for iBEC reenum...")
    await asyncio.sleep(3)
    await recovery.reconnect_irecv(is_recovery=True)
    bv = recovery.device.irecv.getenv("build-version")
    bv_s = bytes(bv).split(b"\x00", 1)[0].decode() if bv else None
    timeline.append({"utc": utc_now(), "event": "ibec_reconnected", "build-version": bv_s})
    log.info("iBEC build-version=%s", bv_s)

    # Component size census (personalized) before enter_restore
    component_sizes = []
    for name in loaded + ["RestoreRamDisk", "RestoreDeviceTree", "RestoreSEP", "RestoreKernelCache"]:
        if name not in manifest:
            continue
        data = await recovery.get_personalized_data(name, tss=recovery.tss)
        h = hashlib.sha256(data).hexdigest()
        component_sizes.append({"name": name, "len": len(data), "sha256": h})
        if len(data) < 40_000_000:
            (OUT / f"{name.replace(',', '_')}.personalized.img4").write_bytes(data)
        else:
            (OUT / f"{name.replace(',', '_')}.personalized.sha256").write_text(f"{h}\nlen={len(data)}\n")
    (OUT / "component_stats.json").write_text(json.dumps(component_sizes, indent=2) + "\n")

    # Patch send_kernelcache to start external USB watch immediately before bootx
    watch_out = OUT / "usb_watch.json"
    orig_send_kernelcache = recovery.send_kernelcache
    bootx_meta = {}

    async def patched_send_kernelcache():
        log.info("Starting external USB PID watch subprocess...")
        proc = subprocess.Popen(
            [sys.executable, str(WATCH_SCRIPT), str(watch_out), hex(TARGET_PID), "180"],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
        bootx_meta["watch_pid"] = proc.pid
        bootx_meta["bootx_utc"] = utc_now()
        timeline.append({"utc": bootx_meta["bootx_utc"], "event": "BOOTX_imminent", "watch_pid": proc.pid})
        try:
            await orig_send_kernelcache()
        finally:
            bootx_meta["bootx_done_utc"] = utc_now()
            # wait for watch process
            try:
                proc.wait(timeout=185)
            except subprocess.TimeoutExpired:
                proc.kill()
            bootx_meta["watch_exit"] = proc.returncode
            timeline.append({"utc": utc_now(), "event": "watch_done", "exit": proc.returncode})

    recovery.send_kernelcache = patched_send_kernelcache  # type: ignore

    # Also record upload order via thin wrappers
    order = []
    orig_send_component = recovery.send_component

    async def logged_send_component(name: str):
        order.append({"utc": utc_now(), "step": "send_component", "name": name})
        log.info("stock send_component %s", name)
        return await orig_send_component(name)

    recovery.send_component = logged_send_component  # type: ignore

    orig_send_cmd = recovery.send_component_and_command

    async def logged_send_component_and_command(name, command):
        order.append({"utc": utc_now(), "step": "send_component_and_command", "name": name, "command": command})
        log.info("stock send %s → %s", name, command)
        return await orig_send_cmd(name, command)

    recovery.send_component_and_command = logged_send_component_and_command  # type: ignore

    log.info("Calling stock enter_restore()...")
    try:
        await recovery.enter_restore()
        timeline.append({"utc": utc_now(), "event": "enter_restore_returned"})
    except Exception as e:
        timeline.append({"utc": utc_now(), "event": "enter_restore_exc", "error": str(e)})
        log.warning("enter_restore raised (may be OK after bootx): %s", e)

    (OUT / "upload_order.json").write_text(json.dumps(order, indent=2) + "\n")
    (OUT / "bootx_meta.json").write_text(json.dumps(bootx_meta, indent=2) + "\n")
    (OUT / "timeline.json").write_text(json.dumps(timeline, indent=2) + "\n")

    # Parse watch
    first_12ac = None
    watch = {}
    if watch_out.exists():
        watch = json.loads(watch_out.read_text())
        first_12ac = watch.get("hit")

    # If watch missed, poll a bit more
    if first_12ac is None:
        deadline = time.perf_counter() + 30
        while time.perf_counter() < deadline:
            pids = [x["idProduct"] for x in scan_apple_pids()]
            if TARGET_PID in pids:
                first_12ac = {"utc": utc_now(), "pids": [f"0x{p:04x}" for p in pids], "source": "post_poll"}
                break
            time.sleep(0.1)

    post_usb = scan_apple_pids()
    desc = None
    if any(x["idProduct"] == TARGET_PID for x in post_usb):
        desc = capture_descriptors(TARGET_PID, "post_12ac")
        (OUT / "post_12ac_descriptors.json").write_text(json.dumps(desc, indent=2) + "\n")

    try:
        sp = subprocess.run(["system_profiler", "SPUSBDataType"], capture_output=True, text=True, timeout=60)
        (OUT / "post_system_profiler_usb.txt").write_text(sp.stdout)
    except Exception as e:
        (OUT / "post_system_profiler_usb.txt").write_text(f"error: {e}\n")

    try:
        ir = subprocess.run(["irecovery", "-q"], capture_output=True, text=True, timeout=10)
        (OUT / "post_irecovery_q.txt").write_text(f"exit={ir.returncode}\nstdout:\n{ir.stdout}\nstderr:\n{ir.stderr}\n")
    except Exception as e:
        (OUT / "post_irecovery_q.txt").write_text(f"error: {e}\n")

    # Timing from watch events
    timing = {"bootx": bootx_meta, "first_12ac": first_12ac}
    if watch.get("events"):
        evs = watch["events"]
        t_1281 = next((e for e in reversed(evs) if e.get("apple_pids") == ["0x1281"]), None)
        t_none = next((e for e in evs if e.get("apple_pids") == []), None)
        t_12ac = next((e for e in evs if "0x12ac" in (e.get("apple_pids") or [])), None)
        timing.update({"last_1281": t_1281, "first_empty": t_none, "first_12ac_watch": t_12ac})
        if t_1281 and t_12ac:
            timing["duration_1281_to_12ac_s"] = t_12ac["t_mono"] - t_1281["t_mono"]
        if t_none and t_12ac:
            timing["duration_none_to_12ac_s"] = t_12ac["t_mono"] - t_none["t_mono"]
        if t_1281 and t_none:
            timing["duration_1281_to_none_s"] = t_none["t_mono"] - t_1281["t_mono"]
    (OUT / "timing.json").write_text(json.dumps(timing, indent=2, default=str) + "\n")

    summary = {
        "result": "SUCCESS_0x12AC" if first_12ac else "NO_0x12AC",
        "attempt": 3,
        "stopped_on_0x12ac": bool(first_12ac),
        "no_asr_ramrod_session": True,
        "tss": tss_meta,
        "logo": logo_note,
        "components": component_sizes,
        "upload_order": order,
        "timing": timing,
        "post_usb": post_usb,
        "post_12ac_descriptors": desc,
        "identity": identity,
    }
    (OUT / "report_summary.json").write_text(json.dumps(summary, indent=2, default=str) + "\n")
    log.info("DONE result=%s", summary["result"])
    return 0 if first_12ac else 4


def main() -> int:
    return asyncio.run(amain())


if __name__ == "__main__":
    sys.exit(main())
