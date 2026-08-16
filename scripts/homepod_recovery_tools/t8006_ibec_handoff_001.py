#!/usr/bin/env python3
"""
T8006_IBEC_HANDOFF_001 — official iBSS → personalized iBEC only.
Stops after go. No further restore components.
"""
from __future__ import annotations

import asyncio
import json
import logging
import math
import sys
import threading
import time
from datetime import datetime, timezone
from pathlib import Path

import usb.core
from ipsw_parser.ipsw import IPSW
from tqdm import trange

from pymobiledevice3.exceptions import PyMobileDevice3Exception
from pymobiledevice3.irecv import IRECV_TRANSFER_SIZE_RECOVERY, IRecv, Mode, USB_TIMEOUT
from pymobiledevice3.restore.base_restore import Behavior
from pymobiledevice3.restore.device import Device
from pymobiledevice3.restore.recovery import Recovery

OUT = Path("/Users/<USER>/Desktop/HomePod_Recovery_Research/artifacts/t8006_ibec_handoff_001")
IPSW_PATH = Path(
    "/Users/<USER>/Library/iTunes/HomePod Software Updates/"
    "AudioAccessory5,1_26.6_23L773_Restore.ipsw"
)
ECID = int(__import__("os").environ.get("HOMEPOD_ECID", "0"), 0)  # set HOMEPOD_ECID=<YOUR_ECID>
APPLE_VID = 0x05AC

logging.basicConfig(level=logging.INFO, format="%(asctime)s %(levelname)s %(message)s")
log = logging.getLogger("ibec_handoff")


def utc_now() -> str:
    return datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%S.%fZ")


def mono() -> float:
    return time.perf_counter()


def scan_apple_pids() -> list[dict]:
    out = []
    for d in usb.core.find(find_all=True, idVendor=APPLE_VID) or []:
        out.append(
            {
                "bus": int(d.bus),
                "address": int(d.address),
                "idProduct": int(d.idProduct),
                "idProduct_hex": f"0x{int(d.idProduct):04x}",
            }
        )
    return out


class UsbWatcher:
    def __init__(self):
        self.events: list[dict] = []
        self._stop = threading.Event()
        self._thr: threading.Thread | None = None
        self.t0 = mono()

    def start(self):
        self.t0 = mono()
        self._thr = threading.Thread(target=self._run, daemon=True)
        self._thr.start()

    def stop(self):
        self._stop.set()
        if self._thr:
            self._thr.join(timeout=5)

    def _run(self):
        last = None
        while not self._stop.is_set():
            try:
                pids = sorted(x["idProduct"] for x in scan_apple_pids())
            except Exception as e:
                pids = [f"err:{e}"]
            if pids != last:
                self.events.append(
                    {
                        "t_mono": mono() - self.t0,
                        "utc": utc_now(),
                        "apple_pids": [f"0x{p:04x}" if isinstance(p, int) else p for p in pids],
                    }
                )
                last = pids
            time.sleep(0.05)


def instrumented_recovery_send(irecv: IRecv, buf: bytes, timeline: list[dict]) -> dict:
    """Recovery-mode upload: 0x41/0 then bulk EP 0x04 @ 0x8000."""
    if not irecv.mode.is_recovery:
        raise PyMobileDevice3Exception(f"expected recovery mode, got {irecv.mode}")

    packet_size = IRECV_TRANSFER_SIZE_RECOVERY
    stats = {
        "payload_len": len(buf),
        "packet_size": packet_size,
        "num_packets": math.ceil(len(buf) / packet_size),
        "first_chunk_utc": None,
        "end_utc": None,
        "chunks": [],
    }

    t0 = mono()
    irecv.ctrl_transfer(0x41, 0)
    timeline.append({"utc": utc_now(), "mono": t0, "event": "RECOVERY_UPLOAD_INIT_0x41"})

    for _offset in trange(0, len(buf), packet_size, dynamic_ncols=True):
        chunk = buf[_offset : _offset + packet_size]
        packet_index = _offset // packet_size
        if stats["first_chunk_utc"] is None:
            stats["first_chunk_utc"] = utc_now()
            stats["first_chunk_mono"] = mono()
            timeline.append(
                {
                    "utc": stats["first_chunk_utc"],
                    "event": "BULK_OUT_first",
                    "ep": 0x04,
                    "len": len(chunk),
                }
            )
        n = irecv._device.write(0x04, chunk, timeout=USB_TIMEOUT)
        if n != len(chunk):
            raise OSError(f"bulk write short: {n}/{len(chunk)}")
        if packet_index in (0, stats["num_packets"] // 2, stats["num_packets"] - 1):
            stats["chunks"].append({"index": packet_index, "offset": _offset, "len": len(chunk)})

    if len(buf) % 512 == 0:
        irecv._device.write(0x04, b"", timeout=USB_TIMEOUT)
        timeline.append({"utc": utc_now(), "event": "BULK_ZLP"})

    stats["end_utc"] = utc_now()
    stats["end_mono"] = mono()
    stats["upload_duration_s"] = stats["end_mono"] - stats["first_chunk_mono"]
    timeline.append({"utc": stats["end_utc"], "event": "UPLOAD_END", "duration_s": stats["upload_duration_s"]})
    return stats


def main() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    timeline: list[dict] = []

    log.info("Connecting IRecv ECID=%s", hex(ECID))
    irecv = IRecv(ecid=ECID)
    pre = {
        "utc": utc_now(),
        "mode": str(irecv.mode),
        "mode_name": getattr(irecv.mode, "name", None),
        "assumed_stage": "iBSS",
        "evidence": "SRTG absent + PID 0x1281 after iBSS-only handoff",
        "device_info": dict(irecv._device_info),
        "ap_nonce": irecv.ap_nonce.hex() if irecv.ap_nonce else None,
        "sep_nonce": irecv.sep_nonce.hex() if irecv.sep_nonce else None,
        "hardware_model": irecv.hardware_model,
        "usb_apple": scan_apple_pids(),
    }
    (OUT / "preflight.json").write_text(json.dumps(pre, indent=2) + "\n")
    timeline.append({"utc": utc_now(), "event": "preflight", "pre": pre})

    if not irecv.mode.is_recovery:
        log.error("Not in Recovery: %s", irecv.mode)
        return 2
    if not any(x["idProduct"] == 0x1281 for x in pre["usb_apple"]):
        log.error("PID 0x1281 not on bus")
        return 2
    if pre["device_info"].get("SRTG"):
        log.error("SRTG present — looks like SecureROM DFU, not iBSS")
        return 2

    # --- IPSW 26.6 Erase + TSS + personalize iBEC ---
    log.info("Opening IPSW %s Erase", IPSW_PATH.name)
    ipsw = IPSW.create_from_path(str(IPSW_PATH))
    device = Device(irecv=irecv)

    async def _make_recovery():
        return Recovery(ipsw, device, behavior=Behavior.Erase)

    recovery = asyncio.run(_make_recovery())
    bi_info = recovery.build_identity["Info"]
    ibec_m = recovery.build_identity["Manifest"]["iBEC"]
    identity = {
        "ipsw": str(IPSW_PATH),
        "ProductVersion": ipsw.build_manifest.product_version,
        "ProductBuildVersion": ipsw.build_manifest.product_build_version,
        "RestoreBehavior": bi_info.get("RestoreBehavior"),
        "Variant": bi_info.get("Variant"),
        "DeviceClass": bi_info.get("DeviceClass"),
        "iBEC_Path": ibec_m["Info"]["Path"],
        "iBEC_Personalize": ibec_m["Info"].get("Personalize"),
        "iBEC_BuildString": ibec_m.get("BuildString"),
    }
    (OUT / "build_identity.json").write_text(json.dumps(identity, indent=2, default=str) + "\n")
    timeline.append({"utc": utc_now(), "event": "build_identity", "identity": identity})

    nonce_before_tss = {
        "ap_nonce": irecv.ap_nonce.hex() if irecv.ap_nonce else None,
        "sep_nonce": irecv.sep_nonce.hex() if irecv.sep_nonce else None,
    }
    # Compare to iBSS-handoff preflight nonce if available
    ibss_pre = Path(
        "/Users/<USER>/Desktop/HomePod_Recovery_Research/artifacts/t8006_ibss_handoff_001/preflight.json"
    )
    tss_needed_note = "fresh TSS requested for current Recovery NONC (same value as ROM/iBSS session so far)"
    if ibss_pre.exists():
        old = json.loads(ibss_pre.read_text()).get("ap_nonce")
        if old and old == nonce_before_tss["ap_nonce"]:
            tss_needed_note = (
                "NONC unchanged since SecureROM/iBSS; still fetching fresh ApImg4Ticket for iBEC digest "
                "(ticket is build/component-specific, not reusable as raw iBSS ticket alone)"
            )

    log.info("Fetching TSS for iBEC personalization...")
    t_tss0 = mono()

    async def _tss_personalize():
        tss_resp = await recovery.fetch_tss_record()
        data = await recovery.get_personalized_data("iBEC", tss=recovery.tss)
        return tss_resp, data

    tss, personalized = asyncio.run(_tss_personalize())
    t_tss1 = mono()
    ticket = tss.get("ApImg4Ticket")
    tss_meta = {
        "tss_requested": True,
        "reason": tss_needed_note,
        "nonce_used_ap": nonce_before_tss["ap_nonce"],
        "nonce_used_sep": nonce_before_tss["sep_nonce"],
        "duration_s": t_tss1 - t_tss0,
        "ApImg4Ticket_len": len(ticket) if ticket else 0,
    }
    (OUT / "tss_meta.json").write_text(json.dumps(tss_meta, indent=2) + "\n")
    if ticket:
        (OUT / "ApImg4Ticket.der").write_bytes(ticket)
    (OUT / "iBEC.b520.personalized.img4").write_bytes(personalized)
    pers_meta = {
        "len": len(personalized),
        "head_hex": personalized[:16].hex(),
        "contains_IM4P": b"IM4P" in personalized[:64] or personalized[:4] in (b"IMG4", b"IM4P"),
    }
    (OUT / "personalized_meta.json").write_text(json.dumps(pers_meta, indent=2) + "\n")
    timeline.append({"utc": utc_now(), "event": "tss_and_personalize", "tss": tss_meta, "pers": pers_meta})
    log.info("Personalized iBEC %d bytes; ticket %d", pers_meta["len"], tss_meta["ApImg4Ticket_len"])

    # --- Upload + go ---
    watcher = UsbWatcher()
    watcher.start()
    timeline.append({"utc": utc_now(), "event": "usb_watch_start", "pids": scan_apple_pids()})

    log.info("Sending personalized iBEC ONLY...")
    try:
        send_stats = instrumented_recovery_send(irecv, personalized, timeline)
    except Exception as e:
        watcher.stop()
        timeline.append({"utc": utc_now(), "event": "upload_failed", "error": str(e)})
        (OUT / "timeline.json").write_text(json.dumps(timeline, indent=2, default=str) + "\n")
        log.exception("upload failed")
        return 3
    (OUT / "send_stats.json").write_text(json.dumps(send_stats, indent=2, default=str) + "\n")

    # Official start path for build_major>=20: go with b_request=1 (no 0x21,1)
    go_utc = utc_now()
    go_mono = mono()
    timeline.append({"utc": go_utc, "mono": go_mono, "event": "GO_COMMAND", "b_request": 1})
    log.info("Sending go (b_request=1) once...")
    try:
        irecv.send_command("go", b_request=1)
    except Exception as e:
        timeline.append({"utc": utc_now(), "event": "GO_exc", "error": str(e)})
        log.warning("go raised (may be expected on disconnect): %s", e)

    # Observe reenumeration — no further images
    log.info("Observing reenumeration (no further sends)...")
    first_after = None
    empty_start = empty_end = None
    deadline = mono() + 25.0
    while mono() < deadline:
        pids = scan_apple_pids()
        ids = [p["idProduct"] for p in pids]
        if not ids:
            if empty_start is None:
                empty_start = mono()
                timeline.append({"utc": utc_now(), "event": "bus_empty"})
        else:
            if empty_start is not None and empty_end is None:
                empty_end = mono()
                timeline.append(
                    {
                        "utc": utc_now(),
                        "event": "bus_back",
                        "gap_s": empty_end - empty_start,
                        "pids": [f"0x{x:04x}" for x in ids],
                    }
                )
            if first_after is None and ids:
                # accept first appearance after go; prefer change or after gap
                first_after = {
                    "utc": utc_now(),
                    "pids": [f"0x{x:04x}" for x in ids],
                    "devices": pids,
                }
                # wait a bit more if still only same and no empty yet
                if empty_start is not None or mono() - go_mono > 0.3:
                    timeline.append({"utc": utc_now(), "event": "first_reconnect", **first_after})
                    break
        time.sleep(0.05)

    # Extra settle
    time.sleep(1.0)
    watcher.stop()
    (OUT / "usb_watch.json").write_text(json.dumps(watcher.events, indent=2) + "\n")

    # Postflight with TIMEOUT (avoid infinite IRecv hang)
    post = {"utc": utc_now(), "usb_apple": scan_apple_pids(), "error": None}
    try:
        # bounded find
        irecv2 = IRecv(ecid=ECID, timeout=15)
        post.update(
            {
                "mode": str(irecv2.mode),
                "mode_name": getattr(irecv2.mode, "name", None),
                "device_info": dict(irecv2._device_info),
                "ap_nonce": irecv2.ap_nonce.hex() if irecv2.ap_nonce else None,
                "sep_nonce": irecv2.sep_nonce.hex() if irecv2.sep_nonce else None,
                "hardware_model": irecv2.hardware_model,
            }
        )
        # capture serial strings quickly
        try:
            d = usb.core.find(idVendor=0x05AC, idProduct=irecv2.mode.value)
            if d is not None:
                raw = bytes(d.ctrl_transfer(0x80, 6, 0x0100, 0, 18, 2000))
                lang = bytes(d.ctrl_transfer(0x80, 6, 0x0300, 0, 4, 2000))
                langid = lang[2] | (lang[3] << 8)
                iSer = raw[16]
                probe = bytes(d.ctrl_transfer(0x80, 6, 0x0300 | iSer, langid, 2, 2000))
                s = bytes(d.ctrl_transfer(0x80, 6, 0x0300 | iSer, langid, probe[0], 2000))
                serial = "".join(chr(s[i]) for i in range(2, len(s), 2) if i + 1 < len(s) and s[i + 1] == 0)
                post["serial_string"] = serial
                (OUT / "post_string_serial.txt").write_text(serial + "\n")
                iProd = raw[15]
                probe = bytes(d.ctrl_transfer(0x80, 6, 0x0300 | iProd, langid, 2, 2000))
                s = bytes(d.ctrl_transfer(0x80, 6, 0x0300 | iProd, langid, probe[0], 2000))
                product = "".join(chr(s[i]) for i in range(2, len(s), 2) if i + 1 < len(s) and s[i + 1] == 0)
                post["product_string"] = product
                (OUT / "post_device_descriptor.bin").write_bytes(raw)
        except Exception as e:
            post["descriptor_err"] = str(e)
    except Exception as e:
        post["error"] = str(e)

    (OUT / "postflight.json").write_text(json.dumps(post, indent=2, default=str) + "\n")
    timeline.append({"utc": utc_now(), "event": "postflight", "post": post})

    # stage inference
    srtg = (post.get("device_info") or {}).get("SRTG")
    mode_name = post.get("mode_name") or ""
    if srtg:
        stage = "SecureROM-like (unexpected)"
    elif "RECOVERY" in mode_name.upper() or "Recovery" in str(post.get("mode")):
        stage = "iBEC-or-iBSS-Recovery (SRTG absent; after go → infer iBEC if reconnect ok)"
        if post.get("error") is None and post.get("device_info") is not None:
            stage = "iBEC (inferred): Recovery USB, no SRTG, after personalized iBEC+go"
    else:
        stage = "unknown"

    summary = {
        "result": "DONE" if post.get("error") is None else "DONE_WITH_POST_ISSUES",
        "pre": {
            "stage": "iBSS",
            "pid": "0x1281",
            "NONC": pre["ap_nonce"],
            "SNON": pre["sep_nonce"],
            "SRTG": pre["device_info"].get("SRTG"),
            "SRNM": pre["device_info"].get("SRNM"),
        },
        "tss": tss_meta,
        "ibec_len": pers_meta["len"],
        "send": send_stats,
        "go_utc": go_utc,
        "usb_gap_s": (empty_end - empty_start) if (empty_start and empty_end) else None,
        "first_after_go": first_after,
        "post": {
            "stage_inference": stage,
            "mode": post.get("mode"),
            "pids": post.get("usb_apple"),
            "NONC": post.get("ap_nonce"),
            "SNON": post.get("sep_nonce"),
            "device_info": post.get("device_info"),
            "serial_string": post.get("serial_string"),
            "product_string": post.get("product_string"),
            "error": post.get("error"),
        },
        "nonce_compare": {
            "NONC_unchanged": pre["ap_nonce"] == post.get("ap_nonce"),
            "SNON_unchanged": pre["sep_nonce"] == post.get("sep_nonce"),
        },
        "stopped_after_ibec_go": True,
        "no_further_components": True,
        "identity": identity,
    }
    (OUT / "report_summary.json").write_text(json.dumps(summary, indent=2, default=str) + "\n")
    (OUT / "timeline.json").write_text(json.dumps(timeline, indent=2, default=str) + "\n")
    log.info("DONE — stopped after iBEC+go. stage=%s", stage)
    return 0


if __name__ == "__main__":
    sys.exit(main())
