#!/usr/bin/env python3
"""Offline: RestoreRamDisk aus IPSW oder personalized IMG4 — Exec-Oberflächen kartieren."""
from __future__ import annotations

import argparse
import hashlib
import json
import plistlib
import re
import subprocess
import tempfile
from datetime import datetime, timezone
from pathlib import Path

DEFAULT_IPSW = Path(
    "/Users/serci/Library/Group Containers/K36BKF7T3D.group.com.apple.configurator/"
    "Library/Caches/Firmware/AudioAccessory5,1_27.2.1_24K157_Restore.ipsw"
)
INTERESTING = re.compile(
    r"(restored|amfi|launchd|ssh|shell|/usr/sbin/|/usr/local/bin|"
    r"getappparameters|staging|MobileStorage|installcoordination|spawn|debugserver)",
    re.I,
)


def pyimg4_payload(img4_path: Path) -> tuple[bytes, dict]:
    from pyimg4 import IMG4

    container = IMG4(img4_path.read_bytes())
    im4p = container.im4p
    raw = im4p.payload.data if hasattr(im4p.payload, "data") else bytes(im4p.payload)
    meta = {
        "fourcc": getattr(im4p, "fourcc", None),
        "compression": str(getattr(im4p, "compression", None)),
        "sha256": hashlib.sha256(raw).hexdigest(),
        "len": len(raw),
        "magic_hex": raw[:8].hex(),
    }
    return raw, meta


def recovery_identity_manifest(ipsw_path: Path) -> dict | None:
    from ipsw_parser.ipsw import IPSW

    ipsw = IPSW.create_from_path(str(ipsw_path))
    for bi in ipsw.build_manifest.build_identities:
        info = bi.get("Info", {})
        if info.get("Variant") == "Customer" and "Recovery" in str(info.get("Variant", "")):
            pass
        if bi.get("Manifest", {}).get("RestoreRamDisk"):
            if "Recovery" in str(info.get("Variant", "")) or info.get("RestoreVariant"):
                return dict(bi)
    for bi in ipsw.build_manifest.build_identities:
        if bi.get("Manifest", {}).get("RestoreRamDisk"):
            return dict(bi)
    return None


def dmg_from_ipsw(ipsw_path: Path, out_dmg: Path) -> dict:
    from ipsw_parser.ipsw import IPSW

    ipsw = IPSW.create_from_path(str(ipsw_path))
    bi = recovery_identity_manifest(ipsw_path)
    if not bi:
        return {"error": "no_build_identity"}
    entry = bi["Manifest"]["RestoreRamDisk"]
    rel = entry["Info"]["Path"]
    data = ipsw.read(rel)
    out_dmg.write_bytes(data)
    return {
        "source_path_in_ipsw": rel,
        "sha256": hashlib.sha256(data).hexdigest(),
        "bytes": len(data),
        "dmg_path": str(out_dmg),
        "variant": bi.get("Info", {}).get("Variant"),
    }


def mount_dmg_readonly(dmg: Path) -> tuple[Path | None, dict]:
    meta: dict = {"dmg": str(dmg)}
    with tempfile.TemporaryDirectory() as td:
        mount_point = Path(td) / "mnt"
        mount_point.mkdir()
        p = subprocess.run(
            ["hdiutil", "attach", str(dmg), "-readonly", "-mountpoint", str(mount_point), "-nobrowse", "-quiet"],
            capture_output=True,
            text=True,
        )
        meta["hdiutil_rc"] = p.returncode
        meta["hdiutil_stderr"] = (p.stderr or "")[-400:]
        if p.returncode != 0:
            return None, meta
        bins: list[str] = []
        plists: list[str] = []
        hits: list[str] = []
        for f in mount_point.rglob("*"):
            if not f.is_file():
                continue
            rel = str(f.relative_to(mount_point))
            low = rel.lower()
            if low.endswith((".plist", ".nib")) and "launchd" in low:
                plists.append(rel)
            if "/bin/" in low or "/sbin/" in low or rel.endswith((".dylib", "")) and "Restore" in f.name:
                if f.stat().st_size < 50_000_000:
                    bins.append(rel)
        sample = mount_point / "usr" / "sbin" / "restored"
        if sample.is_file():
            meta["restored_present"] = True
            meta["restored_size"] = sample.stat().st_size
        sh = list(mount_point.rglob("sh"))
        meta["sh_count"] = len(sh)
        # strings sample on restored if present
        for candidate in (sample, mount_point / "sbin" / "launchd"):
            if candidate.is_file():
                s = subprocess.run(["strings", "-a", str(candidate)], capture_output=True, text=True, timeout=120)
                for line in (s.stdout or "").splitlines():
                    if INTERESTING.search(line) and line not in hits:
                        hits.append(line[:200])
                    if len(hits) >= 80:
                        break
        subprocess.run(["hdiutil", "detach", str(mount_point), "-quiet"], capture_output=True)
        meta["bin_paths_sample"] = sorted(bins)[:60]
        meta["interesting_strings"] = hits[:60]
        return mount_point, meta


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--ipsw", type=Path, default=DEFAULT_IPSW)
    ap.add_argument("--img4", type=Path, help="Optional personalized RestoreRamDisk.img4")
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    report: dict = {
        "schema": "luna.restore_ramdisk_anatomy.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "device_flash": False,
    }
    dmg_path = args.out / "RestoreRamDisk.stock.dmg"
    if args.img4 and args.img4.is_file():
        raw, im4 = pyimg4_payload(args.img4)
        report["img4_meta"] = im4
        (args.out / "RestoreRamDisk.from_img4.dmg").write_bytes(raw)
        dmg_path = args.out / "RestoreRamDisk.from_img4.dmg"
    elif args.ipsw.is_file():
        report["ipsw_extract"] = dmg_from_ipsw(args.ipsw, dmg_path)
    else:
        report["error"] = "no_input"
        args.out.joinpath("report.json").write_text(json.dumps(report, indent=2))
        return 1

    _, mount_meta = mount_dmg_readonly(dmg_path)
    if mount_meta.get("hdiutil_rc") != 0:
        s = subprocess.run(["strings", "-a", str(dmg_path)], capture_output=True, text=True, timeout=180)
        hits = []
        for line in (s.stdout or "").splitlines():
            if INTERESTING.search(line) and line not in hits:
                hits.append(line[:200])
            if len(hits) >= 100:
                break
        mount_meta["strings_fallback"] = True
        mount_meta["interesting_strings"] = hits
        mount_meta["restored_present"] = "restored_external" in (s.stdout or "")
    report["mount"] = mount_meta
    report["exec_surface_hypothesis"] = {
        "theoretical": "Ramdisk bootx → Apple restoreserviced/restored — eigener Code nur mit signiertem Image oder Runtime-Exploit",
        "evidenced_offline": {
            "restored_present": mount_meta.get("restored_present"),
            "interesting_string_count": len(mount_meta.get("interesting_strings") or []),
        },
        "tested_live": "getappparameters booted=fail; ramdisk-cmd ohne bootx=Stage Ramdisk; FIRST_CODE=nein",
    }
    args.out.joinpath("report.json").write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps({"wrote": str(args.out / "report.json"), "restored": mount_meta.get("restored_present")}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())