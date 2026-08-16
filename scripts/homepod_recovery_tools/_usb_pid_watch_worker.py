#!/usr/bin/env python3
import json, time, sys
from datetime import datetime, timezone
import usb.core
out_path, target_s, timeout_s = sys.argv[1], sys.argv[2], float(sys.argv[3])
target = int(target_s, 0)
events, last, hit = [], None, None
t0 = time.perf_counter()
while time.perf_counter() - t0 < timeout_s:
    try:
        pids = sorted(int(d.idProduct) for d in usb.core.find(find_all=True, idVendor=0x05AC) or [])
    except Exception as e:
        pids = [f"err:{e}"]
    if pids != last:
        ev = {
            "t_mono": time.perf_counter() - t0,
            "utc": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%S.%fZ"),
            "apple_pids": [f"0x{p:04x}" if isinstance(p, int) else p for p in pids],
        }
        events.append(ev)
        last = pids
        if target in [p for p in pids if isinstance(p, int)]:
            hit = ev
            break
    time.sleep(0.05)
open(out_path, "w").write(json.dumps({"events": events, "hit": hit}, indent=2) + "\n")
sys.exit(0 if hit else 4)
