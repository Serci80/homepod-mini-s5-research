#!/bin/bash
# phase2_rsd_port_probe.sh — read-only TCP connect+recv on RSD local ports (no send).
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="${1:-$(date -u +%Y%m%d_%H%M%S)}"
LOGDIR="$ROOT/logs/phase2/$STAMP"
mkdir -p "$LOGDIR"
PORTS_JSON="$LOGDIR/dump_local_ports.json"
OUT="$LOGDIR/rsd_port_probe.txt"

/usr/libexec/remotectl dump-local-ports >"$PORTS_JSON" 2>&1

python3 - "$PORTS_JSON" "$OUT" <<'PY'
import json, socket, sys, time
from pathlib import Path

ports_file, out_file = sys.argv[1], sys.argv[2]
raw = Path(ports_file).read_text()
# dump-local-ports is JSON; parse
data = json.loads(raw)
lines = []
lines.append(f"PROBE_START\trsd_port_probe\tts={time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime())}")

for dev, info in data.items():
    if dev == "Local device":
        continue
    iface = info.get("interface-name", "?")
    for svc, meta in info.get("local-services", {}).items():
        port = int(meta.get("port", 0))
        host = "127.0.0.1"
        lines.append(f"PORT_BEGIN\t{svc}\tdevice={dev}\tport={port}\tiface={iface}")
        try:
            s = socket.create_connection((host, port), timeout=2.0)
            s.settimeout(2.0)
            lines.append("tcp_connect\tok")
            try:
                data = s.recv(128)
                lines.append(f"recv_bytes\t{len(data)}")
                if data:
                    lines.append("first_bytes_hex\t" + data[:64].hex())
                    if data.startswith(b"bplist00"):
                        lines.append("framing\tbplist00")
                    elif data.startswith(b"<?xml"):
                        lines.append("framing\tplist_xml")
                    else:
                        lines.append("framing\tunknown_binary")
                else:
                    lines.append("recv_event\tEOF_immediate")
            except socket.timeout:
                lines.append("recv_event\ttimeout_2s")
            except ConnectionResetError:
                lines.append("recv_event\tECONNRESET")
            s.close()
            lines.append("disconnect\tclosed")
        except ConnectionRefusedError:
            lines.append("tcp_connect\tECONNREFUSED")
        except socket.timeout:
            lines.append("tcp_connect\ttimeout")
        except OSError as e:
            lines.append(f"tcp_connect\terror errno={e.errno}")
        lines.append(f"PORT_END\t{svc}")

lines.append("PROBE_END\trc=0")
Path(out_file).write_text("\n".join(lines) + "\n")
print(out_file)
PY

cat "$OUT"
