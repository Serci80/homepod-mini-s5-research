#!/usr/bin/env python3
"""TSS with Cryptex1 tags (correct API) — tvOS vs iOS manifest, no install."""
from __future__ import annotations

import asyncio
import json
import plistlib
import urllib.request
from datetime import datetime, timezone
from pathlib import Path

UDID = "00008006-001C83020C03402E"
OUT = Path(__file__).resolve().parent / "tss_platform_runs" / datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")

MANIFESTS = {
    "github_tvOS_cryptex": (
        "https://raw.githubusercontent.com/doronz88/DeveloperDiskImage/main/"
        "PersonalizedImages/Xcode_tvOS_DDI_Cryptex/BuildManifest.plist"
    ),
    "github_iOS_cryptex": (
        "https://raw.githubusercontent.com/doronz88/DeveloperDiskImage/main/"
        "PersonalizedImages/Xcode_iOS_DDI_Cryptex/BuildManifest.plist"
    ),
    "pyd_cached_iOS_cryptex": Path.home() / ".pymobiledevice3/Xcode_iOS_DDI_Cryptex/BuildManifest.plist",
}


def fetch(url: str) -> bytes:
    req = urllib.request.Request(url, headers={"User-Agent": "luna-research/1"})
    with urllib.request.urlopen(req, timeout=90) as r:
        return r.read()


async def cryptex_tss(label: str, bm: dict, udid: str) -> dict:
    from pymobiledevice3.exceptions import PyMobileDevice3Exception
    from pymobiledevice3.lockdown import create_using_usbmux
    from pymobiledevice3.restore.tss import TSSRequest
    from pymobiledevice3.services.cryptexd import CryptexdService, _cryptex_build_identity

    row: dict = {"label": label, "ProductBuildVersion": bm.get("ProductBuildVersion")}
    try:
        bi = _cryptex_build_identity(bm, Path(label))
        row["cryptex_variant"] = (bi.get("Info") or {}).get("Variant")
        row["Cryptex1_NonceDomain"] = bi.get("Cryptex1,NonceDomain")
    except Exception as e:  # noqa: BLE001
        row["outcome"] = "no_cryptex_identity"
        row["error"] = str(e)
        return row

    lockdown = await create_using_usbmux(serial=udid, autopair=False)
    # RSD required for cryptex nonce — use tunnel via default pyd CLI path isn't here; use mounter nonce as weak baseline
    row["note"] = "Cryptex1 TSS needs cryptexd nonce; trying tunnel service"

    from pymobiledevice3.tunneld.api import get_tunneld_devices

    try:
        rsds = await get_tunneld_devices(("127.0.0.1", 49151))
        rsd = next((r for r in rsds if getattr(r, "udid", None) == udid), None)
        if rsd is None and rsds:
            rsd = rsds[0]
        if rsd is None:
            row["outcome"] = "no_rsd_tunnel"
            row["error"] = "tunneld :49151 has no RSD for udid"
            return row
        cryptex = CryptexdService(rsd)
        img4_ids = await cryptex.read_personalization_identifiers()
        nonce_domain = int(bi["Cryptex1,NonceDomain"])
        nonce = await cryptex.cryptex_nonce(nonce_domain)
        row["img4_chip"] = {k: v for k, v in img4_ids.items() if k.startswith("img4_chip")}
        req = TSSRequest()
        req.add_cryptex1_tags(bi, img4_ids, nonce)
        resp = await req.send_receive()
        ticket = resp.get("Cryptex1,Ticket") or resp.get("ApImg4Ticket")
        row["outcome"] = "tss_ok"
        row["ticket_len"] = len(ticket) if ticket else 0
        await rsd.close()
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
    for label, src in MANIFESTS.items():
        if isinstance(src, Path):
            if not src.is_file():
                results.append({"label": label, "outcome": "missing_file", "path": str(src)})
                continue
            data = src.read_bytes()
        else:
            data = fetch(src)
        bm = plistlib.loads(data)
        results.append(await cryptex_tss(label, bm, UDID))
    report = {
        "schema": "luna.tss_cryptex1_tags.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "udid": UDID,
        "results": results,
    }
    p = OUT / "tss_cryptex1_tags.json"
    p.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(asyncio.run(main()))