#!/usr/bin/env python3
"""Align LunaProbe.app with tvOS/AudioAccessory metadata (UIDeviceFamily 3+5, AppleTVOS platform)."""
from __future__ import annotations

import plistlib
import shutil
import subprocess
import sys
from pathlib import Path

LAB = Path(__file__).resolve().parent
DEFAULT_APP = LAB / "minimal_probe_app" / "LunaProbe.app"
TEMPLATE = LAB / "artifacts" / "LUNAExecProbe.app" / "Info.plist"
ENT = LAB / "minimal_probe_app" / "tvos_probe_entitlements.plist"
IDENTITY = "Apple Development: corrado-vr6@gmx.at (VL6Y843S28)"


def main() -> int:
    import argparse

    ap = argparse.ArgumentParser()
    ap.add_argument("--app", type=Path, default=DEFAULT_APP)
    ap.add_argument("--bundle", default="com.luna.processwatch01")
    args = ap.parse_args()
    app = args.app
    info = app / "Info.plist"
    pl = plistlib.loads(info.read_bytes()) if info.is_file() else {}
    if TEMPLATE.is_file():
        ref = plistlib.loads(TEMPLATE.read_bytes())
        for k in ("CFBundleSupportedPlatforms", "UIDeviceFamily", "LSRequiresIPhoneOS", "UIRequiredDeviceCapabilities"):
            if k in ref:
                pl[k] = ref[k]
    pl["CFBundleIdentifier"] = args.bundle
    pl["MinimumOSVersion"] = "27.0"
    info.write_bytes(plistlib.dumps(pl))
    if not ENT.parent.exists():
        ENT.parent.mkdir(parents=True)
    if not ENT.is_file():
        ENT.write_text(
            plistlib.dumps({
                "application-identifier": f"46K2W84UUM.{args.bundle}",
                "com.apple.developer.team-identifier": "46K2W84UUM",
                "get-task-allow": True,
            }).decode(),
            encoding="utf-8",
        )
    exe = app / (pl.get("CFBundleExecutable") or "LunaProbe")
    prov = None
    from lib.provisioning_hunt import best_profile_bytes

    blob, meta = best_profile_bytes("00008006-001C83020C03402E", args.bundle)
    if blob:
        (app / "embedded.mobileprovision").write_bytes(blob)
        prov = meta
    subprocess.check_call([
        "codesign", "--force", "--sign", IDENTITY, "--entitlements", str(ENT),
        "--timestamp=none", str(exe),
    ])
    subprocess.check_call(["codesign", "--force", "--sign", IDENTITY, "--timestamp=none", str(app)])
    print(plistlib.dumps(pl).decode())
    if prov:
        print("profile", prov.name, prov.platforms)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())