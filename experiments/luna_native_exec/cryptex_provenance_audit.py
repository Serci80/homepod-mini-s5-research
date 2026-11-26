#!/usr/bin/env python3
"""Priority 1: document Cryptex/DDI asset provenance (read-only)."""
from __future__ import annotations

import hashlib
import json
import plistlib
import subprocess
import urllib.request
from datetime import datetime, timezone
from pathlib import Path

WORK = Path(__file__).resolve().parent
REPO_ROOT = WORK.parents[1]
OUT = WORK / "cryptex_provenance_runs" / datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
DEVICE = {"BoardId": 34, "ChipID": 32774, "SecurityDomain": 1, "BuildVersion": "24K157"}

GITHUB_TVOS_CRYPTEX_MANIFEST = (
    "https://raw.githubusercontent.com/doronz88/DeveloperDiskImage/main/"
    "PersonalizedImages/Xcode_tvOS_DDI_Cryptex/BuildManifest.plist"
)
GITHUB_IOS_CRYPTEX_MANIFEST = (
    "https://raw.githubusercontent.com/doronz88/DeveloperDiskImage/main/"
    "PersonalizedImages/Xcode_iOS_DDI_Cryptex/BuildManifest.plist"
)

HOST_PATHS = {
    "xcode_tvOS_DDI": Path("/Library/Developer/DeveloperDiskImages/tvOS_DDI"),
    "xcode_iOS_DDI": Path("/Library/Developer/DeveloperDiskImages/iOS_DDI"),
    "pymobiledevice3_iOS_cryptex": Path.home() / ".pymobiledevice3/Xcode_iOS_DDI_Cryptex",
    "pymobiledevice3_personalized": Path.home() / ".pymobiledevice3/Xcode_iOS_DDI_Personalized",
    "repo_candidate_b520": REPO_ROOT
    / "experiments/luna_ddi/candidate_audioaccessory_b520_live/audioOS_DDI",
}


def sha256_file(p: Path) -> str:
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def summarize_manifest(data: bytes, label: str, source: str) -> dict:
    bm = plistlib.loads(data)
    rows = []
    cryptex_identities = []
    pdi_matches = []
    for i, bi in enumerate(bm.get("BuildIdentities", [])):
        info = bi.get("Info") or {}
        variant = info.get("Variant") or ""
        row = {
            "index": i,
            "Variant": variant,
            "ApBoardID": info.get("ApBoardID"),
            "ApChipID": info.get("ApChipID"),
            "Ap,ProductType": info.get("Ap,ProductType"),
            "Ap,SDKPlatform": info.get("Ap,SDKPlatform"),
        }
        rows.append(row)
        if "Cryptex" in variant:
            cryptex_identities.append(
                {
                    **row,
                    "Cryptex1_UseProductClass": bi.get("Cryptex1,UseProductClass"),
                    "Cryptex1_NonceDomain": bi.get("Cryptex1,NonceDomain"),
                }
            )
        ab = info.get("ApBoardID")
        ac = info.get("ApChipID")
        if ab in (34, "0x22", 0x22) and ac in (32774, "0x8006", 0x8006):
            pdi_matches.append(row)
    return {
        "label": label,
        "source": source,
        "ProductBuildVersion": bm.get("ProductBuildVersion"),
        "ProductVersion": bm.get("ProductVersion"),
        "manifest_sha256": hashlib.sha256(data).hexdigest(),
        "identity_count": len(rows),
        "cryptex_identities": cryptex_identities,
        "board_chip_matches_b520": pdi_matches,
        "variant_samples": [r["Variant"] for r in rows[:8] if r.get("Variant")],
    }


def fetch_url(url: str) -> bytes:
    req = urllib.request.Request(url, headers={"User-Agent": "luna-homepod-research/1"})
    with urllib.request.urlopen(req, timeout=60) as resp:
        return resp.read()


def main() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    entries: list[dict] = []

    for label, url in [
        ("github_tvOS_cryptex", GITHUB_TVOS_CRYPTEX_MANIFEST),
        ("github_iOS_cryptex", GITHUB_IOS_CRYPTEX_MANIFEST),
    ]:
        try:
            data = fetch_url(url)
            (OUT / f"{label}.plist").write_bytes(data)
            entries.append(summarize_manifest(data, label, url))
        except Exception as e:  # noqa: BLE001
            entries.append({"label": label, "source": url, "error": str(e)})

    for name, root in HOST_PATHS.items():
        mp = root / "Restore/BuildManifest.plist"
        if not mp.is_file():
            vp = root / "version.plist"
            entries.append(
                {
                    "label": name,
                    "source": str(root),
                    "error": "no Restore/BuildManifest.plist",
                    "version_plist": str(vp) if vp.is_file() else None,
                }
            )
            continue
        data = mp.read_bytes()
        entries.append(summarize_manifest(data, name, str(mp)))

    # What pymobiledevice3 auto-install actually selects
    try:
        from pymobiledevice3.services.cryptexd import CRYPTEX_VARIANT_SUFFIX, fetch_cryptex_ddi

        restore = fetch_cryptex_ddi()
        entries.append(
            {
                "label": "pymobiledevice3_fetch_cryptex_ddi_resolved",
                "source": str(restore),
                "CRYPTEX_VARIANT_SUFFIX": CRYPTEX_VARIANT_SUFFIX,
                **summarize_manifest(
                    (restore / "BuildManifest.plist").read_bytes(),
                    "pyd_active_cryptex",
                    str(restore),
                ),
            }
        )
    except Exception as e:  # noqa: BLE001
        entries.append({"label": "pymobiledevice3_fetch", "error": str(e)})

    # pymobiledevice3 pinned build id
    try:
        from pymobiledevice3.services.mobile_image_mounter import LATEST_DDI_BUILD_ID

        pinned = LATEST_DDI_BUILD_ID
    except Exception:
        pinned = None

    log_snippets = []
    for rel in [
        "luna_native_exec/phase3_service_enum_20261126/cryptex_rsd_1137/cryptex_auto_install.log",
        "luna_native_exec/phase3_service_enum_20261126/tss_lever_102130/auto_mount_tunnel_debug.log",
    ]:
        p = REPO_ROOT / "experiments" / rel
        if p.is_file():
            log_snippets.append({"path": str(p), "tail": p.read_text(errors="replace")[-1200:]})

    report = {
        "schema": "luna.cryptex_provenance.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "device_bench": DEVICE,
        "pymobiledevice3_LATEST_DDI_BUILD_ID": pinned,
        "separation_notes": {
            "BuildIdentity": "PDI rows carry ApBoardID/ApChipID; Cryptex1 DDI uses Variant *Developer Disk Image Cryptex* + Cryptex1,* tags",
            "Cryptex_asset_type": "ginf = cryptexd import rejects IM4M vs GenericDmg/TrustCache bundle",
            "device_eligibility": "TSS may OK while cryptexd rejects (H-B) OR devicectl E800010F on PDI variant (H-A)",
            "pymobiledevice3_default": "fetch_cryptex_ddi() → iOS Cryptex cache unless restore_dir passed",
            "DeveloperDiskImage_repo": "Hosts Xcode_tvOS_DDI_Cryptex + Xcode_iOS_DDI_Cryptex (GitHub raw, no full Xcode)",
        },
        "manifest_entries": entries,
        "tss_log_tails": log_snippets,
        "bench_udids_usb": subprocess.run(["idevice_id", "-l"], capture_output=True, text=True).stdout.strip(),
    }
    out = OUT / "cryptex_provenance_audit.json"
    out.write_text(json.dumps(report, indent=2), encoding="utf-8")
    md = OUT / "CRYPTEX_PROVENANCE.md"
    md.write_text(
        "# Cryptex / DDI provenance\n\n"
        f"- Wrote: `{out}`\n"
        f"- pyd pin: `{pinned}`\n"
        f"- GitHub tvOS cryptex manifest: fetched if online\n"
        f"- USB: `{report['bench_udids_usb']}`\n",
        encoding="utf-8",
    )
    print(json.dumps({"wrote": str(out), "entries": len(entries)}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())