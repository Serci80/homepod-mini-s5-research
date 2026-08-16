#!/bin/zsh
# Distinguish: service start fail vs open-but-silent vs first line.
# Run in your Terminal (needs usbmuxd), not agent sandbox.
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/env_mobile.sh
export PYTHONWARNINGS=ignore
UDID="${UDID:-}"  # required: export UDID=<YOUR_UDID>
OUT="evidence/runs/$(date +%Y%m%d_%H%M%S)_syslog_diagnose"
mkdir -p "$OUT"

echo "OUT=$OUT"
python3 - <<PY | tee "$OUT/diagnose.txt"
import asyncio, time, traceback
from pymobiledevice3.lockdown import create_using_usbmux
from pymobiledevice3.services.os_trace import OsTraceService
from pymobiledevice3.services.syslog import SyslogService

UDID = "$UDID"

async def try_legacy(ld, timeout=8.0):
    print("=== legacy syslog_relay ===", flush=True)
    t0 = time.monotonic()
    try:
        async with SyslogService(service_provider=ld) as svc:
            print(f"ENTER_OK dt={time.monotonic()-t0:.2f}s", flush=True)
            try:
                line = await asyncio.wait_for(svc.watch().__anext__(), timeout=timeout)
                print("FIRST_LINE", repr(line)[:200], flush=True)
            except asyncio.TimeoutError:
                print(f"NO_LINE_IN_{timeout}s (service open, silent)", flush=True)
    except Exception as e:
        print(f"START_ERR {type(e).__name__}: {e}", flush=True)
        traceback.print_exc()

async def try_ostrace(ld, timeout=8.0):
    print("=== os_trace_relay ===", flush=True)
    t0 = time.monotonic()
    try:
        svc = OsTraceService(lockdown=ld)
        # PidList first — proves service speaks protocol
        try:
            pids = await asyncio.wait_for(svc.get_pid_list(), timeout=10)
            payload = pids.get("Payload") if isinstance(pids, dict) else None
            n = len(payload) if isinstance(payload, dict) else "?"
            print(f"PidList_OK n={n} dt={time.monotonic()-t0:.2f}s", flush=True)
        except Exception as e:
            print(f"PidList_ERR {type(e).__name__}: {e}", flush=True)
            traceback.print_exc()
            return
        t1 = time.monotonic()
        try:
            agen = svc.syslog()
            entry = await asyncio.wait_for(agen.__anext__(), timeout=timeout)
            print(f"FIRST_ENTRY dt={time.monotonic()-t1:.2f}s msg={getattr(entry,'message',entry)!r}"[:240], flush=True)
        except asyncio.TimeoutError:
            print(f"NO_ENTRY_IN_{timeout}s (PidList worked)", flush=True)
        except Exception as e:
            print(f"SYSLOG_ERR {type(e).__name__}: {e}", flush=True)
            traceback.print_exc()
    except Exception as e:
        print(f"START_ERR {type(e).__name__}: {e}", flush=True)
        traceback.print_exc()

async def main():
    ld = await create_using_usbmux(serial=UDID)
    print("product", ld.product_type, "version", ld.product_version, "paired", ld.paired, flush=True)
    await try_legacy(ld)
    await try_ostrace(ld)

asyncio.run(main())
PY
