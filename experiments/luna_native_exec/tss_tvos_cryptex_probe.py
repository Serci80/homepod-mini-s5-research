#!/usr/bin/env python3
"""TSS-only: tvOS vs iOS Cryptex BuildManifest — no cryptexd install."""
from __future__ import annotations

import asyncio
import json
import plistlib
import urllib.request
from datetime import datetime, timezone
from pathlib import Path

UDID = "00008006-001C83020C03402E"
OUT = Path(__file__).resolve().parent / "tss_platform_runs" / datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")

URLS = {
    "github_tvOS_cryptex": (
        "https://raw.githubusercontent.com/doronz88/DeveloperDiskImage/main/"
        "PersonalizedImages/Xcode_tvOS_DDI_Cryptex/BuildManifest.plist"
    ),
    "github_iOS_cryptex": (
        "https://raw.githubusercontent.com/doronz88/DeveloperDiskImage/main/"
        "PersonalizedImages/Xcode_iOS_DDI_Cryptex/BuildManifest.plist"
    ),
}


def fetch(url: str) -> bytes:
    req = urllib.request.Request(url, headers={"User-Agent": "luna-research/1"})
    with urllib.request.urlopen(req, timeout=90) as r:
        return r.read()


async def tss_for_manifest(label: str, bm: dict, udid: str) -> dict:
    from pymobiledevice3.exceptions import PyMobileDevice3Exception
    from pymobiledevice3.lockdown import create_using_usbmux
    from pymobiledevice3.services.mobile_image_mounter import (
        MobileImageMounterService,
        request_personalization_manifest,
    )
    from pymobiledevice3.services.cryptexd import _cryptex_build_identity

    row: dict = {"label": label, "ProductBuildVersion": bm.get("ProductBuildVersion")}
    try:
        bi = _cryptex_build_identity(bm, Path(label))
        info = bi.get("Info") or {}
        row["cryptex_variant"] = info.get("Variant")
        row["Cryptex1_UseProductClass"] = bi.get("Cryptex1,UseProductClass")
    except Exception as e:  # noqa: BLE001
        row["cryptex_identity_error"] = str(e)
        return row

    lockdown = await create_using_usbmux(serial=udid, autopair=False)
    async with MobileImageMounterService(lockdown=lockdown) as m:
        ids = await m.query_personalization_identifiers("DeveloperDiskImage")
        nonce = await m.query_nonce("DeveloperDiskImage")
    row["device_ids"] = ids
    try:
        ticket = await request_personalization_manifest(bm, ids, lockdown.ecid, nonce)
        row["outcome"] = "tss_ok"
        row["ticket_len"] = len(ticket)
    except PyMobileDevice3Exception as e:
        row["outcome"] = "tss_rejected"
        row["error"] = str(e)
    except Exception as e:  # noqa: BLE001
        row["outcome"] = type(e).__name__
        row["error"] = str(e)
    return row


async def main() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    results = []
    for label, url in URLS.items():
        bm = plistlib.loads(fetch(url))
        (OUT / f"{label}.plist").write_bytes(plistlib.dumps(bm, fmt=plistlib.FMT_XML))
        results.append(await tss_for_manifest(label, bm, UDID))
    report = {
        "schema": "luna.tss_platform_cryptex.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "udid": UDID,
        "hypothesis": "Separate BuildIdentity (tvOS Cryptex1) from pyd-default iOS Cryptex1 for ginf root cause",
        "no_mount": True,
        "results": results,
    }
    p = OUT / "tss_tvos_cryptex_probe.json"
    p.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(asyncio.run(main()))