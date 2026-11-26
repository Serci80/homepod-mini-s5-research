#!/usr/bin/env python3
"""Controlled LLDB attach probe via debugproxy port-forward (userspace tunneld)."""
from __future__ import annotations

import asyncio
import json
import re
import subprocess
from datetime import datetime, timezone
from pathlib import Path

from pymobiledevice3.remote.remote_service_discovery import RemoteServiceDiscoveryService
from pymobiledevice3.services.dvt.instruments.dvt_provider import DvtProvider
from pymobiledevice3.services.dvt.instruments.device_info import DeviceInfo
from pymobiledevice3.tcp_forwarder import LockdownTcpForwarder
from pymobiledevice3.tunneld.api import get_tunneld_devices

DEBUGPROXY = "com.apple.internal.dt.remote.debugproxy"
TUNNEL = ("127.0.0.1", 49151)
UDID = "00008006-001C83020C03402E"
OUT_BASE = Path(__file__).resolve().parent / "lldb_attach_runs"


async def pick_rsd() -> RemoteServiceDiscoveryService:
    rsds = await get_tunneld_devices(TUNNEL)
    for r in rsds:
        if getattr(r, "udid", None) == UDID:
            return r
    if not rsds:
        raise RuntimeError("no_rsd")
    return rsds[0]


async def forward_debugproxy(rsd: RemoteServiceDiscoveryService) -> tuple[LockdownTcpForwarder, asyncio.Task, int]:
    listening = asyncio.Event()
    fwd = LockdownTcpForwarder(rsd, 0, DEBUGPROXY, listening_event=listening)
    task = asyncio.create_task(fwd.start(address="127.0.0.1"))
    await listening.wait()
    port = fwd.listening_port
    if port is None:
        raise RuntimeError("forwarder_no_port")
    return fwd, task, port


def run_lldb_batch(port: int, pid: int, remote_path: str, local_target: Path | None) -> dict:
    cmds = ["platform select remote-ios"]
    if local_target and local_target.is_file():
        cmds.append(f'target create "{local_target}"')
        cmds.append(f'script lldb.target.module[0].SetPlatformFileSpec(lldb.SBFileSpec("{remote_path}"))')
    else:
        cmds.append(f'target create --sysroot / "{remote_path}"')
    cmds.extend(
        [
            f"process connect connect://127.0.0.1:{port}",
            f"process attach --pid {pid}",
            "register read pc",
            "process detach",
            "quit",
        ]
    )
    script = "\n".join(cmds)
    p = subprocess.run(
        ["lldb", "--no-lldbinit", "-b"],
        input=script + "\n",
        capture_output=True,
        text=True,
        timeout=120,
    )
    return {
        "lldb_rc": p.returncode,
        "commands": cmds,
        "stdout": p.stdout,
        "stderr": p.stderr,
    }


async def main() -> int:
    stamp = datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
    out_dir = OUT_BASE / stamp
    out_dir.mkdir(parents=True, exist_ok=True)

    report: dict = {
        "schema": "luna.lldb_attach_probe.v1",
        "utc": datetime.now(timezone.utc).isoformat(),
        "udid": UDID,
    }

    rsd = await pick_rsd()
    try:
        async with DvtProvider(rsd) as dvt, DeviceInfo(dvt) as di:
            target_name = "logd_helper"
            pid = None
            remote_path = f"/usr/libexec/{target_name}"
            for ent in await di.proclist():
                if ent.get("name") == target_name:
                    pid = ent.get("pid")
                    remote_path = ent.get("realAppName") or f"/usr/libexec/{target_name}"
                    break
            if not pid:
                report["error"] = "target_process_not_found"
                (out_dir / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
                return 1

        sym_roots = list(
            Path.home().glob("Library/Developer/Xcode/iOS DeviceSupport/AudioAccessory5,1 27.2.1*/Symbols")
        )
        local_target = None
        for root in sym_roots:
            candidate = root / "usr/libexec/logd_helper"
            if candidate.is_file():
                local_target = candidate
                break

        fwd, fwd_task, port = await forward_debugproxy(rsd)
        try:
            report["pid"] = pid
            report["remote_path"] = remote_path
            report["local_target"] = str(local_target) if local_target else None
            report["forward_port"] = port
            report["lldb"] = run_lldb_batch(port, pid, remote_path, local_target)
            ok = report["lldb"]["lldb_rc"] == 0 and "attached" in report["lldb"]["stdout"].lower()
            report["attach_ok_heuristic"] = ok
            report["root_cause"] = (
                "debugproxy/coredevice.debugserverproxy are UsesRemoteXPC; "
                "TCP forward to lldb is not gdb-remote — RemoteXPC handshake times out."
            )
        finally:
            fwd.stop()
            await asyncio.gather(fwd_task, return_exceptions=True)

        (out_dir / "lldb_stdout.txt").write_text(report["lldb"]["stdout"], encoding="utf-8")
        (out_dir / "lldb_stderr.txt").write_text(report["lldb"]["stderr"], encoding="utf-8")
        (out_dir / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
        print(json.dumps({"out": str(out_dir), "attach_ok": report.get("attach_ok_heuristic")}, indent=2))
        return 0 if report.get("attach_ok_heuristic") else 2
    finally:
        await rsd.close()


if __name__ == "__main__":
    raise SystemExit(asyncio.run(main()))