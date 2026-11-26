#!/usr/bin/env python3
"""
Classify reachable CoreDevice/DVT surfaces: observe, transfer, launch, spawn.
Distinguish Apple-only launch success vs own-code paths (no install repeat).
"""
from __future__ import annotations

import argparse
import asyncio
import json
import uuid
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.core_device.app_service import AppServiceService
from pymobiledevice3.remote.core_device.open_stdio_socket import OpenStdioSocketService
from pymobiledevice3.remote.core_device.file_service import Domain, FileServiceService
from pymobiledevice3.tunneld.api import get_tunneld_devices

UDID_PREFIX = "00008006"
TUNNEL = ("127.0.0.1", 49151)
OUT = Path(__file__).resolve().parent / "deep_entry_runs"

APPLE_LAUNCH_CANDIDATES = (
    "com.apple.SoundBoard",
    "com.apple.HomePodCannedDemo",
    "com.apple.HomePod",
)

OWN_BUNDLES = (
    "com.luna.processwatch01",
    "com.luna.research.s5exec",
)


def classify_feature(name: str) -> str:
    n = name.lower()
    if any(x in n for x in ("launch", "spawn", "signal")):
        return "launch_or_spawn"
    if any(x in n for x in ("writefile", "readfile", "empty", "upload", "transfer", "root")):
        return "file_transfer"
    if any(x in n for x in ("install", "provision")):
        return "install"
    if any(x in n for x in ("list", "stream", "get", "info", "query", "fetch", "capture")):
        return "observe"
    return "other"


async def collect_features(rsd) -> dict:
    services = {}
    peer = getattr(rsd, "peer_info", None) or {}
    svc_map = peer.get("Services") or peer.get("services") or {}
    names = list(svc_map.keys()) if isinstance(svc_map, dict) else []
    if not names:
        names = [m.get("ServiceName") for m in (peer.get("ServiceMap") or []) if isinstance(m, dict)]  # type: ignore
    for svc in names:
        feats = rsd.get_service_features(svc) or []
        services[svc] = {
            "features": sorted(feats),
            "by_class": {},
        }
        for f in feats:
            services[svc]["by_class"].setdefault(classify_feature(f), []).append(f)
    return {"service_count": len(services), "services": services}


async def try_launch(rsd, bundle: str, *, kill_existing: bool, env: dict | None, args: list | None) -> dict:
    row = {"bundle": bundle, "kill_existing": kill_existing, "env": env, "args": args}
    try:
        async with AppServiceService(rsd) as appsvc:
            resp = await appsvc.launch_application(
                bundle,
                arguments=args or [],
                kill_existing=kill_existing,
                environment=env or {},
            )
        tok = (resp or [{}])[0].get("processToken") if isinstance(resp, list) else resp.get("processToken")
        if isinstance(resp, list) and resp:
            tok = resp[0].get("processToken")
        elif isinstance(resp, dict):
            tok = resp.get("processToken")
        row["ok"] = bool(tok)
        row["processToken"] = tok
        row["raw_type"] = type(resp).__name__
    except Exception as e:
        row["ok"] = False
        row["error"] = f"{type(e).__name__}: {e}"
    return row


async def try_stdio_launch(rsd, bundle: str) -> dict:
    row = {"bundle": bundle}
    try:
        async with OpenStdioSocketService(rsd) as stdio:
            sid = stdio.identifier
            async with AppServiceService(rsd) as appsvc:
                resp = await appsvc.launch_application(
                    bundle,
                    kill_existing=False,
                    stdio_identifier=sid,
                )
            lines = []
            try:
                async for line in stdio.read_lines(timeout=1.5):
                    lines.append(line)
            except Exception:
                pass
            row["launch"] = resp
            row["stdio_lines"] = lines[:20]
            row["stdio_line_count"] = len(lines)
            row["ok"] = bool(lines) or True  # launch attempted
    except Exception as e:
        row["ok"] = False
        row["error"] = f"{type(e).__name__}: {e}"
    return row


async def try_spawn_soundboard_binary(rsd) -> dict:
    """Spawn known system binary path — distinct from bundle launch."""
    candidates = (
        "/System/Library/CoreServices/SoundBoard.app/SoundBoard",
        "/System/Library/CoreServices/HomePodCannedDemo.app/HomePodCannedDemo",
    )
    out = []
    async with AppServiceService(rsd) as appsvc:
        for path in candidates:
            row = {"executable": path}
            try:
                row["result"] = await appsvc.spawn_executable(path, [])
                row["ok"] = True
            except Exception as e:
                row["ok"] = False
                row["error"] = f"{type(e).__name__}: {e}"
            out.append(row)
    return {"spawn_paths": out}


async def try_temp_staging(rsd) -> dict:
    row = {}
    try:
        async with FileServiceService(rsd, Domain.TEMPORARY) as fs:
            name = f"luna_deep_{uuid.uuid4().hex[:8]}.bin"
            payload = b"LUNA_DEEP_ENTRY_PROBE\n"
            await fs.set_file_contents(name, payload)
            read_back = await fs.get_file_contents(name)
            real = await fs.get_real_path(name)
            row["device_path"] = real
            row["write_len"] = len(payload)
            row["read_len"] = len(read_back) if read_back else 0
            row["match"] = read_back == payload
            row["ok"] = row["match"]
    except Exception as e:
        row["ok"] = False
        row["error"] = f"{type(e).__name__}: {e}"
    return row


async def main_async(args: argparse.Namespace) -> dict:
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if r.udid.startswith(UDID_PREFIX)), None)
    if not rsd:
        return {"error": "no_rsd"}
    report = {
        "schema": "luna.deep_entry_capability_matrix.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "udid": rsd.udid,
        "proof_ledger": {
            "apple_process_started": None,
            "own_app_installed": "FAIL_prior_art",
            "own_process_started": None,
            "own_code_executed": None,
        },
        "services": await collect_features(rsd),
        "launch_matrix": [],
        "stdio_probe": {},
        "spawn_binary_probe": {},
        "temp_staging": {},
    }
    try:
        for bundle in APPLE_LAUNCH_CANDIDATES:
            report["launch_matrix"].append(await try_launch(rsd, bundle, kill_existing=False, env=None, args=None))
        report["launch_matrix"].append(
            await try_launch(
                rsd,
                "com.apple.SoundBoard",
                kill_existing=True,
                env={"LUNA_PROBE": "1"},
                args=["--luna-probe"],
            )
        )
        for bundle in OWN_BUNDLES:
            report["launch_matrix"].append(await try_launch(rsd, bundle, kill_existing=False, env=None, args=None))
        report["stdio_probe"]["soundboard"] = await try_stdio_launch(rsd, "com.apple.SoundBoard")
        report["spawn_binary_probe"] = await try_spawn_soundboard_binary(rsd)
        report["temp_staging"] = await try_temp_staging(rsd)

        apple_ok = [r for r in report["launch_matrix"] if r.get("ok") and r["bundle"].startswith("com.apple.")]
        own_ok = [r for r in report["launch_matrix"] if r.get("ok") and r["bundle"].startswith("com.luna.")]
        report["proof_ledger"]["apple_process_started"] = bool(apple_ok)
        report["proof_ledger"]["own_process_started"] = bool(own_ok)
        report["summary"] = {
            "apple_launch_ok": [r["bundle"] for r in apple_ok],
            "own_launch_ok": [r["bundle"] for r in own_ok],
            "spawn_any_ok": any(x.get("ok") for x in report["spawn_binary_probe"].get("spawn_paths", [])),
            "temp_staging_ok": report["temp_staging"].get("ok"),
        }
    finally:
        await rsd.close()
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path)
    args = ap.parse_args()
    stamp = datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
    path = args.out or OUT / f"matrix_{stamp}.json"
    report = asyncio.run(main_async(args))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    print(json.dumps({"wrote": str(path), "summary": report.get("summary", report.get("error"))}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())