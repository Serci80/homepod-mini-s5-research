#!/bin/zsh
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/env_mobile.sh
export PYTHONWARNINGS=ignore
UDID="${UDID:-}"  # required: export UDID=<YOUR_UDID>
OUT="evidence/runs/$(date +%Y%m%d_%H%M%S)_lockdown_services"
mkdir -p "$OUT"

echo "== usbmux ==" | tee "$OUT/meta.txt"
pymobiledevice3 usbmux list 2>&1 | tee "$OUT/usbmux.json"

echo "== lockdown get ==" | tee -a "$OUT/meta.txt"
pymobiledevice3 lockdown get --udid "$UDID" 2>&1 | tee "$OUT/lockdown_get.txt" | head -60

echo "== try start os_trace_relay ==" | tee -a "$OUT/meta.txt"
pymobiledevice3 lockdown service com.apple.os_trace_relay --udid "$UDID" 2>&1 | tee "$OUT/svc_os_trace.txt" | head -30 || true

echo "== try start syslog_relay ==" | tee -a "$OUT/meta.txt"
pymobiledevice3 lockdown service com.apple.syslog_relay --udid "$UDID" 2>&1 | tee "$OUT/svc_syslog.txt" | head -30 || true

echo "== developer discover ==" | tee -a "$OUT/meta.txt"
pymobiledevice3 lockdown info --udid "$UDID" 2>&1 | tee "$OUT/lockdown_info.txt" | head -40 || true

# Python probe with traceback
python3 - <<PY 2>"$OUT/python_probe_err.txt" | tee "$OUT/python_probe.txt"
import asyncio, traceback
from pymobiledevice3.lockdown import create_using_usbmux
from pymobiledevice3.services.os_trace import OsTraceService
from pymobiledevice3.services.syslog import SyslogService

async def main():
    ld = await create_using_usbmux(serial="$UDID")
    print("paired", ld.paired, "product", ld.product_type, "version", ld.product_version)
    # list known lockdown values related to services if available
    try:
        vals = await ld.get_value()
        keys = sorted(vals.keys()) if isinstance(vals, dict) else []
        print("value_keys_n", len(keys))
        for k in keys:
            if any(x in k.lower() for x in ("devel", "log", "trace", "syslog", "diag", "secure")):
                print("key", k, "=>", vals.get(k))
    except Exception as e:
        print("get_value_err", type(e).__name__, e)

    for name, cls in (("os_trace", OsTraceService), ("syslog_relay", SyslogService)):
        print("--- start", name)
        try:
            svc = cls(lockdown=ld)
            await svc.__aenter__()
            print(name, "ENTER_OK", getattr(svc, "service", None))
            # try read with short timeout
            try:
                if name == "os_trace":
                    agen = svc.syslog()
                    item = await asyncio.wait_for(agen.__anext__(), timeout=5)
                    print(name, "FIRST", item)
                else:
                    agen = svc.watch()
                    item = await asyncio.wait_for(agen.__anext__(), timeout=5)
                    print(name, "FIRST", item[:200] if isinstance(item, (str, bytes)) else item)
            except asyncio.TimeoutError:
                print(name, "NO_LINE_IN_5s")
            except Exception as e:
                print(name, "READ_ERR", type(e).__name__, e)
            await svc.__aexit__(None, None, None)
        except Exception as e:
            print(name, "START_ERR", type(e).__name__, e)
            traceback.print_exc()

asyncio.run(main())
PY

echo "OUT=$OUT"
wc -l "$OUT"/* | tee -a "$OUT/meta.txt"
