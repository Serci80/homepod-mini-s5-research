#!/usr/bin/env python3
"""
Mac-side gate check before attaching Pico/usbliter8.
Classifies Apple USB PIDs the same way as homepod_dfu_policy.h.
Does not run any exploit. Exit 0 only if 0x1227 is on the bus.
"""
from __future__ import annotations

import re
import subprocess
import sys

VID_APPLE = 1452  # 0x05AC
MODES = {
    0x1227: ("DFU_0x1227", True),
    0x1281: ("Recovery_0x1281", False),
    0x12AC: ("RestoreOS_0x12AC", False),
    0x12B0: ("BootedOS_0x12B0", False),
    0xF014: ("PortDFU_0xF014", False),
    0xF015: ("PortDFU_0xF015", False),
}


def apple_pids() -> list[tuple[int, str]]:
    raw = subprocess.check_output(["ioreg", "-p", "IOUSB", "-l", "-w0"], text=True, errors="replace")
    blocks = re.split(r"\+-o ", raw)
    out: list[tuple[int, str]] = []
    for b in blocks:
        vm = re.search(r'"idVendor" = (\d+)', b)
        if not vm or int(vm.group(1)) != VID_APPLE:
            continue
        pm = re.search(r'"idProduct" = (\d+)', b)
        nm = re.search(r'"USB Product Name" = "([^"]*)"', b)
        if pm:
            out.append((int(pm.group(1)), nm.group(1) if nm else "?"))
    return out


def main() -> int:
    devices = apple_pids()
    if not devices:
        print("GATE=BLOCKED reason=no_apple_usb")
        print("usbliter8: attach only when SecureROM DFU 0x1227 is present.")
        return 2

    usable = False
    for pid, name in devices:
        label, ok = MODES.get(pid, (f"Other_0x{pid:04X}", False))
        print(f"usb PID=0x{pid:04X} mode={label} name={name!r} exploit_ok={ok}")
        if ok:
            usable = True

    if usable:
        print("GATE=OPEN — SecureROM DFU 0x1227 seen; Pico/usbliter8 may attach (CPID must be 0x8006).")
        return 0

    print("GATE=BLOCKED — no 0x1227. Soft/Coldboot/Restore do not produce DFU on this HomePod.")
    print("Do not flash/run usbliter8 against 0x12B0/0x1281/0x12AC/0xF014.")
    return 1


if __name__ == "__main__":
    sys.exit(main())
