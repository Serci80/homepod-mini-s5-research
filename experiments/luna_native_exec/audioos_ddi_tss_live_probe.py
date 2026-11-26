#!/usr/bin/env python3
"""H-DDI-AUDIOOS: TSS/cryptexd acceptance of host-assembled audioOS_DDI candidate (no install without ticket)."""
from __future__ import annotations

import asyncio
import json
import plistlib
from datetime import datetime, timezone
from pathlib import Path

UDID = "00008006-001C83020C03402E"
CANDIDATE_BM = Path(__file__).resolve().parents[1] / "luna_ddi/candidate_audioaccessory_b520_live/audioOS_DDI/Restore/BuildManifest.plist"
TVOS_BM = Path(__file__).resolve().parents[1] / "luna_ddi/github_tvos_cryptex_27A9269/BuildManifest.plist"
OUT = Path(__file__).resolve().parent / "first_code_runs"


async def main() -> int:
    from pymobiledevice3.tunneld.api import get_tunneld_devices
    from pymobiledevice3.restore.tss import TSSRequest
    from pymobiledevice3.services.cryptexd import CryptexdService, _cryptex_build_identity

    report = {
        "schema": "luna.audioos_ddi_tss_live.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "own_code_executed": "NEIN",
    }
    rsds = await get_tunneld_devices(("127.0.0.1", 49151))
    rsd = next((r for r in rsds if r.udid == UDID), None)
    if not rsd:
        report["error"] = "no_rsd"
    else:
        try:
            cryptex = CryptexdService(rsd)
            report["installed_cryptex_ids"] = [c.identifier for c in await cryptex.copy_installed()]
            img4_ids = await cryptex.read_personalization_identifiers()
            report["img4_chip"] = {k: v for k, v in img4_ids.items() if str(k).startswith("img4")}
            for label, bm_path in (("tvOS_reference", TVOS_BM), ("audioOS_candidate", CANDIDATE_BM)):
                row = {"label": label, "bm_path": str(bm_path)}
                if not bm_path.is_file():
                    row["outcome"] = "missing_bm"
                    report.setdefault("tss_rows", []).append(row)
                    continue
                bm = plistlib.loads(bm_path.read_bytes())
                try:
                    bi = _cryptex_build_identity(bm, bm_path.parent)
                except FileNotFoundError as e:
                    row["outcome"] = "no_cryptex_identity"
                    row["error"] = str(e)
                    report.setdefault("tss_rows", []).append(row)
                    continue
                row["variant"] = (bi.get("Info") or {}).get("Variant")
                try:
                    nonce_domain = int(bi.get("Cryptex1,NonceDomain", 0))
                    nonce = await cryptex.cryptex_nonce(nonce_domain)
                    req = TSSRequest()
                    req.add_cryptex1_tags(bi, img4_ids, nonce)
                    resp = await req.send_receive()
                    ticket = resp.get("Cryptex1,Ticket") or resp.get("ApImg4Ticket")
                    row["tss_ok"] = True
                    row["ticket_len"] = len(ticket) if ticket else 0
                except Exception as e:
                    row["tss_ok"] = False
                    row["error"] = f"{type(e).__name__}: {e}"
                report.setdefault("tss_rows", []).append(row)
        finally:
            await rsd.close()
    stamp = datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
    path = OUT / f"audioos_ddi_tss_{stamp}.json"
    path.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps({"wrote": str(path), "tss_rows": report.get("tss_rows")}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(asyncio.run(main()))