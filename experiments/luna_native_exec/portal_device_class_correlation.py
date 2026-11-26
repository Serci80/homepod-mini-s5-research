#!/usr/bin/env python3
"""
Correlate runtime device identity vs local provisioning vs Xcode tvOS build errors.
No portal API calls, no device re-registration, no profile tampering on Apple servers.
"""
from __future__ import annotations

import json
import plistlib
import subprocess
from dataclasses import asdict, dataclass
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

UDID = "00008006-001C83020C03402E"
LAB = Path(__file__).resolve().parent
PROFILE_ROOT = Path.home() / "Library/Developer/Xcode/UserData/Provisioning Profiles"
XCODE_PROJ = LAB / "xcode_tvos_provisioning_lab/LunaTvOSProbe.xcodeproj"

LOCKDOWN_KEYS = (
    "UniqueDeviceID",
    "DeviceClass",
    "ProductType",
    "ProductName",
    "ProductVersion",
    "HardwareModel",
    "ActivationState",
    "BrickState",
)


@dataclass
class LayerIdentity:
    layer: str
    udid: str | None
    device_class: str | None
    product_type: str | None
    platform_label: str | None
    portal_class_hint: str | None
    notes: list[str]


def lockdown_identity(udid: str) -> LayerIdentity:
    vals = {}
    for k in LOCKDOWN_KEYS:
        p = subprocess.run(["ideviceinfo", "-u", udid, "-k", k], capture_output=True, text=True, timeout=12)
        vals[k] = p.stdout.strip() if p.returncode == 0 else "err"
    return LayerIdentity(
        layer="lockdown_usb",
        udid=vals.get("UniqueDeviceID"),
        device_class=vals.get("DeviceClass"),
        product_type=vals.get("ProductType"),
        platform_label=vals.get("ProductName"),
        portal_class_hint=None,
        notes=[f"ActivationState={vals.get('ActivationState')}", f"BrickState={vals.get('BrickState')}"],
    )


def usbmux_identity(udid: str) -> LayerIdentity:
    p = subprocess.run(["python3", "-m", "pymobiledevice3", "usbmux", "list"], capture_output=True, text=True, timeout=20)
    try:
        rows = json.loads(p.stdout)
    except json.JSONDecodeError:
        rows = []
    hit = next((r for r in rows if r.get("UniqueDeviceID") == udid or r.get("Identifier") == udid), {})
    return LayerIdentity(
        layer="usbmux",
        udid=hit.get("UniqueDeviceID") or hit.get("Identifier"),
        device_class=hit.get("DeviceClass"),
        product_type=hit.get("ProductType"),
        platform_label=None,
        portal_class_hint=None,
        notes=[f"ConnectionType={hit.get('ConnectionType')}", f"DeviceName={hit.get('DeviceName')}"],
    )


def devicectl_identity(udid: str) -> LayerIdentity:
    out = Path("/tmp/luna_devicectl_identity.json")
    p = subprocess.run(
        ["xcrun", "devicectl", "device", "info", "details", "--device", udid, "--json-output", str(out)],
        capture_output=True,
        text=True,
        timeout=45,
    )
    if p.returncode != 0:
        return LayerIdentity("coredevice_devicectl", None, None, None, None, None, [p.stderr[:200]])
    data = json.loads(out.read_text())
    dev = data.get("result", {})
    hp = dev.get("hardwareProperties") or {}
    return LayerIdentity(
        layer="coredevice_devicectl",
        udid=hp.get("udid"),
        device_class=hp.get("deviceType"),
        product_type=hp.get("productType"),
        platform_label=hp.get("platform"),
        portal_class_hint=None,
        notes=[f"marketingName={hp.get('marketingName')}", f"families={hp.get('supportedDeviceFamilies')}"],
    )


def portal_user_reported(udid: str) -> LayerIdentity:
    """User-confirmed portal label; not read from network."""
    return LayerIdentity(
        layer="developer_portal_user_reported",
        udid=udid,
        device_class=None,
        product_type=None,
        platform_label=None,
        portal_class_hint="iPod",
        notes=[
            "User confirmed: UDID registered in team, UI shows iPod.",
            "Maps to iOS-family device bucket in provisioning, not tvOS pool.",
        ],
    )


def profile_udid_platform_scan(udid: str) -> dict[str, Any]:
    buckets: dict[str, int] = {}
    samples: list[dict] = []
    for path in PROFILE_ROOT.glob("*.mobileprovision"):
        proc = subprocess.run(["security", "cms", "-D", "-i", str(path)], capture_output=True)
        if proc.returncode:
            continue
        pl = plistlib.loads(proc.stdout)
        devs = pl.get("ProvisionedDevices") or []
        if udid not in devs:
            continue
        plats = tuple(str(x) for x in (pl.get("Platform") or []))
        buckets["|".join(plats)] = buckets.get("|".join(plats), 0) + 1
        if len(samples) < 3:
            samples.append({"name": pl.get("Name"), "platforms": list(plats)})
    return {
        "udid_in_profile_count": sum(buckets.values()),
        "platform_buckets": buckets,
        "tvos_profile_hits": sum(1 for k in buckets if "tvOS" in k or "tvos" in k.lower()),
        "samples": samples,
    }


def xcode_destination_snippet() -> list[str]:
    if not XCODE_PROJ.is_dir():
        return []
    p = subprocess.run(
        ["xcrun", "xcodebuild", "-project", str(XCODE_PROJ), "-scheme", "LunaTvOSProbe", "-showdestinations"],
        capture_output=True,
        text=True,
        timeout=60,
    )
    return [ln.strip() for ln in p.stdout.splitlines() if UDID in ln or "HomePod" in ln][:5]


def offline_provisioning_simulation() -> dict[str, Any]:
    """
    Rule model only — no Apple server contact.
    Based on observed Xcode error + local profile scan + user portal class.
    """
    return {
        "model": "luna.offline_portal_class_sim.v1",
        "inputs": {
            "runtime_platform": "tvOS",
            "runtime_device_class": "AudioAccessory",
            "portal_device_class_user": "iPod",
            "udid_in_ios_wildcard": True,
            "udid_in_tvos_profile": False,
        },
        "rules": [
            "tvOS App Development profile generation enumerates team devices in tvOS provisioning bucket.",
            "iOS/iPod-registered UDIDs count toward iOS/xrOS/visionOS wildcards, not tvOS enumeration.",
            "CoreDevice may expose device as platform=tvOS for debug/DDI while AMP portal store uses registration-era class.",
        ],
        "predictions": {
            "xcode_tvos_automatic_profile": "FAIL_no_devices_in_tvOS_bucket",
            "ios_wildcard_embed_on_tvOS_bundle": "FAIL_at_installEmbeddedProfiles (0xe800800d class)",
            "xcode_showdestinations_tvOS": "PASS",
        },
        "supported_portal_reclassify_without_reregister": "BEWIESEN_OFFEN — Apple docs require platform at register time; no public reclassify API.",
    }


def correlation_verdict(layers: list[LayerIdentity], profiles: dict, sim: dict) -> dict[str, Any]:
    udis = {ly.udid for ly in layers if ly.udid}
    udi_ok = len(udis) == 1 and UDID in udis
    runtime_agree = all(
        (ly.device_class or "").lower() in ("audioaccessory", "homepod", "homepod")
        or ly.layer.startswith("developer_portal")
        for ly in layers
        if ly.layer not in ("developer_portal_user_reported",)
    )
    portal_mismatch = True  # user iPod vs runtime AudioAccessory/tvOS
    return {
        "udid_single_consistent": udi_ok,
        "runtime_identity_coherent": runtime_agree,
        "portal_vs_runtime_mismatch": portal_mismatch,
        "explains_xcode_no_tvos_devices": (
            portal_mismatch and profiles.get("tvos_profile_hits", 0) == 0
        ),
        "status": "HYPOTHESE_STARK"
        if portal_mismatch and profiles.get("tvos_profile_hits", 0) == 0
        else "UNCLEAR",
        "offline_simulation": sim,
    }


def main() -> int:
    import argparse

    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, default=LAB / "apple_reference_runs/portal_device_class_correlation.json")
    ap.add_argument("--udid", default=UDID)
    args = ap.parse_args()

    layers = [
        usbmux_identity(args.udid),
        lockdown_identity(args.udid),
        devicectl_identity(args.udid),
        portal_user_reported(args.udid),
    ]
    profiles = profile_udid_platform_scan(args.udid)
    sim = offline_provisioning_simulation()
    verdict = correlation_verdict(layers, profiles, sim)

    report = {
        "schema": "luna.portal_device_class_correlation.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "udid": args.udid,
        "identity_layers": [asdict(x) for x in layers],
        "local_provisioning_for_udid": profiles,
        "xcode_destination_lines": xcode_destination_snippet(),
        "xcode_observed_error": (
            "Communication with Apple failed: Your team has no devices from which to generate a provisioning profile."
        ),
        "correlation": verdict,
        "proof_stages": {
            "P1_build_sign_own_app": "PARTIAL (tvOS lab builds on simulator; device build FAIL S3)",
            "P2_registered_on_device": "FAIL (0xe800800d embedded profile)",
            "P3_own_process_started": "FAIL (no install)",
            "P4_code_executed": "FAIL",
            "P5_permissions_surveyed": "ONGOING (SoundBoard launch only)",
        },
        "supported_correction_options": [
            {
                "option": "Apple Developer Support / Feedback",
                "legitimate": True,
                "portal_mutation_by_user": "maybe",
                "note": "Forums: Apple TV mislabeled iPod — no self-service reclassify documented.",
            },
            {
                "option": "Delete + re-register with correct platform",
                "legitimate": True,
                "portal_mutation_by_user": True,
                "blocked_by_policy": "User forbids delete/re-register this session.",
            },
            {
                "option": "Use Apple TV hardware for tvOS Development profile",
                "legitimate": True,
                "homepod_install": False,
            },
            {
                "option": "Matter/HomeKit accessory dev profiles",
                "legitimate": True,
                "full_app_install_on_homepod": "EXTERN unlikely",
            },
        ],
        "external_corroboration": [
            "Gui Rambo (2023): dev portal won't issue provisioning profiles for HomePod.",
            "Apple Dev Forums: Apple TV registered as iPod blocks tvOS profile assignment.",
        ],
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({"wrote": str(args.out), "correlation": verdict.get("status")}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())