#!/usr/bin/env python3
"""
No-Pico FIRST CODE hunt: new CoreDevice surfaces (listroots/installroot),
reversible SB env probes (not marker staging), Mac-USB feasibility snapshot.
"""
from __future__ import annotations

import argparse
import asyncio
import json
import subprocess
import sys
import tempfile
import uuid
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.core_device.app_service import AppServiceService
from pymobiledevice3.remote.core_device.file_service import Domain, FileServiceService
from pymobiledevice3.tunneld.api import get_tunneld_devices

TUNNEL = ("127.0.0.1", 49151)
UDID_PREFIX = "00008006"
REPO = Path(__file__).resolve().parents[2]
OUT_DEFAULT = Path(__file__).resolve().parent / "no_pico_runs"

INSTALL_ROOT = "com.apple.coredevice.feature.installroot"
LIST_ROOTS = "com.apple.coredevice.feature.listroots"


def mac_usb_feasibility() -> dict:
    """Static + live bench USB (no VDM dfu). Documents impossible vs unimplemented."""
    cap = REPO / "src/developer_door/tools/m4_usb_host_capabilities.py"
    gate = REPO / "scripts/homepod_recovery_tools/homepod_dfu_gate_check.py"
    row: dict = {"schema": "luna.mac_usb_feasibility.v1"}
    if cap.is_file():
        p = subprocess.run(
            [sys.executable, str(cap)],
            capture_output=True,
            text=True,
            timeout=60,
        )
        row["m4_probe_rc"] = p.returncode
        try:
            row["m4_probe"] = json.loads(p.stdout)
        except json.JSONDecodeError:
            row["m4_probe_tail"] = (p.stdout or p.stderr)[-2000:]
    if gate.is_file():
        g = subprocess.run([sys.executable, str(gate)], capture_output=True, text=True, timeout=30)
        row["gate_now"] = (g.stdout or g.stderr).strip().splitlines()[-3:]
    row["verdict"] = {
        "usbliter8_on_mac_without_pico": (
            "WIDERLEGT als drop-in: USBLITER8_ALT_BACKEND raw_token_data braucht "
            "PIO-FS-Bit-Timing+IRQ-Maske; MacLibusbBackend liefert nur ep0 control/identify."
        ),
        "mac_can_open_1227": "THEORETISCH mit Admin-VDM + libusb detach; ohne raw_token_data kein PWND",
        "class": "technische Grenze (P1+P6), nicht fehlende Python-Implementierung allein",
    }
    return row


async def probe_installroot(appsvc: AppServiceService) -> dict:
    out: dict = {"attempts": []}
    try:
        roots = await appsvc.invoke(LIST_ROOTS, {"rootPoint": {"relative": "/"}})
        out["list_roots"] = roots
    except Exception as e:
        out["list_roots_error"] = f"{type(e).__name__}: {e}"

    # Schema unknown — capture server errors for reverse engineering (no flash).
    stubs = (
        {},
        {"rootIdentifier": {"relative": "developer"}},
        {"rootPoint": {"relative": "/"}, "payloadURL": {"relative": "file:///dev/null"}},
        {
            "rootPoint": {"relative": "/private/var/tmp/com.apple.CoreDevice"},
        },
    )
    for i, args in enumerate(stubs):
        row = {"i": i, "args": args}
        try:
            row["response"] = await appsvc.invoke(INSTALL_ROOT, args)
            row["ok"] = True
        except Exception as e:
            row["ok"] = False
            row["error"] = f"{type(e).__name__}: {e}"
        out["attempts"].append(row)
    return out


async def dyld_env_probe(rsd) -> dict:
    """Launch SB with DYLD_* env pointing at staged non-executable blob — observe policy, not markers."""
    marker = f"not_a_dylib_{uuid.uuid4().hex[:8]}"
    staged_path = ""
    async with FileServiceService(rsd, Domain.TEMPORARY) as fs:
        name = f"{marker}.dylib"
        await fs.set_file_contents(name, b"\xca\xfe\xba\xbe")
        staged_path = await fs.get_real_path(name)
    env = {
        "DYLD_INSERT_LIBRARIES": staged_path,
        "DYLD_PRINT_LIBRARIES": "1",
        "DYLD_PRINT_APIS": "1",
    }
    row = {"staged_path": staged_path, "env_keys": list(env)}
    try:
        async with AppServiceService(rsd) as appsvc:
            resp = await appsvc.launch_application(
                "com.apple.SoundBoard",
                kill_existing=False,
                environment=env,
            )
        row["launch_ok"] = True
        row["resp_tail"] = str(resp)[:500]
    except Exception as e:
        row["launch_ok"] = False
        row["error"] = f"{type(e).__name__}: {e}"
    row["proves_own_code"] = False
    row["hypothesis"] = "If launch fails or ignores insert, AMFI blocks dyld interposition"
    return row


async def spawn_system_helpers(rsd) -> dict:
    """Try spawning preinstalled DeveloperDiskImage tools if paths exist."""
    candidates = (
        "/usr/libexec/debugserver",
        "/Developer/usr/bin/debugserver",
        "/usr/bin/xctest",
        "/usr/libexec/testmanagerd",
    )
    rows = []
    async with AppServiceService(rsd) as appsvc:
        for path in candidates:
            r = {"path": path}
            try:
                r["result"] = await appsvc.spawn_executable(path, ["--help"])
                r["ok"] = True
            except Exception as e:
                r["ok"] = False
                r["error"] = f"{type(e).__name__}: {e}"
            rows.append(r)
    return {"spawn_system": rows}


async def main_async(out: Path) -> dict:
    report = {
        "schema": "luna.no_pico_exec_hunt.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "own_code_executed": "NEIN",
        "mac_usb": mac_usb_feasibility(),
    }
    rsds = await get_tunneld_devices(TUNNEL)
    rsd = next((r for r in rsds if getattr(r, "udid", "").startswith(UDID_PREFIX)), None)
    if not rsd:
        report["error"] = "no_rsd"
        return report
    try:
        async with AppServiceService(rsd) as appsvc:
            report["installroot_probe"] = await probe_installroot(appsvc)
        report["dyld_env_probe"] = await dyld_env_probe(rsd)
        report["spawn_helpers"] = await spawn_system_helpers(rsd)
    finally:
        await rsd.close()
    any_spawn = any(x.get("ok") for x in report.get("spawn_helpers", {}).get("spawn_system", []))
    any_install = any(x.get("ok") for x in report.get("installroot_probe", {}).get("attempts", []))
    report["verdict"] = {
        "installroot_works": any_install,
        "spawn_preinstalled_dev_binary": any_spawn,
        "own_code_path_found": False,
    }
    return report


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, default=OUT_DEFAULT)
    args = ap.parse_args()
    stamp = datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
    out = args.out / f"no_pico_{stamp}.json"
    report = asyncio.run(main_async(args.out))
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=2, default=str), encoding="utf-8")
    md = args.out / "NO_PICO_EXEC_VERDICT.md"
    lines = [
        f"# No-Pico Exec Hunt — {stamp}",
        "",
        f"**Eigener Code:** {report.get('own_code_executed', 'NEIN')}",
        "",
        "## Mac USB / usbliter8 ohne Pico",
        "",
        f"- {report.get('mac_usb', {}).get('verdict', {})}",
        "",
        "## installroot",
        "",
    ]
    ir = report.get("installroot_probe", {})
    if ir.get("list_roots_error"):
        lines.append(f"- list_roots: `{ir['list_roots_error']}`")
    elif ir.get("list_roots"):
        lines.append(f"- list_roots: keys `{list(ir['list_roots'].keys())[:12]}`")
    for att in ir.get("attempts", []):
        lines.append(f"- attempt {att['i']}: ok={att.get('ok')} err={att.get('error', '')[:120]}")
    lines.extend(["", "## DYLD-Probe (SoundBoard)", ""])
    dy = report.get("dyld_env_probe", {})
    lines.append(f"- launch_ok={dy.get('launch_ok')} error={dy.get('error', '')[:160]}")
    lines.append("")
    lines.append(f"Artefakt: `{out}`")
    md.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(json.dumps({"wrote": str(out), "verdict": report.get("verdict")}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())