#!/usr/bin/env python3
"""Korreliert attempt3-Komponenten mit USB-PID und optional SSD-Archiv — keine 2-GB-Behauptung."""
from __future__ import annotations

import argparse
import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path

DEFAULT_SSD = Path(
    "/Volumes/Install macOS Monterey/from_Desktop_2026-09-15/"
    "HomePod_Recovery_Research/artifacts/t8006_ramdisk_handoff_001/report_summary_merged.json"
)


def gate_pid() -> str | None:
    p = subprocess.run(
        ["python3", str(Path(__file__).resolve().parents[2] / "scripts/homepod_recovery_tools/homepod_dfu_gate_check.py")],
        capture_output=True,
        text=True,
    )
    for line in (p.stdout or "").splitlines():
        if "PID=" in line:
            part = line.split("PID=", 1)[1].split()[0]
            return part
    return None


def sum_components(report: dict) -> int:
    total = 0
    for c in report.get("components") or []:
        total += int(c.get("len") or 0)
    return total


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--attempt3-report", type=Path, required=True)
    ap.add_argument("--mapper-report", type=Path)
    ap.add_argument("--ssd-archive", type=Path, default=DEFAULT_SSD)
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    bench = json.loads(args.attempt3_report.read_text())
    out: dict = {
        "schema": "luna.usb_transfer_correlator.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "usb_pid_now": gate_pid(),
        "attempt3_result": bench.get("result"),
        "component_bytes_total": sum_components(bench),
        "components": [
            {"name": c.get("name"), "len": c.get("len"), "sha256_prefix": (c.get("sha256") or "")[:16]}
            for c in bench.get("components") or []
        ],
        "timing": bench.get("timing", {}).get("duration_1281_to_12ac_s"),
        "epistemik_2gb_limit": "not_documented",
        "mode_note": "0x1281=iBoot upload path; 0x12AC=RestoreOS; restored=port62078",
    }
    if args.mapper_report and args.mapper_report.is_file():
        m = json.loads(args.mapper_report.read_text())
        out["restored_data_types"] = m.get("data_types_seen")
        out["restored_stop"] = m.get("stop_reason")
    if args.ssd_archive.is_file():
        arch = json.loads(args.ssd_archive.read_text())
        out["ssd_archive_ref"] = {
            "path": str(args.ssd_archive),
            "after_pid": arch.get("after_usb", {}).get("PID"),
            "note": arch.get("after_usb", {}).get("iBoot"),
            "ramdisk_runs_ok": any(
                c.get("name") == "RestoreRamDisk" and c.get("ok") for c in arch.get("components_sent_all_runs") or []
            ),
        }
    args.out.write_text(json.dumps(out, indent=2), encoding="utf-8")
    print(json.dumps({"wrote": str(args.out), "pid": out["usb_pid_now"], "sum_mb": round(out["component_bytes_total"] / 1e6, 2)}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())