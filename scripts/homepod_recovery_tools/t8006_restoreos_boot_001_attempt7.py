#!/usr/bin/env python3
"""
T8006_RESTOREOS_BOOT_001 attempt7

Same as attempt6 but: on devicetree Pipe error, re-upload DT and retry
command until success (max 5) BEFORE sending SEP/kernel — otherwise SEP
overwrites the unloaded DT buffer.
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
PY = str(Path("/Users/<USER>/Desktop/HomePod_Recovery_Research/.venv_mobile/bin/python"))

logging.basicConfig(level=logging.INFO, format="%(asctime)s %(levelname)s %(message)s")
log = logging.getLogger("restoreos_boot7")


def utc_now() -> str:
    return datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%S.%fZ")


def scan():
    return [
        {"idProduct": int(d.idProduct), "idProduct_hex": f"0x{int(d.idProduct):04x}"}
        for d in usb.core.find(find_all=True, idVendor=0x05AC) or []
    ]


def capture_descriptors(pid: int, prefix: str) -> dict:
    meta = {"pid": f"0x{pid:04x}", "utc": utc_now()}
    d = usb.core.find(idVendor=0x05AC, idProduct=pid)
    if not d:
        meta["error"] = "missing"
        return meta
    try:
        meta["product"] = d.product
        meta["serial_number"] = d.serial_number
        raw = bytes(d.ctrl_transfer(0x80, 6, 0x0100, 0, 18, 2000))
        (OUT / f"{prefix}_device_descriptor.bin").write_bytes(raw)
        meta["device_descriptor_hex"] = raw.hex()
        lang = bytes(d.ctrl_transfer(0x80, 6, 0x0300, 0, 4, 2000))
        langid = lang[2] | (lang[3] << 8)
        for name, idx in (("iManufacturer", raw[14]), ("iProduct", raw[15]), ("iSerialNumber", raw[16])):
            if not idx:
                continue
            probe = bytes(d.ctrl_transfer(0x80, 6, 0x0300 | idx, langid, 2, 2000))
            s = bytes(d.ctrl_transfer(0x80, 6, 0x0300 | idx, langid, probe[0], 2000))
            text = "".join(chr(s[i]) for i in range(2, len(s), 2) if i + 1 < len(s) and s[i + 1] == 0)
            meta[name] = text
            (OUT / f"{prefix}_string_{name}.txt").write_text(text + "\n")
        cfg0 = bytes(d.ctrl_transfer(0x80, 6, 0x0200, 0, 9, 2000))
        cfg = bytes(d.ctrl_transfer(0x80, 6, 0x0200, 0, cfg0[2] | (cfg0[3] << 8), 2000))
        (OUT / f"{prefix}_config_descriptor.bin").write_bytes(cfg)
        meta["config_len"] = len(cfg)
    except Exception as e:
        meta["err"] = str(e)
    return meta


async def amain() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    timeline, order, stats = [], [], []

    irecv = IRecv(ecid=ECID, timeout=15)
    pre_n = irecv.ap_nonce.hex() if irecv.ap_nonce else None
    pre = {
        "utc": utc_now(),
        "attempt": 7,
        "ap_nonce": pre_n,
        "sep_nonce": irecv.sep_nonce.hex() if irecv.sep_nonce else None,
        "device_info": dict(irecv._device_info),
        "usb": scan(),
        "build-version": bytes(irecv.getenv("build-version") or b"").split(b"\x00")[0].decode(),
        "strategy": "retry_devicetree_before_SEP",
    }
    (OUT / "preflight.json").write_text(json.dumps(pre, indent=2) + "\n")

    ipsw = IPSW.create_from_path(str(IPSW_PATH))
    device = Device(irecv=irecv)
    recovery = Recovery(ipsw, device, behavior=Behavior.Erase)
    (OUT / "restore_logo_note.json").write_text(
        json.dumps({"RestoreLogo_present": False, "action": "document_only_skip_send"}, indent=2) + "\n"
    )

    log.info("TSS1 iBEC NONC=%s", pre_n[:16] if pre_n else None)
    await recovery.fetch_tss_record()
    ibec = await recovery.get_personalized_data("iBEC", tss=recovery.tss)
    (OUT / "iBEC.personalized.img4").write_bytes(ibec)
    device.irecv.send_buffer(ibec)
    with contextlib.suppress(USBError):
        device.irecv.send_command("go", b_request=1)
    await asyncio.sleep(4)
    await recovery.reconnect_irecv(is_recovery=True)
    n2 = recovery.device.irecv.ap_nonce.hex() if recovery.device.irecv.ap_nonce else None
    log.info("iBEC ok NONC=%s changed=%s", (n2 or "")[:16], n2 != pre_n)

    recovery.tss = None
    tss = await recovery.fetch_tss_record()
    ticket = tss.get("ApImg4Ticket")
    (OUT / "tss_meta.json").write_text(
        json.dumps(
            {
                "tss1_nonce": pre_n,
                "tss2_nonce": n2,
                "ApImg4Ticket_len": len(ticket) if ticket else 0,
            },
            indent=2,
        )
        + "\n"
    )
    if ticket:
        (OUT / "ApImg4Ticket.der").write_bytes(ticket)

    manifest = recovery.build_identity["Manifest"]
    loaded = [
        k
        for k, n in manifest.items()
        if n["Info"].get("IsLoadedByiBoot") and not n["Info"].get("IsLoadedByiBootStage1")
    ]

    async def send(name, command=None, settle=0.0, cmd_timeout=10000):
        data = await recovery.get_personalized_data(name, tss=recovery.tss)
        h = hashlib.sha256(data).hexdigest()
        meta = {"name": name, "len": len(data), "sha256": h, "command": command}
        if len(data) < 40_000_000:
            (OUT / f"{name}.personalized.img4").write_bytes(data)
        else:
            (OUT / f"{name}.personalized.sha256").write_text(f"{h}\nlen={len(data)}\n")
        log.info("UPLOAD %s (%d)", name, len(data))
        order.append({"utc": utc_now(), "step": "upload", "name": name, "len": len(data)})
        recovery.device.irecv.send_buffer(data)
        if command:
            log.info("CMD %s", command)
            order.append({"utc": utc_now(), "step": "command", "command": command})
            try:
                recovery.device.irecv.send_command(command, timeout=cmd_timeout)
                meta["command_ok"] = True
            except USBError as e:
                meta["command_ok"] = False
                meta["command_err"] = str(e)
                log.warning("CMD %s: %s", command, e)
                timeline.append({"utc": utc_now(), "event": "cmd_pipe", "cmd": command, "error": str(e)})
        if settle:
            await asyncio.sleep(settle)
        stats.append(meta)
        return meta

    with contextlib.suppress(Exception):
        recovery.device.irecv.set_autoboot(False)

    for k in loaded:
        await send(k, "firmware")

    await send("RestoreRamDisk", "ramdisk", settle=8.0)

    # DeviceTree with retries — must succeed before SEP
    dt_ok = False
    for attempt in range(1, 6):
        log.info("DeviceTree attempt %d/5", attempt)
        # fresh IRecv handle before DT
        try:
            recovery.device.set_irecv(IRecv(ecid=ECID, timeout=15))
        except Exception as e:
            log.warning("rebind: %s", e)
        meta = await send("RestoreDeviceTree", "devicetree", cmd_timeout=30000)
        if meta.get("command_ok"):
            dt_ok = True
            timeline.append({"utc": utc_now(), "event": "devicetree_ok", "attempt": attempt})
            break
        # Pipe may mean success — probe with getenv; if USB dead, rebind and assume need retry
        await asyncio.sleep(1)
        try:
            bv = recovery.device.irecv.getenv("build-version")
            timeline.append(
                {
                    "utc": utc_now(),
                    "event": "devicetree_probe_after_pipe",
                    "attempt": attempt,
                    "build-version": bytes(bv).split(b"\x00")[0].decode() if bv else None,
                }
            )
        except Exception as e:
            timeline.append({"utc": utc_now(), "event": "devicetree_probe_fail", "error": str(e)})
            recovery.device.set_irecv(IRecv(ecid=ECID, timeout=15))

    timeline.append({"utc": utc_now(), "event": "devicetree_final", "ok": dt_ok})
    if not dt_ok:
        log.warning("devicetree never got clean ACK — continuing once more with last image already sent; SEP next may be fatal")

    with contextlib.suppress(Exception):
        await send("RestoreSEP", "rsepfirmware")

    await send("RestoreKernelCache", None)

    ba = recovery.device.irecv.getenv("boot-args")
    ba_s = bytes(ba).split(b"\x00")[0].decode() if ba else ""
    timeline.append({"utc": utc_now(), "event": "boot-args", "value": ba_s})
    if "rd=md0" not in ba_s:
        with contextlib.suppress(USBError):
            recovery.device.irecv.send_command("setenv boot-args rd=md0 nand-enable-reformat=1 -progress")

    watch_out = OUT / "usb_watch.json"
    proc = subprocess.Popen([PY, str(WATCH_SCRIPT), str(watch_out), hex(TARGET_PID), "180"])
    bootx_utc = utc_now()
    order.append({"utc": bootx_utc, "step": "bootx", "b_request": 1})
    timeline.append({"utc": bootx_utc, "event": "BOOTX", "b_request": 1, "devicetree_ok": dt_ok})
    log.info("bootx (dt_ok=%s)", dt_ok)
    with contextlib.suppress(USBError):
        recovery.device.irecv.send_command("bootx", b_request=1)
    try:
        proc.wait(timeout=185)
    except subprocess.TimeoutExpired:
        proc.kill()

    watch = json.loads(watch_out.read_text()) if watch_out.exists() else {}
    first = watch.get("hit")
    if not first:
        t_end = time.perf_counter() + 30
        while time.perf_counter() < t_end:
            if any(x["idProduct"] == TARGET_PID for x in scan()):
                first = {"utc": utc_now(), "source": "poll", "usb": scan()}
                break
            time.sleep(0.1)

    post = scan()
    desc = None
    if any(x["idProduct"] == TARGET_PID for x in post):
        time.sleep(1)
        desc = capture_descriptors(TARGET_PID, "post_12ac")
        (OUT / "post_12ac_descriptors.json").write_text(json.dumps(desc, indent=2) + "\n")

    try:
        sp = subprocess.run(["system_profiler", "SPUSBDataType"], capture_output=True, text=True, timeout=60)
        (OUT / "post_system_profiler_usb.txt").write_text(sp.stdout)
    except Exception as e:
        (OUT / "post_system_profiler_usb.txt").write_text(str(e))
    try:
        ir = subprocess.run(["irecovery", "-q"], capture_output=True, text=True, timeout=10)
        (OUT / "post_irecovery_q.txt").write_text(f"exit={ir.returncode}\n{ir.stdout}\n{ir.stderr}")
    except Exception as e:
        (OUT / "post_irecovery_q.txt").write_text(str(e))

    timing = {"bootx_utc": bootx_utc, "first_12ac": first, "watch": watch, "devicetree_ok": dt_ok}
    if watch.get("events"):
        evs = watch["events"]
        t1 = next((e for e in reversed(evs) if e.get("apple_pids") == ["0x1281"]), None)
        tn = next((e for e in evs if e.get("apple_pids") == []), None)
        t2 = next((e for e in evs if "0x12ac" in (e.get("apple_pids") or [])), None)
        timing.update({"last_1281": t1, "first_empty": tn, "first_12ac_watch": t2})
        if t1 and t2:
            timing["duration_1281_to_12ac_s"] = t2["t_mono"] - t1["t_mono"]
        if tn and t2:
            timing["duration_none_to_12ac_s"] = t2["t_mono"] - tn["t_mono"]

    summary = {
        "result": "SUCCESS_0x12AC" if first else "NO_0x12AC",
        "attempt": 7,
        "devicetree_ok": dt_ok,
        "stopped_on_0x12ac": bool(first),
        "no_asr_ramrod_session": True,
        "components": stats,
        "upload_order": order,
        "timing": timing,
        "post_usb": post,
        "post_12ac_descriptors": desc,
    }
    for path, obj in [
        ("report_summary.json", summary),
        ("component_stats.json", stats),
        ("upload_order.json", order),
        ("timeline.json", timeline),
        ("timing.json", timing),
        (
            "build_identity.json",
            {
                "ProductBuildVersion": ipsw.build_manifest.product_build_version,
                "RestoreBehavior": "Erase",
                "IsLoadedByiBoot": loaded,
            },
        ),
    ]:
        (OUT / path).write_text(json.dumps(obj, indent=2, default=str) + "\n")

    log.info("DONE %s dt_ok=%s", summary["result"], dt_ok)
    return 0 if first else 4


if __name__ == "__main__":
    sys.exit(asyncio.run(amain()))
