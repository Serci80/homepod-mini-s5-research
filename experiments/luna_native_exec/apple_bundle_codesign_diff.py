#!/usr/bin/env python3
"""Compare codesign + entitlements of two .app bundles (host IPSW extract or local paths)."""
from __future__ import annotations

import argparse
import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path


def inspect_app(app_dir: Path) -> dict:
    app_dir = app_dir.resolve()
    info = app_dir / "Info.plist"
    exe_name = None
    if info.is_file():
        import plistlib

        pl = plistlib.loads(info.read_bytes())
        exe_name = pl.get("CFBundleExecutable")
    exe = app_dir / (exe_name or app_dir.stem)
    if not exe.is_file():
        for child in app_dir.iterdir():
            if child.is_file() and child.suffix in ("", ".dylib"):
                exe = child
                break
    row = {"app": str(app_dir), "executable": str(exe) if exe.is_file() else None}
    if not exe.is_file():
        row["error"] = "no executable"
        return row
    cs = subprocess.run(["codesign", "-d", "--verbose=4", str(exe)], capture_output=True, text=True)
    ent = subprocess.run(["codesign", "-d", "--entitlements", ":-", str(exe)], capture_output=True, text=True)
    row["codesign_verbose"] = (cs.stderr or cs.stdout)[-2500:]
    row["entitlements_xml"] = (ent.stdout or "")[:8000]
    row["cd_hash_line"] = next(
        (ln for ln in (cs.stderr or cs.stdout).splitlines() if "CDHash" in ln and "=" in ln), None
    )
    return row


def diff_keys(a: str, b: str) -> dict:
  only_a, only_b, diff = set(), set(), {}
  # very light entitlements diff on xml lines containing key
  import re

  keys_a = set(re.findall(r"<key>([^<]+)</key>", a))
  keys_b = set(re.findall(r"<key>([^<]+)</key>", b))
  return {"entitlements_only_left": sorted(keys_a - keys_b), "entitlements_only_right": sorted(keys_b - keys_a)}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--left", type=Path, required=True, help="e.g. SoundBoard.app")
    ap.add_argument("--right", type=Path, required=True, help="e.g. HomePodCannedDemo.app")
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    left = inspect_app(args.left)
    right = inspect_app(args.right)
    report = {
        "schema": "luna.apple_bundle_codesign_diff.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "left": left,
        "right": right,
        "entitlements_diff": diff_keys(left.get("entitlements_xml", ""), right.get("entitlements_xml", "")),
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({"wrote": str(args.out), "entitlements_diff": report["entitlements_diff"]}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())