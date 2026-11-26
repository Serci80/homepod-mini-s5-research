#!/usr/bin/env python3
"""Phase 2: Inventory dev/test surfaces not yet proven for own-code execution."""
from __future__ import annotations

import asyncio
import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path

UDID_PREFIX = "00008006"
TUNNEL = ("127.0.0.1", 49151)
OUT_DEFAULT = Path(__file__).resolve().parent / "first_execution_runs/phase2_dev_surface.json"

PRIOR_PROBED = {
    "launchapplication": "widerlegt für own bundles (10002)",
    "spawnexecutable": "widerlegt (ActionError 5)",
    "devicectl install": "widerlegt Profil 0xe800800d",
    "dvt ProcessControl.launch": "widerlegt DTX",
    "debugserverproxy lldb": "widerlegt handshake timeout",
}

UNPROBED_CANDIDATES = [
    ("developer dvt xcuitest", ["python3", "-m", "pymobiledevice3", "developer", "dvt", "xcuitest", "--help"]),
    ("developer accessibility", ["python3", "-m", "pymobiledevice3", "developer", "accessibility", "--help"]),
    ("developer dvt launch", ["python3", "-m", "pymobiledevice3", "developer", "dvt", "launch", "--help"]),
]


async def rsd_dev_services(udid_prefix: str) -> list[dict]:
    from pymobiledevice3.tunneld.api import get_tunneld_devices

    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith(udid_prefix)), None)
    if not rsd:
        return []
    peer = rsd.peer_info or {}
    svcs = peer.get("Services") or {}
    rows = []
    keys = ("test", "xctest", "automation", "debug", "lldb", "shell", "replay", "install", "spawn", "launch")
    for name in sorted(svcs.keys() if isinstance(svcs, dict) else []):
        if not any(k in name.lower() for k in keys):
            continue
        feats = [str(x) for x in (rsd.get_service_features(name) or [])]
        rows.append({"service": name, "features": feats})
    await rsd.close()
    return rows


def cli_help_probes() -> list[dict]:
    out = []
    for label, cmd in UNPROBED_CANDIDATES:
        p = subprocess.run(cmd, capture_output=True, text=True, timeout=45)
        blob = (p.stdout or "") + (p.stderr or "")
        out.append({
            "label": label,
            "cmd": cmd,
            "rc": p.returncode,
            "mentions_test_bundle": "xctest" in blob.lower() or "test bundle" in blob.lower(),
            "help_tail": blob[-1500:],
        })
    return out


def main() -> int:
    import argparse

    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, default=OUT_DEFAULT)
    args = ap.parse_args()

    dev_services = asyncio.run(rsd_dev_services(UDID_PREFIX))
    probes = cli_help_probes()

    report = {
        "schema": "luna.phase2_dev_surface.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "prior_probed_summary": PRIOR_PROBED,
        "rsd_dev_services": dev_services,
        "cli_surface_probes": probes,
        "assessment": {
            "xcuitest_path": {
                "status": "HYPOTHESE",
                "note": "Requires XCTest runner bundle on device — still gated by install/signing like LunaProbe.",
                "own_code_executed": "NEIN",
            },
            "dvt_launch": {
                "status": "WIDERLEGT_EXPECTED",
                "note": "Parallel to ProcessControl; not retried on device without new entitlement.",
                "own_code_executed": "NEIN",
            },
            "new_exec_surface_found": False,
        },
        "smallest_new_test": "If tvOS profile exists: XCTest host runs *our* signed minimal test — else blocked at install.",
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({"wrote": str(args.out), "dev_services": len(dev_services), "own_code": "NEIN"}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())