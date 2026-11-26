#!/usr/bin/env python3
"""
Offline CFW lab (NO device flash): analyze 24K157 BuildManifest, simulate LunaProbe FS inject.
Stages: (1) file in image, (2) integrity deps, (3) device accept, (4) process run — separate.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import plistlib
import shutil
import subprocess
from datetime import datetime, timezone
from pathlib import Path

DEFAULT_IPSW = Path(
    "/Users/serci/Library/Group Containers/K36BKF7T3D.group.com.apple.configurator/"
    "Library/Caches/Firmware/AudioAccessory5,1_27.2.1_24K157_Restore.ipsw"
)
LAB_ROOT = Path(__file__).resolve().parent / "cfw_lab_runs"
PROBE_APP = Path(__file__).resolve().parent / "minimal_probe_app" / "LunaProbe.app"


def sha256_file(p: Path) -> str:
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def analyze_manifest(manifest: Path) -> dict:
    bm = plistlib.loads(manifest.read_bytes())
    identities = []
    for i, bi in enumerate(bm.get("BuildIdentities", [])):
        info = bi.get("Info", {})
        manifest_keys = sorted((bi.get("Manifest") or {}).keys())
        os_entry = (bi.get("Manifest") or {}).get("OS", {})
        identities.append(
            {
                "index": i,
                "Variant": info.get("Variant"),
                "RecoveryVariant": info.get("RecoveryVariant"),
                "manifest_key_count": len(manifest_keys),
                "has_OS": "OS" in (bi.get("Manifest") or {}),
                "OS_Info_keys": list((os_entry.get("Info") or {}).keys()) if isinstance(os_entry, dict) else None,
                "notable_manifest_keys": [
                    k for k in manifest_keys if k in ("OS", "KernelCache", "RestoreRamDisk", "Ap,TrustedExecutionMonitor", "Ap,SystemVolumeCanonicalMetadata", "Cryptex1,SystemOS", "Cryptex1,AppOS")
                ],
            }
        )
    return {
        "ProductBuildVersion": bm.get("ProductBuildVersion"),
        "ProductVersion": bm.get("ProductVersion"),
        "manifest_sha256": hashlib.sha256(manifest.read_bytes()).hexdigest(),
        "identity_count": len(identities),
        "identities": identities,
    }


def inject_probe(fs_staging: Path, probe: Path) -> dict:
    """Copy LunaProbe into staged FS (offline only)."""
    dest_dir = fs_staging / "Applications" / "LunaProbe.app"
    if dest_dir.exists():
        shutil.rmtree(dest_dir)
    shutil.copytree(probe, dest_dir)
    exe = dest_dir / "LunaProbe"
    return {
        "injected_path": str(dest_dir.relative_to(fs_staging)),
        "bytes": sum(f.stat().st_size for f in dest_dir.rglob("*") if f.is_file()),
        "sha256_executable": sha256_file(exe) if exe.is_file() else None,
    }


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--ipsw", type=Path, default=DEFAULT_IPSW)
    ap.add_argument("--out", type=Path)
    ap.add_argument("--inject", action="store_true", help="Copy LunaProbe into extracted FS staging if present")
    ap.add_argument("--fs-root", type=Path, help="Existing ipsw extract FS root (e.g. …/24K157__AudioAccessory5,1)")
    args = ap.parse_args()

    stamp = datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
    out = args.out or (LAB_ROOT / stamp)
    out.mkdir(parents=True, exist_ok=True)

    report: dict = {
        "schema": "luna.cfw_ipsw_lab.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "ipsw": str(args.ipsw),
        "ipsw_sha256_prefix": sha256_file(args.ipsw)[:16] if args.ipsw.is_file() else None,
        "device_flash_performed": False,
        "success_criteria_mapping": {
            "stage1_file_in_image": "inject --fs-root + optional repack (not done here)",
            "stage2_integrity_checks": "OS Manifest + TrustCache + AMFI + personalized restore",
            "stage3_device_accepts": "requires TSS + restore + boot — NOT in this tool",
            "stage4_luna_process": "requires runtime — NOT in this tool",
        },
    }

    if not args.ipsw.is_file():
        report["error"] = "ipsw missing"
        (out / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
        print(json.dumps(report, indent=2))
        return 1

    # Extract BuildManifest only (fast)
    extract_dir = out / "extract"
    extract_dir.mkdir(exist_ok=True)
    subprocess.run(
        ["/opt/homebrew/bin/ipsw", "extract", str(args.ipsw), "--pattern", r"BuildManifest\.plist", "-o", str(extract_dir)],
        check=True,
        capture_output=True,
    )
    manifest = next(extract_dir.rglob("BuildManifest.plist"), None)
    if manifest:
        shutil.copy2(manifest, out / "BuildManifest.plist")
        report["manifest_analysis"] = analyze_manifest(manifest)

    # Trust cache hash list (offline)
    tc_dir = out / "trustcache"
    tc_dir.mkdir(exist_ok=True)
    tcp = subprocess.run(
        ["/opt/homebrew/bin/ipsw", "fw", "tc", str(args.ipsw), "-o", str(tc_dir)],
        capture_output=True,
        text=True,
    )
    report["trustcache_exit"] = tcp.returncode
    report["trustcache_stderr_tail"] = (tcp.stderr or "")[-500:]

    if args.inject and args.fs_root and args.fs_root.is_dir() and PROBE_APP.is_dir():
        staging = out / "fs_staging"
        if staging.exists():
            shutil.rmtree(staging)
        shutil.copytree(args.fs_root, staging)
        report["inject"] = inject_probe(staging, PROBE_APP)
        report["inject_note"] = (
            "Adding files changes FS DMG hash; BuildManifest OS entry, TrustCache, "
            "and personalized IM4M chain must be regenerated — not automated."
        )
        # Hash delta marker: top-level Applications listing
        apps = sorted(p.name for p in (staging / "Applications").glob("*.app")) if (staging / "Applications").is_dir() else []
        report["applications_after_inject"] = apps

    report["cfw_verdict_hypothesis"] = {
        "customer_ipsw_modify_feasible_offline": report.get("inject") is not None,
        "installable_without_apple_signing": "unlikely — Restore uses signed Manifest + TSS + per-device personalization",
        "safer_near_term_path": "InstallCoordination developer install (not FS surgery)",
    }

    (out / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({"wrote": str(out / "report.json"), "identities": report.get("manifest_analysis", {}).get("identity_count")}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())