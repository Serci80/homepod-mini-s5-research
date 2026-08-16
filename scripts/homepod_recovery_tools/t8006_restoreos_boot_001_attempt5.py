#!/usr/bin/env python3
"""
T8006_RESTOREOS_BOOT_001 attempt5 — minimal restore boot chain.

Hypothesis: ramdisk command needs long USB timeout; continuing too early
overwrites the load buffer with DeviceTree.

Components (minimal for boot):
  RestoreTrustCache → firmware
  RestoreRamDisk → ramdisk (timeout 120s, settle 8s)
  RestoreDeviceTree → devicetree
  RestoreSEP → rsepfirmware (best-effort)
  RestoreKernelCache → bootx once

Skip ACIBT/ACIWIFI/ANE/AOP/GFX/RTP/SIO (not required to reach 0x12AC per user "only if needed").
No ASR/Ramrod. STOP on 0x12AC.
"""
from __future__ import annotations

import asyncio
import contextlib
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
TARGET_PID = 0x12AC
WATCH_SCRIPT = Path("/Users/<USER>/Desktop/HomePod_Recovery_Research/tools/_usb_pid_watch_worker.py")
PY = "/Users/<USER>/Desktop/HomePod_Recovery_Research/.venv_mobile/bin/python"

logging.basicConfig(level=logging.INFO, format="%(asctime)s %(levelname)s %(message)s")
log = logging.getLogger("restoreos_boot5")


def utc_now() -> str:
    return datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%S.%fZ")


def scan_apple_pids():
    return [
        {"idProduct": int(d.idProduct), "idProduct_hex": f"0x{int(d.idProduct):04x}"}
        for d in usb.core.find(find_all=True, idVendor=0x05AC) or []
    ]


def capture_descriptors(pid: int, prefix: str) -> dict:
    meta = {"pid": f"0x{pid:04x}", "utc": utc_now()}
    d = usb.core.find(idVendor=0x05AC, idProduct=pid)
    if d is None:
        meta["error"] = "not found"
        return meta
    try:
        meta["product"] = d.product
        meta["serial_number"] = d.serial_number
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


async def amain() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    timeline = []
    order = []

    irecv = IRecv(ecid=ECID, timeout=15)
    pre = {
        "utc": utc_now(),
        "attempt": 5,
        "strategy": "minimal_chain_long_ramdisk_timeout",
        "device_info": dict(irecv._device_info),
        "ap_nonce": irecv.ap_nonce.hex() if irecv.ap_nonce else None,
        "sep_nonce": irecv.sep_nonce.hex() if irecv.sep_nonce else None,
        "usb_apple": scan_apple_pids(),
    }
    bv = irecv.getenv("build-version")
    pre["build-version"] = bytes(bv).split(b"\x00", 1)[0].decode() if bv else None
    (OUT / "preflight.json").write_text(json.dumps(pre, indent=2) + "\n")
    if not irecv.mode.is_recovery or "iBoot-" not in (pre["build-version"] or ""):
        log.error("bad preflight %s", pre)
        return 2

    ipsw = IPSW.create_from_path(str(IPSW_PATH))
    device = Device(irecv=irecv)
    recovery = Recovery(ipsw, device, behavior=Behavior.Erase)
    (OUT / "restore_logo_note.json").write_text(
        json.dumps(
            {
                "RestoreLogo_present": recovery.build_identity.has_component("RestoreLogo"),
                "action": "document_only_skip_send",
            },
            indent=2,
        )
        + "\n"
    )

    log.info("TSS for NONC=%s", pre["ap_nonce"][:16])
    tss = await recovery.fetch_tss_record()
    ticket = tss.get("ApImg4Ticket")
    (OUT / "tss_meta.json").write_text(
        json.dumps(
            {
                "ApImg4Ticket_len": len(ticket) if ticket else 0,
                "nonce_ap": pre["ap_nonce"],
                "nonce_sep": pre["sep_nonce"],
            },
            indent=2,
        )
        + "\n"
    )
    if ticket:
        (OUT / "ApImg4Ticket.der").write_bytes(ticket)

    async def send_named(name: str, command: str | None, cmd_timeout: int = 10000):
        data = await recovery.get_personalized_data(name, tss=recovery.tss)
        meta = {"name": name, "len": len(data), "sha256": hashlib.sha256(data).hexdigest(), "command": command}
        if len(data) < 40_000_000:
            (OUT / f"{name}.personalized.img4").write_bytes(data)
        else:
            (OUT / f"{name}.personalized.sha256").write_text(f"{meta['sha256']}\nlen={len(data)}\n")
        log.info("Sending %s (%d bytes)...", name, len(data))
        order.append({"utc": utc_now(), "step": "upload", "name": name, "len": len(data)})
        timeline.append({"utc": utc_now(), "event": "UPLOAD_START", "name": name, "len": len(data)})
        recovery.device.irecv.send_buffer(data)
        timeline.append({"utc": utc_now(), "event": "UPLOAD_END", "name": name})
        cmd_ok = None
        if command:
            order.append({"utc": utc_now(), "step": "command", "command": command, "timeout_ms": cmd_timeout})
            log.info("CMD %s timeout=%sms", command, cmd_timeout)
            try:
                recovery.device.irecv.send_command(command, timeout=cmd_timeout)
                cmd_ok = True
            except USBError as e:
                cmd_ok = False
                timeline.append({"utc": utc_now(), "event": "COMMAND_USBError", "cmd": command, "error": str(e)})
                log.warning("CMD %s USBError: %s", command, e)
        meta["command_ok"] = cmd_ok
        return meta

    # set_autoboot false
    try:
        recovery.device.irecv.set_autoboot(False)
        order.append({"utc": utc_now(), "step": "set_autoboot", "enable": False})
    except Exception as e:
        log.warning("set_autoboot: %s", e)

    stats = []
    # 1 TrustCache
    stats.append(await send_named("RestoreTrustCache", "firmware"))
    # 2 Ramdisk — long timeout + long settle
    stats.append(await send_named("RestoreRamDisk", "ramdisk", cmd_timeout=120_000))
    log.info("ramdisk settle 8s...")
    await asyncio.sleep(8)
    timeline.append({"utc": utc_now(), "event": "ramdisk_settle_8s"})
    # 3 DeviceTree
    stats.append(await send_named("RestoreDeviceTree", "devicetree", cmd_timeout=30_000))
    # 4 SEP best-effort
    try:
        stats.append(await send_named("RestoreSEP", "rsepfirmware", cmd_timeout=60_000))
    except Exception as e:
        log.warning("RestoreSEP failed: %s", e)
        timeline.append({"utc": utc_now(), "event": "RestoreSEP_exc", "error": str(e)})
    # 5 Kernel
    stats.append(await send_named("RestoreKernelCache", None))
    with contextlib.suppress(USBError):
        recovery.device.irecv.ctrl_transfer(0x21, 1)

    boot_args = "rd=md0 nand-enable-reformat=1 -progress"
    with contextlib.suppress(USBError):
        recovery.device.irecv.send_command(f"setenv boot-args {boot_args}")
    order.append({"utc": utc_now(), "step": "setenv", "boot-args": boot_args})

    (OUT / "component_stats.json").write_text(json.dumps(stats, indent=2) + "\n")
    (OUT / "upload_order.json").write_text(json.dumps(order, indent=2) + "\n")

    # USB watch then bootx
    watch_out = OUT / "usb_watch.json"
    proc = subprocess.Popen(
        [PY, str(WATCH_SCRIPT), str(watch_out), hex(TARGET_PID), "180"],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    bootx_utc = utc_now()
    timeline.append({"utc": bootx_utc, "event": "BOOTX", "b_request": 1})
    order.append({"utc": bootx_utc, "step": "bootx", "b_request": 1})
    log.info("bootx once...")
    with contextlib.suppress(USBError):
        recovery.device.irecv.send_command("bootx", b_request=1)
    try:
        proc.wait(timeout=185)
    except subprocess.TimeoutExpired:
        proc.kill()

    watch = json.loads(watch_out.read_text()) if watch_out.exists() else {}
    first_12ac = watch.get("hit")
    if first_12ac is None:
        deadline = time.perf_counter() + 30
        while time.perf_counter() < deadline:
            if any(x["idProduct"] == TARGET_PID for x in scan_apple_pids()):
                first_12ac = {"utc": utc_now(), "source": "post_poll", "pids": scan_apple_pids()}
                break
            time.sleep(0.1)

    post_usb = scan_apple_pids()
    desc = None
    if any(x["idProduct"] == TARGET_PID for x in post_usb):
        time.sleep(1)
        desc = capture_descriptors(TARGET_PID, "post_12ac")
        (OUT / "post_12ac_descriptors.json").write_text(json.dumps(desc, indent=2) + "\n")

    try:
        sp = subprocess.run(["system_profiler", "SPUSBDataType"], capture_output=True, text=True, timeout=60)
        (OUT / "post_system_profiler_usb.txt").write_text(sp.stdout)
    except Exception as e:
        (OUT / "post_system_profiler_usb.txt").write_text(f"error:{e}\n")
    try:
        ir = subprocess.run(["irecovery", "-q"], capture_output=True, text=True, timeout=10)
        (OUT / "post_irecovery_q.txt").write_text(f"exit={ir.returncode}\n{ir.stdout}\n{ir.stderr}\n")
    except Exception as e:
        (OUT / "post_irecovery_q.txt").write_text(f"error:{e}\n")

    timing = {"bootx_utc": bootx_utc, "first_12ac": first_12ac, "watch_events": watch.get("events")}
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
    (OUT / "timing.json").write_text(json.dumps(timing, indent=2, default=str) + "\n")
    (OUT / "timeline.json").write_text(json.dumps(timeline, indent=2) + "\n")

    summary = {
        "result": "SUCCESS_0x12AC" if first_12ac else "NO_0x12AC",
        "attempt": 5,
        "stopped_on_0x12ac": bool(first_12ac),
        "no_asr_ramrod_session": True,
        "skipped_IsLoadedByiBoot_except_TrustCache": True,
        "components": stats,
        "upload_order": order,
        "timing": timing,
        "post_usb": post_usb,
        "post_12ac_descriptors": desc,
        "pre_nonce": pre["ap_nonce"],
    }
    (OUT / "report_summary.json").write_text(json.dumps(summary, indent=2, default=str) + "\n")
    (OUT / "build_identity.json").write_text(
        json.dumps(
            {
                "ProductBuildVersion": ipsw.build_manifest.product_build_version,
                "RestoreBehavior": "Erase",
                "minimal_components": [s["name"] for s in stats],
            },
            indent=2,
        )
        + "\n"
    )
    log.info("DONE %s", summary["result"])
    return 0 if first_12ac else 4


if __name__ == "__main__":
    sys.exit(asyncio.run(amain()))
