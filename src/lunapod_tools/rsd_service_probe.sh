#!/bin/bash
# rsd_service_probe.sh — read-only RSD reachability via remotectl + local TCP ports
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="${1:-$ROOT/logs/phase2/rsd_service_probe_$STAMP}"
DEVICE="${DEVICE:-ncm-1}"
REMOTECTL="${REMOTECTL:-/usr/libexec/remotectl}"
TIMEOUT_SEC="${TIMEOUT_SEC:-4}"
mkdir -p "$LOGDIR"

SERVICES=(
  "com.apple.osanalytics.logTransfer"
  "com.apple.osanalytics.logRelay"
  "com.apple.mobile.lockdown.remote.untrusted"
  "com.apple.internal.dt.coredevice.untrusted.tunnelservice"
  "com.apple.mobile.insecure_notification_proxy.remote"
  "com.apple.mobile.insecure_notification_proxy.shim.remote"
)

OUT="$LOGDIR/rsd_service_probe.stdout.txt"
{
  echo "PROBE_START	rsd_service_probe"
  echo "device	$DEVICE"
  echo "timeout_sec	$TIMEOUT_SEC"
  echo "ts_utc	$(date -u +%Y-%m-%dT%H:%M:%SZ)"

  echo "PHASE	dump_local_ports"
  "$REMOTECTL" dump-local-ports >"$LOGDIR/dump_local_ports.json" 2>&1 || true
  cat "$LOGDIR/dump_local_ports.json"

  echo "PHASE	tcp_local_ports"
  python3 - "$LOGDIR/dump_local_ports.json" <<'PY'
import json, socket, sys
from pathlib import Path
data = json.loads(Path(sys.argv[1]).read_text())
for dev, info in data.items():
    if dev == "Local device":
        continue
    for svc, meta in info.get("local-services", {}).items():
        port = int(meta.get("port", 0))
        print(f"TCP_BEGIN\t{svc}\tport={port}\tdevice={dev}")
        try:
            s = socket.create_connection(("127.0.0.1", port), timeout=2.0)
            s.settimeout(2.0)
            print("tcp_connect	ok")
            try:
                buf = s.recv(128)
                print(f"recv_bytes	{len(buf)}")
                if buf:
                    print("first_bytes_hex	" + buf[:64].hex())
            except socket.timeout:
                print("recv_event	timeout")
            except ConnectionResetError:
                print("recv_event	ECONNRESET")
            s.close()
        except ConnectionRefusedError:
            print("tcp_connect	ECONNREFUSED")
        except OSError as e:
            print(f"tcp_connect	error errno={e.errno}")
        print(f"TCP_END	{svc}")
PY

  for svc in "${SERVICES[@]}"; do
    echo "SERVICE_BEGIN	$svc"

    uses_rpxc=$("$REMOTECTL" get-property "$DEVICE" "$svc" UsesRemoteXPC 2>/dev/null | tail -1 | sed 's/.*=> //' || echo "unknown")
    echo "UsesRemoteXPC	$uses_rpxc"

    echo "METHOD	heartbeat"
    errf="$LOGDIR/.hb_${svc//\./_}.stderr"
    perl -e "alarm $TIMEOUT_SEC; exec @ARGV" -- \
      "$REMOTECTL" heartbeat "$DEVICE" 2>"$errf"
    ec=$?
    echo "heartbeat_exit	$ec"
    echo "heartbeat_stderr	$(tr '\n' ' ' <"$errf" | head -c 200)"

    echo "METHOD	netcat_connect_only"
    errf="$LOGDIR/.nc_${svc//\./_}.stderr"
    perl -e "alarm $TIMEOUT_SEC; exec @ARGV" -- \
      "$REMOTECTL" netcat "$DEVICE" "$svc" </dev/null 2>"$errf"
    ec=$?
    echo "netcat_exit	$ec"
    echo "netcat_stderr	$(tr '\n' ' ' <"$errf" | head -c 200)"

    echo "SERVICE_END	$svc"
  done

  echo "PROBE_END	rc=0"
} | tee "$OUT"

echo "Logs: $LOGDIR"
wc -l "$OUT"
