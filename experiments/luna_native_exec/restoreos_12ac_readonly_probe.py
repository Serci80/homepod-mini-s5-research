#!/usr/bin/env python3
"""Read-only USB/Lockdown surface when HomePod is in RestoreOS (0x12AC)."""
from __future__ import annotations

import argparse
import asyncio
import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path


def scan_usb() -> list[dict]:
  try:
    import usb.core
  except ImportError:
    return [{"error": "no_pyusb"}]
  APPLE = 0x05AC
  out = []
  for d in usb.core.find(find_all=True, idVendor=APPLE) or []:
    out.append(
      {
        "idProduct": int(d.idProduct),
        "hex": f"0x{int(d.idProduct):04x}",
        "manufacturer": getattr(usb.util, "get_string")(d, d.iManufacturer) if d.iManufacturer else None,
        "product": getattr(usb.util, "get_string")(d, d.iProduct) if d.iProduct else None,
      }
    )
  return out


def sh(cmd: list[str], timeout: float = 60) -> dict:
  p = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
  return {"cmd": cmd, "rc": p.returncode, "stdout": (p.stdout or "")[-2000:], "stderr": (p.stderr or "")[-800:]}


async def try_restore_service() -> dict:
  row: dict = {"attempted": True}
  try:
    from pymobiledevice3.tunneld.api import get_tunneld_devices
    from pymobiledevice3.services.restore_service import RestoreService

    rsds = await get_tunneld_devices(("127.0.0.1", 49151))
    row["rsd_count"] = len(rsds)
    if not rsds:
      row["skip"] = "no_tunneld"
      return row
    rsd = rsds[0]
    async with RestoreService(rsd) as rs:
      row["getpreflightinfo"] = await rs.get_preflightinfo()
      try:
        row["getappparameters"] = await rs.get_app_parameters()
        row["getappparameters_ok"] = True
      except Exception as e:
        row["getappparameters"] = f"{type(e).__name__}: {e}"
        row["getappparameters_ok"] = False
    await rsd.close()
  except Exception as e:
    row["error"] = f"{type(e).__name__}: {e}"
  return row


async def main_async() -> dict:
  report = {
    "schema": "luna.restoreos_12ac_probe.v1",
    "utc": datetime.now(timezone.utc).isoformat(),
    "flash_or_asr": False,
    "usb": scan_usb(),
  }
  report["has_12ac"] = any(u.get("idProduct") == 0x12AC for u in report["usb"] if isinstance(u, dict))
  report["irecovery_q"] = sh(["irecovery", "-q"])
  report["ideviceinfo"] = sh(["ideviceinfo", "-s"])
  report["idevicepair"] = sh(["idevicepair", "validate"])
  report["pymobiledevice3_list"] = sh(
    ["python3", "-m", "pymobiledevice3", "usbmux", "list"],
    timeout=90,
  )
  report["restore_serviced_rsd"] = await try_restore_service()
  return report


def main() -> int:
  ap = argparse.ArgumentParser()
  ap.add_argument("--out", type=Path, required=True)
  args = ap.parse_args()
  report = asyncio.run(main_async())
  args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
  print(json.dumps({"wrote": str(args.out), "has_12ac": report.get("has_12ac")}, indent=2))
  return 0


if __name__ == "__main__":
  raise SystemExit(main())