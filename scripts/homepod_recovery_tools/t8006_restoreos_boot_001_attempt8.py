#!/usr/bin/env python3
"""
T8006_RESTOREOS_BOOT_001 attempt8 — irecovery CLI for all file/command I/O.

Personalize via pymobiledevice3 (TSS matched to live NONC), then:
  irecovery -f <img4>
  irecovery -c <command>
Avoids pyusb Pipe/AccessDenied issues seen with concurrent IRecv handles.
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

from ipsw_parser.ipsw import IPSW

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
IRECOVERY = "irecovery"

logging.basicConfig(level=logging.INFO, format="%(asctime)s %(levelname)s %(message)s")
log = logging.getLogger("restoreos_boot8")


def utc_now() -> str:
    return datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%S.%fZ")


def run(cmd: list[str], timeout: float = 120) -> dict:
    log.info("exec: %s", " ".join(cmd[:4]) + ("..." if len(cmd) > 4 else ""))
    p = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
    return {
        "cmd": cmd,
        "returncode": p.returncode,
        "stdout": p.stdout[-2000:],
        "stderr": p.stderr[-2000:],
        "utc": utc_now(),
    }


def scan_pids():
    import usb.core

    return [int(d.idProduct) for d in usb.core.find(find_all=True, idVendor=0x05AC) or []]


def capture_descriptors(pid: int, prefix: str) -> dict:
    import usb.core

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
    order, stats, timeline = [], [], []

    # Brief IRecv only for identity/nonce/TSS — then release before irecovery CLI
    irecv = IRecv(ecid=ECID, timeout=15)
    pre = {
        "utc": utc_now(),
        "attempt": 8,
        "strategy": "irecovery_cli_io",
        "ap_nonce": irecv.ap_nonce.hex() if irecv.ap_nonce else None,
        "sep_nonce": irecv.sep_nonce.hex() if irecv.sep_nonce else None,
        "device_info": dict(irecv._device_info),
        "build-version": bytes(irecv.getenv("build-version") or b"").split(b"\x00")[0].decode(),
    }
    (OUT / "preflight.json").write_text(json.dumps(pre, indent=2) + "\n")

    ipsw = IPSW.create_from_path(str(IPSW_PATH))
    device = Device(irecv=irecv)
    recovery = Recovery(ipsw, device, behavior=Behavior.Erase)
    (OUT / "restore_logo_note.json").write_text(
        json.dumps({"RestoreLogo_present": False, "action": "document_only_skip_send"}, indent=2) + "\n"
    )

    log.info("TSS for NONC=%s", (pre["ap_nonce"] or "")[:16])
    tss = await recovery.fetch_tss_record()
    ticket = tss.get("ApImg4Ticket")
    (OUT / "tss_meta.json").write_text(
        json.dumps(
            {"nonce_ap": pre["ap_nonce"], "nonce_sep": pre["sep_nonce"], "ApImg4Ticket_len": len(ticket) if ticket else 0},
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

    # Personalize all needed blobs while IRecv still held (local crypto; ok)
    blobs = {}
    for name in loaded + ["RestoreRamDisk", "RestoreDeviceTree", "RestoreSEP", "RestoreKernelCache"]:
        data = await recovery.get_personalized_data(name, tss=recovery.tss)
        path = OUT / f"{name}.personalized.img4"
        if len(data) >= 40_000_000:
            # keep on disk for irecovery -f
            path.write_bytes(data)
        else:
            path.write_bytes(data)
        blobs[name] = path
        stats.append({"name": name, "len": len(data), "sha256": hashlib.sha256(data).hexdigest(), "path": str(path)})
        log.info("personalized %s %d -> %s", name, len(data), path.name)

    (OUT / "component_stats.json").write_text(json.dumps(stats, indent=2) + "\n")

    # Release pymobiledevice3 USB claim
    try:
        import usb.util

        if getattr(irecv, "_device", None) is not None:
            usb.util.dispose_resources(irecv._device)
    except Exception as e:
        log.warning("dispose: %s", e)
    del irecv
    device.set_irecv(None)
    time.sleep(0.5)

    def irec_f(path: Path):
        r = run([IRECOVERY, "-i", hex(ECID), "-f", str(path)], timeout=300)
        order.append({"utc": utc_now(), "step": "irecovery_f", "file": path.name, "rc": r["returncode"]})
        timeline.append(r)
        if r["returncode"] != 0:
            log.warning("irecovery -f failed: %s %s", r["stderr"], r["stdout"])
        return r

    def irec_c(cmd: str):
        r = run([IRECOVERY, "-i", hex(ECID), "-c", cmd], timeout=180)
        order.append({"utc": utc_now(), "step": "irecovery_c", "command": cmd, "rc": r["returncode"]})
        timeline.append(r)
        if r["returncode"] != 0:
            log.warning("irecovery -c %r failed: %s %s", cmd, r["stderr"], r["stdout"])
        return r

    irec_c("setenv auto-boot false")
    irec_c("saveenv")

    for name in loaded:
        irec_f(blobs[name])
        irec_c("firmware")

    irec_f(blobs["RestoreRamDisk"])
    irec_c("ramdisk")
    time.sleep(8)

    # DT with retries
    dt_ok = False
    for i in range(1, 4):
        log.info("DT try %d", i)
        irec_f(blobs["RestoreDeviceTree"])
        r = irec_c("devicetree")
        if r["returncode"] == 0:
            dt_ok = True
            break
        time.sleep(1)

    irec_f(blobs["RestoreSEP"])
    irec_c("rsepfirmware")

    irec_f(blobs["RestoreKernelCache"])
    irec_c("setenv boot-args rd=md0 nand-enable-reformat=1 -progress")

    watch_out = OUT / "usb_watch.json"
    proc = subprocess.Popen([PY, str(WATCH_SCRIPT), str(watch_out), hex(TARGET_PID), "180"])
    bootx_utc = utc_now()
    order.append({"utc": bootx_utc, "step": "bootx"})
    timeline.append({"utc": bootx_utc, "event": "BOOTX", "via": "irecovery -c bootx"})
    irec_c("bootx")
    try:
        proc.wait(timeout=185)
    except subprocess.TimeoutExpired:
        proc.kill()

    watch = json.loads(watch_out.read_text()) if watch_out.exists() else {}
    first = watch.get("hit")
    if not first:
        t_end = time.perf_counter() + 30
        while time.perf_counter() < t_end:
            if TARGET_PID in scan_pids():
                first = {"utc": utc_now(), "source": "poll"}
                break
            time.sleep(0.1)

    post = [{"idProduct": p, "idProduct_hex": f"0x{p:04x}"} for p in scan_pids()]
    desc = None
    if TARGET_PID in [x["idProduct"] for x in post]:
        time.sleep(1)
        desc = capture_descriptors(TARGET_PID, "post_12ac")
        (OUT / "post_12ac_descriptors.json").write_text(json.dumps(desc, indent=2) + "\n")

    try:
        sp = subprocess.run(["system_profiler", "SPUSBDataType"], capture_output=True, text=True, timeout=60)
        (OUT / "post_system_profiler_usb.txt").write_text(sp.stdout)
    except Exception as e:
        (OUT / "post_system_profiler_usb.txt").write_text(str(e))
    try:
        ir = subprocess.run([IRECOVERY, "-q"], capture_output=True, text=True, timeout=10)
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
        "attempt": 8,
        "devicetree_ok": dt_ok,
        "stopped_on_0x12ac": bool(first),
        "no_asr_ramrod_session": True,
        "components": stats,
        "upload_order": order,
        "timing": timing,
        "post_usb": post,
        "post_12ac_descriptors": desc,
        "pre_nonce": pre["ap_nonce"],
    }
    (OUT / "report_summary.json").write_text(json.dumps(summary, indent=2, default=str) + "\n")
    (OUT / "upload_order.json").write_text(json.dumps(order, indent=2) + "\n")
    (OUT / "timeline.json").write_text(json.dumps(timeline, indent=2, default=str) + "\n")
    (OUT / "timing.json").write_text(json.dumps(timing, indent=2, default=str) + "\n")
    (OUT / "build_identity.json").write_text(
        json.dumps(
            {
                "ProductBuildVersion": ipsw.build_manifest.product_build_version,
                "RestoreBehavior": "Erase",
                "IsLoadedByiBoot": loaded,
            },
            indent=2,
        )
        + "\n"
    )
    log.info("DONE %s", summary["result"])
    return 0 if first else 4


if __name__ == "__main__":
    sys.exit(asyncio.run(amain()))
