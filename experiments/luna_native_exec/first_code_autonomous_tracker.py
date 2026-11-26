#!/usr/bin/env python3
"""
Autonomous FIRST CODE tracker: portal → build → install → launch → process proof.
Stops at first hard gate with evidence; does not repeat failed hypotheses blindly.
"""
from __future__ import annotations

import asyncio
import json
import plistlib
import subprocess
import sys
import tempfile
from datetime import datetime, timezone
from pathlib import Path

UDID = "00008006-001C83020C03402E"
LAB = Path(__file__).resolve().parent / "xcode_tvos_provisioning_lab"
PROJECT = LAB / "LunaTvOSProbe.xcodeproj"
SCHEME = "LunaTvOSProbe"
PROFILE_DIR = Path.home() / "Library/Developer/Xcode/UserData/Provisioning Profiles"
OUT = Path(__file__).resolve().parent / "first_code_runs"


def scan_tvos() -> list[dict]:
    rows = []
    if not PROFILE_DIR.is_dir():
        return rows
    for p in PROFILE_DIR.glob("*.mobileprovision"):
        proc = subprocess.run(["security", "cms", "-D", "-i", str(p)], capture_output=True)
        if proc.returncode:
            continue
        pl = plistlib.loads(proc.stdout)
        plats = [str(x).lower() for x in (pl.get("Platform") or [])]
        if not any("tvos" in x or "appletv" in x for x in plats):
            continue
        devs = pl.get("ProvisionedDevices") or []
        rows.append({"name": pl.get("Name"), "uuid": pl.get("UUID"), "udid_ok": UDID in devs})
    return rows


def xcode_device_build(register: bool) -> dict:
    cmd = [
        "xcodebuild", "-project", str(PROJECT), "-scheme", SCHEME,
        "-configuration", "Debug", "-destination", f"platform=tvOS,id={UDID}",
        "-allowProvisioningUpdates",
    ]
    if register:
        cmd.append("-allowProvisioningDeviceRegistration")
    cmd.append("build")
    p = subprocess.run(cmd, capture_output=True, text=True, timeout=900)
    log = (p.stdout + p.stderr)[-12000:]
    app = None
    for base in (LAB / "build", Path.home() / "Library/Developer/Xcode/DerivedData"):
        for d in base.glob("**/LunaTvOSProbe.app") if base.exists() else []:
            app = str(d)
            break
        if app:
            break
    return {
        "rc": p.returncode,
        "build_ok": p.returncode == 0 and "BUILD SUCCEEDED" in log,
        "app": app,
        "errors": [ln for ln in log.splitlines() if "error:" in ln.lower()][-5:],
    }


def devicectl_install(app: Path) -> dict:
    j = Path(tempfile.mkstemp(suffix=".json")[1])
    p = subprocess.run(
        ["xcrun", "devicectl", "device", "install", "app", "--device", UDID, str(app), "--json-output", str(j)],
        capture_output=True,
        text=True,
        timeout=300,
    )
    try:
        body = json.loads(j.read_text()) if j.is_file() else {}
    except json.JSONDecodeError:
        body = {"raw": (p.stdout + p.stderr)[-2000:]}
    j.unlink(missing_ok=True)
    return {"rc": p.returncode, "body": body}


async def prove_launch(bundle: str) -> dict:
    from pymobiledevice3.remote.core_device.app_service import AppServiceService
    from pymobiledevice3.tunneld.api import get_tunneld_devices

    rsds = await get_tunneld_devices(("127.0.0.1", 49151))
    rsd = next((r for r in rsds if r.udid.startswith("00008006")), None)
    if not rsd:
        return {"error": "no_rsd"}
    try:
        async with AppServiceService(rsd) as a:
            before = await a.list_processes()
            resp = await a.launch_application(bundle, kill_existing=True)
            await asyncio.sleep(1.5)
            after = await a.list_processes()
        own = bundle in str(after) or any(bundle in str(p) for p in after)
        return {"launch": str(resp)[:400], "own_process_visible": own}
    finally:
        await rsd.close()


def main() -> int:
    stamp = datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
    OUT.mkdir(parents=True, exist_ok=True)
    report = {
        "schema": "luna.first_code_autonomous.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "own_code_executed": "NEIN",
        "gates": {},
    }
    tvos = scan_tvos()
    report["gates"]["G0_tvos_profiles"] = {
        "count": len(tvos),
        "udid_match": any(x["udid_ok"] for x in tvos),
        "profiles": tvos[:5],
    }
    build = xcode_device_build(register=True)
    report["gates"]["G1_xcode_build"] = build
    if not build.get("build_ok") or not build.get("app"):
        report["blocker"] = "PORTAL_OR_PROVISIONING"
        report["next_human_gate"] = (
            "Developer Portal: Gerät von iPod-Klasse löschen und als Apple TV/tvOS neu registrieren "
            "(oder Apple Support). Danach dieses Skript erneut."
        )
    else:
        inst = devicectl_install(Path(build["app"]))
        report["gates"]["G2_install"] = inst
        if inst["rc"] == 0:
            launch = asyncio.run(prove_launch("com.luna.research.tvosprobe"))
            report["gates"]["G3_launch"] = launch
            if launch.get("own_process_visible"):
                report["own_code_executed"] = "JA"
    out = OUT / f"tracker_{stamp}.json"
    out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps({"wrote": str(out), "own_code_executed": report["own_code_executed"], "blocker": report.get("blocker")}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())