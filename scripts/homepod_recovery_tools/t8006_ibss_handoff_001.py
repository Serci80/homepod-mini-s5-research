#!/usr/bin/env python3
"""
T8006_IBSS_HANDOFF_001 — official SecureROM-DFU → personalized iBSS only.

Stops after iBSS transfer. Does not send iBEC or later stages.
"""
from __future__ import annotations

import binascii
import json
import logging
import math
import os
import struct
import sys
import threading
import time
from datetime import datetime, timezone
from pathlib import Path

import usb.core
import usb.util
from ipsw_parser.ipsw import IPSW
from tqdm import trange

from pymobiledevice3.exceptions import PyMobileDevice3Exception
from pymobiledevice3.irecv import IRECV_TRANSFER_SIZE_DFU, IRecv, Mode, USB_TIMEOUT
from pymobiledevice3.restore.device import Device
from pymobiledevice3.restore.recovery import Recovery
from pymobiledevice3.restore.base_restore import Behavior

PREPARE_ONLY = os.environ.get("T8006_PREPARE_ONLY") == "1"
OUT = Path(
    "/Users/<USER>/Desktop/HomePod_Recovery_Research/artifacts/"
    + ("t8006_ibss_prepare_26_6_current" if PREPARE_ONLY else "t8006_ibss_handoff_001")
)
IPSW_PATH = Path(
    "/Users/<USER>/Library/iTunes/HomePod Software Updates/"
    "AudioAccessory5,1_26.6_23L773_Restore.ipsw"
)
ECID = int(__import__("os").environ.get("HOMEPOD_ECID", "0"), 0)  # set HOMEPOD_ECID=<YOUR_ECID>
APPLE_VID = 0x05AC

logging.basicConfig(level=logging.INFO, format="%(asctime)s %(levelname)s %(message)s")
log = logging.getLogger("ibss_handoff")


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
                        "raw": pids,
                    }
                )
                last = pids
            time.sleep(0.05)


def instrumented_send_buffer(irecv: IRecv, buf: bytes, timeline: list[dict]) -> dict:
    """DFU-only send mirroring pymobiledevice3.irecv.IRecv.send_buffer with logging."""
    packet_size = IRECV_TRANSFER_SIZE_DFU
    assert irecv.mode == Mode.DFU_MODE

    stats = {
        "payload_len": len(buf),
        "packet_size": packet_size,
        "chunks": [],
        "getstatus_samples": [],
        "first_dnload_utc": None,
        "first_dnload_mono": None,
        "finish_utc": None,
        "finish_mono": None,
        "reset_utc": None,
        "reset_mono": None,
    }

    # GETSTATE before upload (library does this)
    t_gs = mono()
    response = irecv.ctrl_transfer(0xA1, 5, data_or_wLength=1)
    state = response[0]
    timeline.append({"utc": utc_now(), "mono": t_gs, "event": "GETSTATE_pre", "bState": int(state)})
    if state == 2:
        pass
    elif state == 10:
        # Would CLRSTATUS — refuse in this mission path
        raise PyMobileDevice3Exception("DFU ERROR before upload — aborting without CLRSTATUS")
    else:
        raise PyMobileDevice3Exception(f"Unexpected DFU state {state} before upload — no ABORT issued")

    crc = -1
    num_packets = math.ceil(len(buf) / packet_size)
    stats["num_packets"] = num_packets

    for _offset in trange(0, len(buf), packet_size, dynamic_ncols=True):
        chunk = buf[_offset : _offset + packet_size]
        packet_index = _offset // packet_size
        is_last = _offset + packet_size >= len(buf)

        if stats["first_dnload_utc"] is None:
            stats["first_dnload_utc"] = utc_now()
            stats["first_dnload_mono"] = mono()
            timeline.append(
                {
                    "utc": stats["first_dnload_utc"],
                    "mono": stats["first_dnload_mono"],
                    "event": "DNLOAD_first",
                    "wValue": packet_index,
                    "len": len(chunk),
                }
            )

        t_dn = mono()
        if is_last:
            crc = binascii.crc32(buf, crc)
            dfu_xbuf = bytearray([0xFF, 0xFF, 0xFF, 0xFF, 0xAC, 0x05, 0x00, 0x01, 0x55, 0x46, 0x44, 0x10])
            crc = binascii.crc32(dfu_xbuf, crc)
            crc_chunk = dfu_xbuf + struct.pack("<I", crc)
            if len(chunk) + 16 > packet_size:
                irecv.ctrl_transfer(0x21, 1, wValue=packet_index, wIndex=0, data_or_wLength=chunk)
                irecv.ctrl_transfer(0x21, 1, wValue=packet_index, wIndex=0, data_or_wLength=crc_chunk)
                xfer_len = len(chunk) + len(crc_chunk)
            else:
                irecv.ctrl_transfer(0x21, 1, wValue=packet_index, wIndex=0, data_or_wLength=chunk + crc_chunk)
                xfer_len = len(chunk) + len(crc_chunk)
        else:
            irecv.ctrl_transfer(0x21, 1, wValue=packet_index, wIndex=0, data_or_wLength=chunk)
            xfer_len = len(chunk)

        # Official DFU: GETSTATUS after each DNLOAD until bState==5 (dfuDNLOAD-IDLE)
        st = None
        for _try in range(40):
            st = irecv.ctrl_transfer(0xA1, 3, data_or_wLength=6)
            b_state = int(st[4]) if len(st) >= 5 else -1
            if b_state == 5:
                break
            time.sleep(0.05)
        else:
            raise PyMobileDevice3Exception(
                f"GETSTATUS never reached dfuDNLOAD-IDLE after packet {packet_index}: {bytes(st).hex() if st is not None else None}"
            )

        if packet_index in (0, num_packets // 2, num_packets - 1) or is_last:
            stats["getstatus_samples"].append(
                {
                    "packet_index": packet_index,
                    "utc": utc_now(),
                    "raw_hex": bytes(st).hex(),
                    "bStatus": int(st[0]),
                    "bState": int(st[4]),
                    "bwPollTimeout": int(st[1]) | (int(st[2]) << 8) | (int(st[3]) << 16),
                }
            )

        stats["chunks"].append(
            {
                "index": packet_index,
                "offset": _offset,
                "len": xfer_len,
                "is_last": is_last,
                "t_mono": t_dn,
                "post_bState": int(st[4]),
            }
        )

    # Wait status == 5 then Finish (same as library)
    timeline.append({"utc": utc_now(), "mono": mono(), "event": "wait_status_5_begin"})
    while irecv.status != 5:
        time.sleep(0.05)
    timeline.append({"utc": utc_now(), "mono": mono(), "event": "status_5_reached", "status": int(irecv.status)})

    stats["finish_utc"] = utc_now()
    stats["finish_mono"] = mono()
    irecv.ctrl_transfer(0x21, 1, wValue=num_packets, wIndex=0)  # ZLP / NOTIFY_FINISH
    timeline.append(
        {
            "utc": stats["finish_utc"],
            "mono": stats["finish_mono"],
            "event": "DNLOAD_FINISH_ZLP",
            "wValue": num_packets,
        }
    )

    for _ in range(2):
        _ = irecv.status

    stats["reset_utc"] = utc_now()
    stats["reset_mono"] = mono()
    timeline.append({"utc": stats["reset_utc"], "mono": stats["reset_mono"], "event": "USB_RESET"})
    # Official DFU finish includes bus reset; then wait for reconnect without sending more images
    try:
        irecv._device.reset()
    except Exception as e:
        timeline.append({"utc": utc_now(), "event": "USB_RESET_exc", "error": str(e)})

    return stats


def main() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    timeline: list[dict] = []
    report: dict = {"started_utc": utc_now(), "ipsw": str(IPSW_PATH), "ecid": hex(ECID)}

    # --- Preflight ---
    log.info("Connecting IRecv ECID=%s", hex(ECID))
    irecv = IRecv(ecid=ECID)
    pre = {
        "mode": str(irecv.mode),
        "mode_name": getattr(irecv.mode, "name", None),
        "device_info": dict(irecv._device_info),
        "ap_nonce": irecv.ap_nonce.hex() if irecv.ap_nonce else None,
        "sep_nonce": irecv.sep_nonce.hex() if irecv.sep_nonce else None,
        "product_type": getattr(irecv, "product_type", None),
        "hardware_model": irecv.hardware_model,
        "usb_apple": scan_apple_pids(),
        "utc": utc_now(),
    }
    (OUT / "preflight.json").write_text(json.dumps(pre, indent=2) + "\n")
    timeline.append({"utc": utc_now(), "event": "preflight", "pre": pre})

    if irecv.mode != Mode.DFU_MODE:
        log.error("Not in DFU mode: %s", irecv.mode)
        return 2
    if not any(x["idProduct"] == 0x1227 for x in pre["usb_apple"]):
        log.error("PID 0x1227 not seen on bus")
        return 2

    # ROM-DFU tickets: try Erase then Update across available IPSWs.
    # Never mix iBSS from 26.5 with the 26.6 iBEC/RestoreOS chain.
    IPSW_CANDIDATES = [
        Path("/Users/<USER>/Library/iTunes/HomePod Software Updates/AudioAccessory5,1_26.6_23L773_Restore.ipsw"),
    ]
    BEHAVIORS = [Behavior.Erase, Behavior.Update]

    last_err = None
    recovery = None
    ipsw = None
    identity = None
    tss = None
    personalized = None
    tss_meta = None

    import asyncio

    for ipsw_path in IPSW_CANDIDATES:
        if not ipsw_path.exists():
            continue
        for BEHAVIOR in BEHAVIORS:
            log.info("Trying IPSW %s behavior=%s", ipsw_path.name, BEHAVIOR)
            try:
                ipsw = IPSW.create_from_path(str(ipsw_path))
                device = Device(irecv=irecv)

                async def _make_recovery(ipsw_=ipsw, device_=device, behavior_=BEHAVIOR):
                    return Recovery(ipsw_, device_, behavior=behavior_)

                recovery = asyncio.run(_make_recovery())
                bi_info = recovery.build_identity["Info"]
                ibss_manifest = recovery.build_identity["Manifest"]["iBSS"]
                identity = {
                    "ipsw": str(ipsw_path),
                    "ProductVersion": ipsw.build_manifest.product_version,
                    "ProductBuildVersion": ipsw.build_manifest.product_build_version,
                    "DeviceClass": bi_info.get("DeviceClass"),
                    "RestoreBehavior": bi_info.get("RestoreBehavior"),
                    "Variant": bi_info.get("Variant"),
                    "iBSS_Path": ibss_manifest["Info"]["Path"],
                    "iBSS_Personalize": ibss_manifest["Info"].get("Personalize"),
                    "iBSS_BuildString": ibss_manifest.get("BuildString"),
                }
                (OUT / "build_identity.json").write_text(json.dumps(identity, indent=2, default=str) + "\n")
                timeline.append({"utc": utc_now(), "event": "build_identity", "identity": identity})
                log.info("BuildIdentity: %s", identity)

                log.info("Requesting TSS / ApImg4Ticket for current NONC...")
                t_tss0 = mono()

                async def _tss_and_personalize(recovery_=recovery):
                    tss_resp = await recovery_.fetch_tss_record()
                    data = await recovery_.get_personalized_data("iBSS", tss=recovery_.tss)
                    return tss_resp, data

                tss, personalized = asyncio.run(_tss_and_personalize())
                t_tss1 = mono()
                ticket = tss.get("ApImg4Ticket")
                tss_meta = {
                    "ipsw": str(ipsw_path),
                    "behavior": str(BEHAVIOR),
                    "duration_s": t_tss1 - t_tss0,
                    "has_ApImg4Ticket": ticket is not None,
                    "ApImg4Ticket_len": len(ticket) if ticket else 0,
                    "keys": sorted(list(tss.keys()))[:40],
                }
                (OUT / "tss_meta.json").write_text(json.dumps(tss_meta, indent=2) + "\n")
                if ticket:
                    (OUT / "ApImg4Ticket.der").write_bytes(ticket)
                timeline.append({"utc": utc_now(), "event": "tss_ok", "meta": tss_meta})
                log.info("TSS OK ticket_len=%s via %s %s", tss_meta["ApImg4Ticket_len"], ipsw_path.name, BEHAVIOR)
                break
            except Exception as e:
                last_err = e
                log.warning("TSS/identity failed for %s %s: %s", ipsw_path.name, BEHAVIOR, e)
                timeline.append(
                    {
                        "utc": utc_now(),
                        "event": "tss_fail",
                        "ipsw": str(ipsw_path),
                        "behavior": str(BEHAVIOR),
                        "error": str(e),
                    }
                )
                recovery = None
                continue
        if personalized is not None:
            break

    if personalized is None:
        log.error("All IPSW TSS attempts failed: %s", last_err)
        (OUT / "timeline.json").write_text(json.dumps(timeline, indent=2, default=str) + "\n")
        return 4

    (OUT / "iBSS.b520.personalized.img4").write_bytes(personalized)
    head = personalized[:16]
    pers_meta = {
        "len": len(personalized),
        "head_hex": head.hex(),
        "contains_IM4P": b"IM4P" in personalized[:64] or personalized[:4] in (b"IMG4", b"IM4P"),
    }
    (OUT / "personalized_meta.json").write_text(json.dumps(pers_meta, indent=2) + "\n")
    timeline.append({"utc": utc_now(), "event": "personalized_ibss", "meta": pers_meta})
    log.info("Personalized iBSS %d bytes", len(personalized))
    if not pers_meta["contains_IM4P"]:
        log.warning("Unexpected personalize header %s — continuing if length>0", head.hex())

    if PREPARE_ONLY:
        report.update(
            {
                "finished_utc": utc_now(),
                "prepare_only": True,
                "pre_nonc": pre["ap_nonce"],
                "pre_snon": pre["sep_nonce"],
                "identity": identity,
                "tss_meta": tss_meta,
                "personalized_meta": pers_meta,
                "usb_send_performed": False,
            }
        )
        timeline.append({"utc": utc_now(), "event": "prepare_only_stop_before_usb_send"})
        (OUT / "timeline.json").write_text(json.dumps(timeline, indent=2, default=str) + "\n")
        (OUT / "report_summary.json").write_text(json.dumps(report, indent=2, default=str) + "\n")
        log.info("PREPARE-ONLY complete — no USB payload sent")
        return 0

    # --- USB watch + send ---
    watcher = UsbWatcher()
    watcher.start()
    timeline.append({"utc": utc_now(), "event": "usb_watch_start"})

    log.info("Sending personalized iBSS ONLY (no iBEC)...")
    try:
        send_stats = instrumented_send_buffer(irecv, personalized, timeline)
    except Exception as e:
        watcher.stop()
        timeline.append({"utc": utc_now(), "event": "send_failed", "error": str(e)})
        (OUT / "timeline.json").write_text(json.dumps(timeline, indent=2, default=str) + "\n")
        log.exception("send failed")
        return 3

    (OUT / "send_stats.json").write_text(json.dumps(send_stats, indent=2, default=str) + "\n")
    timeline.append({"utc": utc_now(), "event": "send_complete", "num_packets": send_stats.get("num_packets")})

    # --- Observe gap / reconnect (no further images) ---
    log.info("Observing reenumeration (no further sends)...")
    gap_start = mono()
    first_reconnect = None
    saw_empty = False
    empty_start = None
    empty_end = None
    deadline = mono() + 30.0
    while mono() < deadline:
        pids = scan_apple_pids()
        ids = [p["idProduct"] for p in pids]
        if not ids:
            if not saw_empty:
                saw_empty = True
                empty_start = mono()
                timeline.append({"utc": utc_now(), "mono": empty_start, "event": "bus_no_apple_device"})
        else:
            if saw_empty and empty_end is None:
                empty_end = mono()
                timeline.append(
                    {
                        "utc": utc_now(),
                        "mono": empty_end,
                        "event": "bus_apple_back",
                        "pids": [f"0x{x:04x}" for x in ids],
                        "gap_s": (empty_end - empty_start) if empty_start else None,
                    }
                )
            if first_reconnect is None and (0x1227 in ids or 0x1281 in ids or 0x12AC in ids or 0x12B0 in ids):
                # after reset, any reappearance counts; prefer non-empty after gap
                if saw_empty or mono() - gap_start > 0.2:
                    first_reconnect = {
                        "utc": utc_now(),
                        "mono": mono(),
                        "pids": [f"0x{x:04x}" for x in ids],
                        "devices": pids,
                    }
                    timeline.append({"utc": utc_now(), "event": "first_reconnect", **first_reconnect})
                    break
        time.sleep(0.05)

    watcher.stop()
    (OUT / "usb_watch.json").write_text(json.dumps(watcher.events, indent=2) + "\n")

    # --- irecovery -q after ---
    time.sleep(0.5)
    post = {"utc": utc_now(), "error": None}
    try:
        irecv2 = IRecv(ecid=ECID)
        post.update(
            {
                "mode": str(irecv2.mode),
                "device_info": dict(irecv2._device_info),
                "ap_nonce": irecv2.ap_nonce.hex() if irecv2.ap_nonce else None,
                "sep_nonce": irecv2.sep_nonce.hex() if irecv2.sep_nonce else None,
                "hardware_model": irecv2.hardware_model,
                "usb_apple": scan_apple_pids(),
            }
        )
    except Exception as e:
        post["error"] = str(e)
        post["usb_apple"] = scan_apple_pids()
    (OUT / "postflight.json").write_text(json.dumps(post, indent=2, default=str) + "\n")
    timeline.append({"utc": utc_now(), "event": "postflight", "post": post})

    report.update(
        {
            "finished_utc": utc_now(),
            "pre_nonc": pre["ap_nonce"],
            "pre_snon": pre["sep_nonce"],
            "post_nonc": post.get("ap_nonce"),
            "post_snon": post.get("sep_nonce"),
            "empty_gap_s": (empty_end - empty_start) if (empty_start and empty_end) else None,
            "first_reconnect": first_reconnect,
            "send_num_packets": send_stats.get("num_packets"),
            "payload_len": send_stats.get("payload_len"),
            "identity": identity,
            "tss_meta": tss_meta,
        }
    )
    (OUT / "timeline.json").write_text(json.dumps(timeline, indent=2, default=str) + "\n")
    (OUT / "report_summary.json").write_text(json.dumps(report, indent=2, default=str) + "\n")
    log.info("DONE — stopped after iBSS. Summary written.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
