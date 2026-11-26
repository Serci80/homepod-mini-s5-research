#!/usr/bin/env python3
"""
Hypothesis H-PROJECTSET: com.apple.coredevice.feature may expose projectsetinstall
for XCTest/automation roots — distinct from installapp/installroot schema errors seen so far.
"""
from __future__ import annotations

import argparse
import asyncio
import json
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.core_device.app_service import AppServiceService
from pymobiledevice3.tunneld.api import get_tunneld_devices

TUNNEL = ("127.0.0.1", 49151)
UDID_PREFIX = "00008006"

# Advertised on peer; action name from dtappserviced strings (not yet invoked in repo).
CANDIDATES = (
    "com.apple.coredevice.feature.projectsetinstall",
    "com.apple.coredevice.action.projectsetinstall",
    "com.apple.coredevice.feature.installroot",
)


async def main_async() -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if getattr(r, "udid", "").startswith(UDID_PREFIX)), None)
    if not rsd:
        return {"error": "no_rsd", "classification": "Beobachtung"}
    peer = getattr(rsd, "peer_info", None) or {}
    svc = peer.get("Services") or {}
    appsvc_feats = []
    if isinstance(svc, dict):
        ent = svc.get("com.apple.coredevice.appservice") or {}
        appsvc_feats = list((ent.get("Properties") or {}).get("Features") or [])

    report = {
        "schema": "luna.projectset_install_probe.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "own_code_executed": "NEIN",
        "advertised_features": [f for f in appsvc_feats if "project" in f.lower() or "root" in f.lower()],
        "attempts": [],
        "epistemik": {
            "beobachtung": [],
            "hypothese": "ProjectSet path registers test bundles without full installapp profile gate",
            "grenze": None,
            "offen": [],
        },
    }

    stubs = (
        {},
        {"projectPath": {"relative": "/tmp"}},
        {"bundleIdentifiers": ["com.luna.research.tvosprobe"]},
        {"rootPoint": {"relative": "developer"}, "automation": True},
    )

    try:
        async with AppServiceService(rsd) as appsvc:
            for feat in CANDIDATES:
                if feat not in appsvc_feats and "feature" in feat:
                    report["attempts"].append({
                        "feature": feat,
                        "skipped": True,
                        "reason": "not_in_service_feature_list",
                    })
                    continue
                for i, args in enumerate(stubs):
                    row = {"feature": feat, "stub_i": i, "args": args}
                    try:
                        row["response"] = await appsvc.invoke(feat, args)
                        row["ok"] = True
                    except Exception as e:
                        err = str(e)
                        row["ok"] = False
                        row["error"] = err[:600]
                        if "not a known feature" in err.lower() or "unknown feature" in err.lower():
                            row["classification"] = "FEATURE_UNKNOWN"
                        elif "cannot be performed" in err.lower():
                            row["classification"] = "POLICY_5"
                        elif "Expected to find key" in err:
                            row["classification"] = "SCHEMA_GAP"
                        else:
                            row["classification"] = "OTHER"
                    report["attempts"].append(row)
    finally:
        await rsd.close()

    classes = {a.get("classification") for a in report["attempts"] if a.get("classification")}
    if "FEATURE_UNKNOWN" in classes:
        report["epistemik"]["beobachtung"].append(
            "projectset feature name may be internal-only; not exported in RSD feature list"
        )
    if any(a.get("ok") for a in report["attempts"]):
        report["epistemik"]["grenze"] = None
    else:
        report["epistemik"]["offen"].append("Exact XPC feature id für ProjectSetInstall aus Xcode/CoreDevice Swift")
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    report = asyncio.run(main_async())
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps({
        "wrote": str(args.out),
        "any_ok": any(a.get("ok") for a in report.get("attempts", [])),
        "epistemik": report.get("epistemik"),
    }, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())