#!/usr/bin/env python3
"""Capture HRT serial output; save JSON blocks to research_tool/logs/."""
import argparse
import pathlib
import re
import sys
import time

try:
    import serial
except ImportError:
    print("pip install pyserial", file=sys.stderr)
    sys.exit(1)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("port", help="e.g. /dev/cu.usbmodem1101")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--logs", type=pathlib.Path, default=None)
    args = ap.parse_args()
    root = pathlib.Path(__file__).resolve().parents[1]
    logdir = args.logs or (root / "logs")
    logdir.mkdir(parents=True, exist_ok=True)

    ser = serial.Serial(args.port, args.baud, timeout=0.2)
    print(f"listening on {args.port}", flush=True)
    buf = ""
    boot_n = 1
    while True:
        chunk = ser.read(256).decode("utf-8", errors="replace")
        if chunk:
            sys.stdout.write(chunk)
            sys.stdout.flush()
            buf += chunk
            while True:
                m = re.search(r"(\{\"boot_id\":.*?\n\}\n)", buf, re.S)
                if not m:
                    break
                js = m.group(1)
                path = logdir / f"boot_{boot_n:04d}.json"
                path.write_text(js)
                print(f"\n[saved {path}]\n", flush=True)
                boot_n += 1
                buf = buf[m.end() :]
        time.sleep(0.01)

if __name__ == "__main__":
    main()
