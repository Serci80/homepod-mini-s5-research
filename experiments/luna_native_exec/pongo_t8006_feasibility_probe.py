#!/usr/bin/env python3
"""Offline feasibility: PongoOS/checkm8 vs S5 t8006 HomePod mini — no device boot."""
from __future__ import annotations

import json
import re
import subprocess
from datetime import datetime, timezone
from pathlib import Path

# Known public checkm8 CPIDs (Pongo/checkra1n family) — verify from local strings if repo present
T8006 = 0x8006
T8006_DEC = 32774  # lockdown ChipID


def local_usbliter8_hint() -> dict:
    doc = Path("/Users/serci/homepod-mini-s5-research/docs/current/USBLITER8_HOMEPOD_BRIDGE.md")
    if not doc.is_file():
        return {}
    text = doc.read_text(encoding="utf-8", errors="replace")
    return {
        "doc": str(doc),
        "mentions_t8006": "t8006" in text or "0x8006" in text,
        "mentions_pongo": "pongo" in text.lower(),
        "excerpt": [ln for ln in text.splitlines() if re.search(r"8006|pongo|checkm8", ln, re.I)][:12],
    }


def pymobiledevice3_usbmux() -> dict:
    p = subprocess.run(["python3", "-m", "pymobiledevice3", "usbmux", "list"], capture_output=True, text=True, timeout=20)
    rows = json.loads(p.stdout) if p.returncode == 0 else []
    hp = next((r for r in rows if "AudioAccessory" in str(r.get("ProductType", ""))), {})
    return {"connected": bool(hp), "product": hp.get("ProductType"), "mode": "normal_os"}


def main() -> int:
    import argparse

    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()

    report = {
        "schema": "luna.pongo_t8006_feasibility.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "bench_chipid_lockdown": T8006_DEC,
        "bench_cpid_hex": hex(T8006),
        "checkm8_classic_scope": {
            "status": "WIDERLEGT_für_FIRST_CODE_ohne_Exploit",
            "note": "checkm8 targets A5–A11 style DFU race; S5/t8006 is SEP-applied AP SoC on HomePod mini — not ipod classic boot chain.",
        },
        "pongoos_support_t8006": {
            "status": "NICHT_NACHGEWIESEN",
            "note": "No evidence in repo that upstream PongoOS boots t8006; usbliter8 maps CPID 0x8006 in DFU identify — that is USB/ROM stage, not arbitrary code exec on running audioOS.",
        },
        "usbliter8_doc": local_usbliter8_hint(),
        "device_now": pymobiledevice3_usbmux(),
        "first_code_via_pongo": {
            "own_code_executed": "NEIN",
            "blocker": "Requires DFU + exploit chain + user approval for irreversible boot path; not demonstrated on bench today.",
        },
        "smallest_next_test_if_approved": "Identify-only DFU mode entry on bench USB (no flash) + capture USB descriptors; still not FIRST CODE EXECUTION.",
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({"wrote": str(args.out), "pongo_t8006": report["pongoos_support_t8006"]["status"]}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())