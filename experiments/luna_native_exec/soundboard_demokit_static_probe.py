#!/usr/bin/env python3
"""Offline SoundBoard ↔ HomePodCannedDemo / DemoKit linkage from 24K157 extract."""
from __future__ import annotations

import json
import plistlib
import subprocess
from datetime import datetime, timezone
from pathlib import Path

DEFAULT_ROOT = Path(__file__).resolve().parent / "apple_reference_runs/ipsw_24K157_extract/24K157__AudioAccessory5,1"
NEEDLES = (
    "HomePodCannedDemo",
    "HomePodChannelDemoKit",
    "CannedDemo",
    "FrontBoard",
    "launchapplications",
    "FBSSystemService",
    "BSProcessHandle",
    "xpc",
    "XPC",
    "bundle",
    "dlopen",
    "NSExtension",
)


def strings_hits(path: Path, limit: int = 60) -> list[str]:
    if not path.is_file():
        return []
    p = subprocess.run(["strings", "-a", str(path)], capture_output=True, text=True, errors="replace")
    lines = [ln for ln in p.stdout.splitlines() if any(n in ln for n in NEEDLES)]
    return lines[:limit]


def otool_L(path: Path) -> list[str]:
    if not path.is_file():
        return []
    p = subprocess.run(["otool", "-L", str(path)], capture_output=True, text=True)
    return [ln.strip() for ln in p.stdout.splitlines() if "Demo" in ln or "FrontBoard" in ln or "Board" in ln][:30]


def entitlements(path: Path) -> dict:
    p = subprocess.run(["codesign", "-d", "--entitlements", ":-", str(path)], capture_output=True)
    if p.returncode != 0:
        return {"error": (p.stderr or b"").decode()[:200]}
    try:
        return plistlib.loads(p.stdout)
    except Exception as e:
        return {"error": str(e)}


def main() -> int:
    import argparse

    ap = argparse.ArgumentParser()
    ap.add_argument("--root", type=Path, default=DEFAULT_ROOT)
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    base = args.root / "System/Library/CoreServices"
    paths = {
        "SoundBoard": base / "SoundBoard.app/SoundBoard",
        "HomePodCannedDemo": base / "HomePodCannedDemo.app/HomePodCannedDemo",
        "DemoKit": base / "HomePodCannedDemo.app/Frameworks/HomePodChannelDemoKit.framework/HomePodChannelDemoKit",
    }
    report = {
        "schema": "luna.soundboard_demokit_static.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "root": str(args.root),
        "binaries": {},
        "cross_refs": {},
    }
    all_strings: dict[str, list[str]] = {}
    for name, path in paths.items():
        all_strings[name] = strings_hits(path)
        report["binaries"][name] = {
            "path": str(path),
            "exists": path.is_file(),
            "string_hits": all_strings[name],
            "link_hits": otool_L(path),
            "entitlements_subset": {k: entitlements(path).get(k) for k in (
                "com.apple.frontboard.launchapplications",
                "com.apple.private.security.container-required",
                "com.apple.private.tcc.allow",
            ) if isinstance(entitlements(path), dict)},
        }
    sb_set = set(all_strings["SoundBoard"])
    demo_set = set(all_strings["HomePodCannedDemo"])
    kit_set = set(all_strings["DemoKit"])
    report["cross_refs"] = {
        "SoundBoard_mentions_CannedDemo": any("CannedDemo" in s for s in sb_set),
        "SoundBoard_mentions_DemoKit": any("DemoKit" in s or "ChannelDemo" in s for s in sb_set),
        "Demo_mentions_SoundBoard": any("SoundBoard" in s for s in demo_set),
        "shared_needles": sorted(sb_set & demo_set)[:25],
    }
    sb_ent = entitlements(paths["SoundBoard"])
    demo_ent = entitlements(paths["HomePodCannedDemo"])
    report["entitlements_diff"] = {
        "soundboard_has_frontboard_launch": bool(sb_ent.get("com.apple.frontboard.launchapplications")),
        "demo_has_frontboard_launch": bool(demo_ent.get("com.apple.frontboard.launchapplications")),
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({
        "wrote": str(args.out),
        "sb_fblaunch": report["entitlements_diff"]["soundboard_has_frontboard_launch"],
        "sb_mentions_demo": report["cross_refs"]["SoundBoard_mentions_CannedDemo"],
    }, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())