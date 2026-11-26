#!/usr/bin/env python3
"""
FIRST CODE bridge: TEMPORARY staging + spawn_executable OR SoundBoard+DYLD_INSERT_LIBRARIES.

Missing capability tested: execute staged own bytes (not IX install).
Stages: C=new capability, D=dylib marker or Luna process visible.
"""
from __future__ import annotations

import argparse
import asyncio
import json
import subprocess
import uuid
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.core_device.app_service import AppServiceService
from pymobiledevice3.remote.core_device.file_service import Domain, FileServiceService
from pymobiledevice3.tunneld.api import get_tunneld_devices

REPO = Path(__file__).resolve().parent
ART = REPO / "artifacts"
SRC_DYLIB = ART / "luna_insert_dylib.c"
BUILT_DYLIB = ART / "libluna_insert.dylib"
LUNA_MACHO = REPO / "minimal_probe_app" / "LunaProbe.app" / "LunaProbe"
TUNNEL = ("127.0.0.1", 49151)
UDID_PFX = "00008006"
MARKER_MAGIC = b"LUNA_OWN_DYLIB_LOADED"


def ensure_dylib() -> Path:
    ART.mkdir(parents=True, exist_ok=True)
    if BUILT_DYLIB.is_file() and BUILT_DYLIB.stat().st_mtime >= SRC_DYLIB.stat().st_mtime:
        return BUILT_DYLIB
    sdk = subprocess.check_output(["xcrun", "--sdk", "appletvos", "--show-sdk-path"], text=True).strip()
    cmd = [
        "xcrun",
        "-sdk",
        "appletvos",
        "clang",
        "-dynamiclib",
        "-arch",
        "arm64",
        "-isysroot",
        sdk,
        "-o",
        str(BUILT_DYLIB),
        str(SRC_DYLIB),
    ]
    subprocess.run(cmd, check=True)
    subprocess.run(["codesign", "-s", "-", "-f", str(BUILT_DYLIB)], check=True)
    return BUILT_DYLIB


async def stage(fs, name: str, data: bytes) -> dict:
    await fs.set_file_contents(name, data)
    real = await fs.get_real_path(name)
    back = await fs.get_file_contents(name)
    return {
        "name": name,
        "device_path": real,
        "len": len(data),
        "roundtrip_ok": back == data,
    }


def find_processes(tokens: list, needle: str) -> list:
    hits = []
    n = needle.lower()
    for t in tokens:
        blob = json.dumps(t, default=str).lower()
        if n in blob:
            hits.append(
                {
                    "pid": t.get("processIdentifier"),
                    "exe": (t.get("executableURL") or {}).get("relative"),
                }
            )
    return hits


async def run_bridge(udid: str) -> dict:
    ensure_dylib()
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith(UDID_PFX) or r.udid == udid), None)
    if rsd is None:
        return {"error": "no_rsd"}

    tag = uuid.uuid4().hex[:8]
    report = {
        "schema": "luna.first_code_exec_bridge.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "mechanism": "CoreDevice TEMPORARY + spawn_executable | SoundBoard + DYLD_INSERT_LIBRARIES",
        "unknown_tested": "spawn/staging bypasses ActionError5 on system paths",
        "proof": {
            "stufe_C_spawn": False,
            "stufe_D_dylib_marker": False,
            "stufe_D_luna_process": False,
        },
    }
    try:
        async with FileServiceService(rsd, Domain.TEMPORARY) as fs:
            report["staging"] = {}
            report["staging"]["dylib"] = await stage(fs, f"libluna_{tag}.dylib", BUILT_DYLIB.read_bytes())
            report["staging"]["macho"] = await stage(fs, f"LunaProbe_{tag}", LUNA_MACHO.read_bytes())
            report["staging"]["marker"] = await stage(fs, f"luna_marker_{tag}.txt", b"")

        marker_path = report["staging"]["marker"]["device_path"]
        dylib_path = report["staging"]["dylib"]["device_path"]
        macho_path = report["staging"]["macho"]["device_path"]

        async with AppServiceService(rsd) as appsvc:
            # —— Experiment A: spawn staged Luna mach-o ——
            row_a = {"executable_relative": macho_path}
            try:
                resp = await appsvc.spawn_executable(macho_path, [])
                row_a["ok"] = True
                row_a["response_keys"] = list(resp.keys()) if isinstance(resp, dict) else str(type(resp))
            except Exception as e:
                row_a["ok"] = False
                row_a["error"] = f"{type(e).__name__}: {e}"
            await asyncio.sleep(2)
            procs = await appsvc.list_processes()
            row_a["luna_process_hits"] = find_processes(procs, "lunaprobe")
            report["experiment_spawn_staged_macho"] = row_a
            report["proof"]["stufe_D_luna_process"] = bool(row_a.get("luna_process_hits"))
            report["proof"]["stufe_C_spawn"] = row_a.get("ok") is True

            # —— Experiment B: SoundBoard + dylib inject ——
            row_b = {
                "dyld_path": dylib_path,
                "marker_path": marker_path,
            }
            try:
                launch = await appsvc.launch_application(
                    "com.apple.SoundBoard",
                    kill_existing=True,
                    environment={
                        "DYLD_INSERT_LIBRARIES": dylib_path,
                        "LUNA_EXEC_MARKER_PATH": marker_path,
                    },
                )
                row_b["launch_ok"] = True
                row_b["launch_sample"] = str(launch)[:400]
            except Exception as e:
                row_b["launch_ok"] = False
                row_b["error"] = f"{type(e).__name__}: {e}"
            await asyncio.sleep(2)

        async with FileServiceService(rsd, Domain.TEMPORARY) as fs:
            marker_name = report["staging"]["marker"]["name"]
            marker_read = await fs.get_file_contents(marker_name)
            row_b["marker_bytes"] = marker_read.hex() if marker_read else None
            row_b["marker_text"] = (marker_read or b"").decode("utf-8", "replace")[:200]
            report["proof"]["stufe_D_dylib_marker"] = marker_read == MARKER_MAGIC
            report["experiment_soundboard_dyld_inject"] = row_b

        report["verdict"] = {
            "FIRST_CODE_EXECUTION": (
                "JA_DYLIB"
                if report["proof"]["stufe_D_dylib_marker"]
                else "JA_PROCESS"
                if report["proof"]["stufe_D_luna_process"]
                else "NEIN"
            ),
            "stufe": (
                "D"
                if report["proof"]["stufe_D_dylib_marker"] or report["proof"]["stufe_D_luna_process"]
                else "B"
                if report["experiment_spawn_staged_macho"].get("ok")
                else "B"
            ),
        }
    finally:
        await rsd.close()
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--udid", default="00008006-001C83020C03402E")
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    report = asyncio.run(run_bridge(args.udid))
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(
        json.dumps(
            {
                "wrote": str(args.out),
                "FIRST_CODE": report.get("verdict", {}).get("FIRST_CODE_EXECUTION"),
                "spawn": report.get("experiment_spawn_staged_macho", {}).get("ok"),
                "dylib_marker": report.get("proof", {}).get("stufe_D_dylib_marker"),
            },
            indent=2,
        )
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())