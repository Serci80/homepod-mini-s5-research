#!/usr/bin/env python3
"""Offline string scan of restore-FS and DDI binaries for CoreDevice launch policy hints."""
from __future__ import annotations

import argparse
import json
import re
import subprocess
from datetime import datetime, timezone
from pathlib import Path

NEEDLES = (
    "SoundBoard",
    "HomePodCannedDemo",
    "launchapplication",
    "LaunchApplication",
    "com.apple.coredevice",
    "dtappserviced",
    "10002",
    "Developer",
    "terminateExisting",
    "processToken",
)


def scan_binary(path: Path, limit: int = 40) -> dict:
    p = subprocess.run(["strings", "-a", str(path)], capture_output=True, text=True, errors="replace")
    lines = p.stdout.splitlines()
    hits = [ln for ln in lines if any(n.lower() in ln.lower() for n in NEEDLES)]
    return {"path": str(path), "size": path.stat().st_size, "hit_count": len(hits), "hits": hits[:limit]}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("binaries", nargs="*", type=Path)
    ap.add_argument("--ipsw-extract-root", type=Path, help="Scan libexec + select frameworks")
    args = ap.parse_args()

    targets: list[Path] = list(args.binaries)
    if args.ipsw_extract_root:
        root = args.ipsw_extract_root
        for rel in [
            "usr/libexec/debugserver",
            "System/Library/PrivateFrameworks/DVTInstrumentsServices.framework/DVTInstrumentsServices",
        ]:
            p = next(root.rglob(Path(rel).name), None)
            if p and p.is_file():
                targets.append(p)

    # DDI caches (read-only)
    for pat in [
        Path.home() / ".pymobiledevice3",
        Path("/Library/Developer/DeveloperDiskImages/tvOS_DDI"),
    ]:
        if pat.exists():
            for name in ("dtappserviced", "DTServiceHub", "CoreDevice"):
                found = list(pat.rglob(name))[:3]
                targets.extend([p for p in found if p.is_file()])

    seen = set()
    rows = []
    for t in targets:
        if not t.is_file() or str(t) in seen:
            continue
        seen.add(str(t))
        try:
            rows.append(scan_binary(t))
        except OSError:
            continue

    report = {
        "schema": "luna.launch_policy_strings.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "needles": NEEDLES,
        "binaries": rows,
        "summary": {
            "soundboard_mentions": sum(1 for r in rows for h in r["hits"] if "SoundBoard" in h),
            "canned_demo_mentions": sum(1 for r in rows for h in r["hits"] if "CannedDemo" in h or "HomePodCanned" in h),
        },
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps(report["summary"], indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())