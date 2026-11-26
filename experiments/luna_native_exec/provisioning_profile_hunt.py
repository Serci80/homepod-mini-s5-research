#!/usr/bin/env python3
"""Analyze host provisioning profiles for HomePod bench UDID + bundle; optional embed into .app."""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

LAB = Path(__file__).resolve().parent
if str(LAB) not in sys.path:
    sys.path.insert(0, str(LAB))

from lib.provisioning_hunt import (  # noqa: E402
    DEFAULT_SEARCH_ROOTS,
    best_profile_bytes,
    embed_profile_in_app,
    scan_profiles,
)

DEFAULT_UDID = "00008006-001C83020C03402E"
DEFAULT_BUNDLE = "com.luna.processwatch01"


def sign_app(app_dir: Path, identity: str, entitlements: Path | None) -> None:
    exe = app_dir / (app_dir.stem if (app_dir / app_dir.stem).is_file() else "LunaProbe")
    if not exe.is_file():
        for child in app_dir.iterdir():
            if child.is_file() and not child.suffix:
                exe = child
                break
    args = ["codesign", "--force", "--sign", identity, "--timestamp=none"]
    if entitlements and entitlements.is_file():
        args += ["--entitlements", str(entitlements)]
    args.append(str(exe))
    subprocess.check_call(args)
    subprocess.check_call(["codesign", "--force", "--sign", identity, "--timestamp=none", str(app_dir)])


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--udid", default=DEFAULT_UDID)
    ap.add_argument("--bundle", default=DEFAULT_BUNDLE)
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--embed-app", type=Path, help="Copy best profile into this .app and re-sign")
    ap.add_argument("--profile", type=Path, help="Force this .mobileprovision")
    ap.add_argument("--identity", default="Apple Development: corrado-vr6@gmx.at (VL6Y843S28)")
    ap.add_argument("--entitlements", type=Path)
    ap.add_argument("--top", type=int, default=15)
    args = ap.parse_args()

    ranked = scan_profiles(args.udid, args.bundle, DEFAULT_SEARCH_ROOTS)
    best_bytes, best_row = best_profile_bytes(args.udid, args.bundle)
    chosen_path: Path | None = Path(args.profile) if args.profile else None
    if chosen_path is None and best_row:
        chosen_path = Path(best_row.path)

    report = {
        "schema": "luna.provisioning_hunt.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "udid": args.udid,
        "bundle_id": args.bundle,
        "search_roots": [str(p) for p in DEFAULT_SEARCH_ROOTS],
        "top_matches": [r.as_brief() for r in ranked[: args.top]],
        "recommended": best_row.as_brief() if best_row else None,
        "audioos_specific_found": any("Audio" in r.name for r in ranked),
        "platform_note": "Host profiles are iOS/xrOS/visionOS only; HomePod UDID present in team wildcard.",
    }

    embed_result = None
    if args.embed_app and chosen_path:
        embed_profile_in_app(args.embed_app, chosen_path)
        sign_app(args.embed_app, args.identity, args.entitlements)
        embed_result = {
            "app": str(args.embed_app),
            "embedded_from": str(chosen_path),
            "profile_uuid": report.get("recommended", {}).get("uuid"),
        }
        report["embed"] = embed_result

    if best_bytes and chosen_path:
        report["profile_bytes_sha256_prefix"] = __import__("hashlib").sha256(chosen_path.read_bytes()).hexdigest()[:16]

    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({"wrote": str(args.out), "recommended": report.get("recommended"), "embed": embed_result}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())