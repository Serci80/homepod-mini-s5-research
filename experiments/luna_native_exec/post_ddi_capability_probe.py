#!/usr/bin/env python3
"""Batch probe of developer surfaces after tvOS Cryptex DDI (read-only / non-destructive)."""
from __future__ import annotations

import asyncio
import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path

UDID = "00008006-001C83020C03402E"
OUT = Path(__file__).resolve().parent / "post_ddi_capabilities_runs" / datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")


async def probe_cryptex_mounter() -> dict:
    from pymobiledevice3.tunneld.api import get_tunneld_devices

    row: dict = {"cryptex": None, "mounter": None}
    rsds = await get_tunneld_devices(("127.0.0.1", 49151))
    rsd = next((r for r in rsds if getattr(r, "udid", None) == UDID), rsds[0] if rsds else None)
    if not rsd:
        return {"error": "no_rsd"}
    from pymobiledevice3.services.cryptexd import CryptexdService
    from pymobiledevice3.services.mobile_image_mounter import MobileImageMounterService

    cryptex = CryptexdService(rsd)
    row["cryptex"] = [c.identifier for c in await cryptex.copy_installed()]
    async with MobileImageMounterService(lockdown=rsd) as m:
        row["mounter"] = await m.list_images()
    await rsd.close()
    return row


def run_cli(argv: list[str], timeout: int = 90) -> dict:
    p = subprocess.run(
        ["python3", "-m", "pymobiledevice3", *argv, "--tunnel", UDID],
        capture_output=True,
        text=True,
        timeout=timeout,
    )
    return {
        "argv": argv,
        "rc": p.returncode,
        "stdout_tail": (p.stdout or "")[-2000:],
        "stderr_tail": (p.stderr or "")[-1500:],
    }


async def main() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    report: dict = {
        "schema": "luna.post_ddi_capabilities.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "udid": UDID,
        "ddi_state": await probe_cryptex_mounter(),
        "cli_probes": [],
    }
    for argv in [
        ["developer", "dvt", "proclist"],
        ["developer", "dvt", "sysmon", "system"],
        ["developer", "core-device", "list-apps"],
        ["apps", "list"],
        ["remote", "get-device-list"],
    ]:
        try:
            report["cli_probes"].append(run_cli(argv))
        except subprocess.TimeoutExpired:
            report["cli_probes"].append({"argv": argv, "error": "timeout"})
    p = OUT / "post_ddi_probe.json"
    p.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({"wrote": str(p), "probes": len(report["cli_probes"])}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(asyncio.run(main()))