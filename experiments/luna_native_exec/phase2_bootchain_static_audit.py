#!/usr/bin/env python3
"""Phase 2: DFU/boot chain static audit for t8006 — no device exploit."""
from __future__ import annotations

import json
import re
import subprocess
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT_DEFAULT = Path(__file__).resolve().parent / "first_execution_runs/phase2_bootchain_static.json"

# Public knowledge + repo docs — tri-state per layer
LAYERS = ("dfu_usb_identify", "bootrom_exploit", "payload_execution_os")


def ingest_repo_evidence() -> dict:
    paths = [
        ROOT / "docs/current/USBLITER8_HOMEPOD_BRIDGE.md",
        ROOT / "hardware/lunapod/usbliter8/README.md",
        ROOT / "experiments/s5_soft_dfu_correlation/20261125_081850_admin/RESULT.md",
    ]
    notes = []
    for p in paths:
        if not p.is_file():
            continue
        text = p.read_text(encoding="utf-8", errors="replace")
        notes.append({
            "path": str(p),
            "has_1227_admin_vdm": "0x1227" in text and "macvdmtool" in text,
            "has_usbliter8_t8006": bool(re.search(r"0x8006|t8006", text, re.I)),
            "pongo_mention": "pongo" in text.lower(),
            "checkm8_mention": "checkm8" in text.lower(),
        })
    return {"repo_sources": notes}


def benchmark_table() -> list[dict]:
    """Compare projects by implemented chip support (literature/repo, not live flash)."""
    return [
        {
            "project": "checkm8 (classic)",
            "chips_implemented": "A5–A11 family (public); S5/t8006 not in classic scope",
            "dfu_identify_t8006": "UNKNOWN_on_mac_host",
            "exploit_t8006": "WIDERLEGT_classic",
            "own_payload_on_bench_os": "NEIN",
            "own_code_executed": "NEIN",
        },
        {
            "project": "PongoOS",
            "chips_implemented": "checkra1n companion; tied to checkm8-capable SoCs",
            "dfu_identify_t8006": "via DFU if in pwned DFU",
            "exploit_t8006": "NICHT_NACHGEWIESEN_in_repo",
            "own_payload_on_bench_os": "NEIN_without_exploit_chain",
            "own_code_executed": "NEIN",
        },
        {
            "project": "usbliter8",
            "chips_implemented": "A12, S4/S5 class per papers; dispatch 0x8006 → t8020_t8006_exploit_run (amcrypto)",
            "dfu_identify_t8006": "BEWIESEN_if_USB_0x1227",
            "exploit_t8006": "HYPOTHESE_STARK (pub) + HW_RP2350",
            "own_payload_on_bench_os": "NEIN (requires DFU + Pico, not done here)",
            "own_code_executed": "NEIN",
        },
        {
            "project": "macvdmtool dfu (Admin VDM)",
            "chips_implemented": "Platform VDM on USB-C Mac",
            "dfu_identify_t8006": "BEWIESEN_20261125 (CPID 0x8006, USB 0x1227)",
            "exploit_t8006": "N/A (mode entry only)",
            "own_payload_on_bench_os": "NEIN",
            "own_code_executed": "NEIN",
        },
    ]


def live_usb_snapshot() -> dict:
    row = {"mode": "unknown", "idProduct_dec": None, "idProduct_hex": None}
    p = subprocess.run(["ioreg", "-p", "IOUSB", "-w0", "-l"], capture_output=True, text=True, timeout=30)
    for ln in p.stdout.splitlines():
        if "HomePod" in ln and "idProduct" in ln:
            m = re.search(r'"idProduct"\s*=\s*(\d+)', ln)
            if m:
                row["idProduct_dec"] = int(m.group(1))
                row["idProduct_hex"] = hex(int(m.group(1)))
                row["mode"] = "booted_os" if int(m.group(1)) == 0x12B0 else "other"
            break
    p2 = subprocess.run(["irecovery", "-q"], capture_output=True, text=True, timeout=8)
    row["irecovery_connected"] = p2.returncode == 0
    row["irecovery_tail"] = (p2.stderr or p2.stdout)[-200:]
    return row


def main() -> int:
    import argparse

    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, default=OUT_DEFAULT)
    args = ap.parse_args()

    report = {
        "schema": "luna.phase2_bootchain_static.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "bench_soc": "t8006 / CPID 0x8006 / AudioAccessory5,1",
        "layer_definitions": {
            "dfu_usb_identify": "USB PID 0x1227 + irecovery CPID visible",
            "bootrom_exploit": "checkm8-class USB race or usbliter8 succeeds",
            "payload_execution_os": "Arbitrary test code runs on AP under our control",
        },
        "comparison": benchmark_table(),
        "repo_evidence": ingest_repo_evidence(),
        "live_usb": live_usb_snapshot(),
        "phase2_verdict": {
            "dfu_reachable_consumer_mac": "BEWIESEN_mit_Admin_VDM (historisch); HEUTE BootedOS 0x12B0",
            "exploit_to_pwned_dfu": "OFFEN (usbliter8 + RP2350, not executed)",
            "pongo_boot_custom_payload": "NICHT_NACHGEWIESEN",
            "first_code_via_bootchain_today": "NEIN",
        },
        "next_tests_with_approval": [
            "Reversible: macvdmtool dfu + descriptor capture only (then reboot) — still NEIN until payload",
            "RP2350 usbliter8 on 0x1227 window — hardware lab, Freigabe",
            "Post-pwn: whether Ramdisk ssh allows *our* binary vs vendor forensic stack only",
        ],
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({"wrote": str(args.out), "first_code": report["phase2_verdict"]["first_code_via_bootchain_today"]}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())