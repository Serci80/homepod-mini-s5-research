#!/usr/bin/env python3
"""Can host produce AudioAccessory/tvOS dev profiles? Correlate install blockers."""
from __future__ import annotations

import json
import plistlib
import subprocess
from datetime import datetime, timezone
from pathlib import Path

UDID = "00008006-001C83020C03402E"
PROFILE_ROOTS = (
    Path.home() / "Library/Developer/Xcode/UserData/Provisioning Profiles",
    Path.home() / "Library/MobileDevice/Provisioning Profiles",
)

LOCKDOWN_KEYS = (
    "ActivationState",
    "BrickState",
    "DeveloperMode",
    "ProductType",
    "ProductVersion",
    "BuildVersion",
    "PairRecordProtectionClass",
)


def idevice_kv(udid: str, key: str) -> str:
    p = subprocess.run(["ideviceinfo", "-u", udid, "-k", key], capture_output=True, text=True, timeout=12)
    return (p.stdout or p.stderr).strip() if p.returncode == 0 else f"err"


def scan_profiles(udid: str) -> dict:
    tvos, ios, other = [], [], []
    for root in PROFILE_ROOTS:
        if not root.is_dir():
            continue
        for path in root.glob("*.mobileprovision"):
            proc = subprocess.run(["security", "cms", "-D", "-i", str(path)], capture_output=True)
            if proc.returncode:
                continue
            pl = plistlib.loads(proc.stdout)
            platforms = [str(x) for x in (pl.get("Platform") or [])]
            devs = pl.get("ProvisionedDevices") or []
            row = {
                "name": pl.get("Name"),
                "uuid": pl.get("UUID"),
                "platforms": platforms,
                "udid_match": udid in devs,
                "app_id": (pl.get("Entitlements") or {}).get("application-identifier"),
            }
            if "tvOS" in platforms or "appletvos" in str(platforms).lower():
                tvos.append(row)
            elif "iOS" in platforms:
                ios.append(row)
            else:
                other.append(row)
    return {
        "tvos_profiles": tvos,
        "ios_with_udid_count": sum(1 for r in ios if r["udid_match"]),
        "ios_samples": [r for r in ios if r["udid_match"]][:5],
        "total_scanned": len(tvos) + len(ios) + len(other),
    }


def devicectl_snapshot() -> dict:
    import tempfile

    out = Path(tempfile.mkstemp(suffix=".json")[1])
    try:
        p = subprocess.run(
            ["xcrun", "devicectl", "device", "info", "details", "--device", UDID, "--json-output", str(out)],
            capture_output=True,
            text=True,
            timeout=45,
        )
        if p.returncode != 0:
            return {"error": (p.stderr or p.stdout)[:500]}
        data = json.loads(out.read_text())
        dev = data.get("result", data.get("device", data))
        dprops = dev.get("deviceProperties") or {}
        hprops = dev.get("hardwareProperties") or {}
        return {
            "developerModeStatus": dprops.get("developerModeStatus"),
            "ddiServicesAvailable": dprops.get("ddiServicesAvailable"),
            "platform": hprops.get("platform"),
            "supportedDeviceFamilies": hprops.get("supportedDeviceFamilies"),
            "rootFileSystemIsWritable": dprops.get("rootFileSystemIsWritable"),
            "deviceType": hprops.get("deviceType"),
            "marketingName": hprops.get("marketingName"),
        }
    except (json.JSONDecodeError, OSError) as e:
        return {"error": str(e)}
    finally:
        out.unlink(missing_ok=True)


def xcode_platforms() -> list[str]:
    base = Path("/Applications/Xcode.app/Contents/Developer/Platforms")
    if not base.is_dir():
        return []
    return sorted(p.name for p in base.iterdir() if p.is_dir())


def main() -> int:
    import argparse

    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()

    lockdown = {k: idevice_kv(UDID, k) for k in LOCKDOWN_KEYS}
    profiles = scan_profiles(UDID)
    dc = devicectl_snapshot()

    can_generate = {
        "xcode_has_appletvos_sdk": "AppleTVOS.platform" in xcode_platforms(),
        "host_has_tvos_provisioning_profile": len(profiles["tvos_profiles"]) > 0,
        "homepod_in_ios_team_profile": profiles["ios_with_udid_count"] > 0,
        "interpretation": (
            "Apple maps AudioAccessory5,1 to tvOS SDK (devicectl). Team wildcard profiles "
            "list iOS/xrOS/visionOS only — tvOS/App Store distribution profiles are a "
            "separate portal path; automatic 'iOS Team Provisioning Profile' may not "
            "satisfy installd on AudioAccessory."
        ),
    }

    blockers = []
    if lockdown.get("ActivationState") == "Unactivated":
        blockers.append({"id": "H-C1", "field": "ActivationState", "status": "BEWIESEN", "note": "Unactivated — Archiv: activated H0KFT hatte installation_proxy 0"})
    if lockdown.get("BrickState") == "true":
        blockers.append({"id": "H-C2", "field": "BrickState", "status": "BEWIESEN", "note": "BrickState true — Setup/Activation-Pfad unvollständig"})
    if not profiles["tvos_profiles"] and profiles["ios_with_udid_count"] > 0:
        blockers.append({
            "id": "H-P1",
            "field": "ProvisioningPlatform",
            "status": "BEWIESEN (Host)",
            "note": "UDID in iOS-Wildcard, kein tvOS-Profil — Plattform-Mismatch HYPOTHESE für IX/LS",
        })

    report = {
        "schema": "luna.audioaccessory_provisioning_research.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "udid": UDID,
        "lockdown": lockdown,
        "devicectl": dc,
        "profiles": profiles,
        "xcode_platforms": xcode_platforms(),
        "can_generate_on_host": can_generate,
        "install_blocker_hypotheses": blockers,
        "recommended_next_lab_steps": [
            "LunaProbe metadata: UIDeviceFamily [3,5], CFBundleSupportedPlatforms AppleTVOS, arm64e (wie LUNAExecProbe)",
            "Portal: explicit tvOS Development profile for UDID (not only iOS wildcard)",
            "devicectl install app once with tvOS-shaped bundle — compare error to InstallCoordination",
            "Optional setup/activate bench only if user approves (reversible policy change)",
        ],
        "no_blind_install": "Use ix_session_diagnostic.py only after metadata/profile change",
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({
        "wrote": str(args.out),
        "tvos_profiles": len(profiles["tvos_profiles"]),
        "brick": lockdown.get("BrickState"),
        "activation": lockdown.get("ActivationState"),
    }, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())