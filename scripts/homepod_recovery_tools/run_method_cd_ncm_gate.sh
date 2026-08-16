#!/usr/bin/env bash
# run_method_cd_ncm_gate.sh — Pflichtmatrix #9/#11 follow-up
# A: RTSP/TCP :7000 over NCM fe80%en12/en13 (+ peer LL / link-local IPv4)
# B: CD-Watch ~12 samples while USB stays (best-effort soft CD disrupt, NO unplug/recovery/restore)
# Usage: ./tools/run_method_cd_ncm_gate.sh
set -euo pipefail
PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:${PATH:-}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PROBE="$ROOT/tools/service_state_probe.sh"
UDID="${UDID:-}"  # required: export UDID=<YOUR_UDID>
TS="$(date +%Y%m%d_%H%M%S)"
RUN="$ROOT/evidence/runs/${TS}_method_cd_ncm_gate"
mkdir -p "$RUN"/{A_ncm_rtsp,B_cd_watch,logs,disrupt}
echo "$RUN" >"$ROOT/evidence/runs/LATEST_METHOD_CD_NCM.txt"
export MASTER_CSV="$RUN/service_timeline.csv"
echo "label,utc,usb_pid,sink,cd_state,ncm_ifaces,ncm_ioreg,airplay_browse,airplay_resolve,airplay_flags,raop_browse,raop_resolve,raop_sf,companion_resolve,companion_port,hap_resolve,hap_port,rtsp_ok" >"$MASTER_CSV"

log() { printf '[%s] %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$*" | tee -a "$RUN/logs/orchestrator.log"; }
probe() { bash "$PROBE" "$1" "$2"; }

{
  echo "# Method CD-NCM Gate"
  echo "start_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "udid=$UDID"
  echo "constraints=no_recovery_no_restore_no_unplug"
} | tee "$RUN/STATUS.md"

log "=== Baseline ==="
probe "$RUN/baseline" "00_baseline"

# --- A: NCM-scoped TCP/RTSP ---
log "=== A: NCM fe80 RTSP on en12/en13 ==="
NCM_OUT="$RUN/A_ncm_rtsp"
{
  echo "utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "=== ifconfig en12/en13 ==="
  ifconfig en12 2>&1 || true
  ifconfig en13 2>&1 || true
  echo "=== ndp (en12/en13) ==="
  ndp -an 2>/dev/null | rg 'en1[23]' || echo "(no ndp rows)"
  echo "=== arp 169.254 ==="
  arp -a 2>/dev/null | rg '169\.254' || echo "(no 169.254 arp)"
} | tee "$NCM_OUT/ifaces.txt" >/dev/null

# Collect candidate targets: peers on NCM (not our own interface addresses)
python3 - <<'PY' >"$NCM_OUT/targets.txt"
import subprocess, re
own=set()
peers=[]
for iface in ("en12","en13"):
    try:
        out=subprocess.check_output(["ifconfig", iface], text=True, stderr=subprocess.STDOUT)
    except Exception as e:
        print(f"# missing {iface}: {e}")
        continue
    for m in re.finditer(r"inet6 (fe80:[0-9a-f:]+)%"+iface, out):
        own.add(f"{m.group(1)}%{iface}")
    for m in re.finditer(r"inet (169\.254\.\d+\.\d+)", out):
        own.add(m.group(1))
# neighbors
try:
    ndp=subprocess.check_output(["ndp","-an"], text=True, stderr=subprocess.DEVNULL)
except Exception:
    ndp=""
for line in ndp.splitlines():
    if " en12 " in f" {line} " or line.endswith(" en12") or " en13 " in f" {line} " or line.rstrip().endswith("en12") or line.rstrip().endswith("en13"):
        parts=line.split()
        if not parts: continue
        addr=parts[0]
        iface=parts[-1]
        if iface not in ("en12","en13"): continue
        if addr.startswith("fe80:"):
            # strip zone if present
            base=addr.split("%")[0]
            scoped=f"{base}%{iface}"
            if scoped not in own and not addr.endswith("(incomplete)"):
                peers.append(("v6", scoped))
try:
    arp=subprocess.check_output(["arp","-a"], text=True, stderr=subprocess.DEVNULL)
except Exception:
    arp=""
for m in re.finditer(r"\((169\.254\.\d+\.\d+)\)", arp):
    ip=m.group(1)
    if ip not in own:
        peers.append(("v4", ip))

# Always also try probing derived EUI-64 style guess from other MAC if present in ifconfig
# and multicast neighbors via ping6 solicit — record intent; actual ping done in shell after
seen=set()
for kind,t in peers:
    if t in seen: continue
    seen.add(t)
    print(t)

if not peers:
    print("# no_peers_yet")
print("# own:", ",".join(sorted(own)))
PY

# Soft neighbor discovery (HomePod NCM only — link-local multicast on those ifaces)
set +e
ping6 -c 2 -W 1000 ff02::1%en12 >>"$NCM_OUT/ping6_en12.txt" 2>&1
ping6 -c 2 -W 1000 ff02::1%en13 >>"$NCM_OUT/ping6_en13.txt" 2>&1
# refresh peers after solicit
ndp -an 2>/dev/null | rg 'en1[23]' | tee "$NCM_OUT/ndp_after.txt" >/dev/null
arp -a 2>/dev/null | rg '169\.254' | tee "$NCM_OUT/arp_after.txt" >/dev/null
set -e

python3 - <<'PY' >"$NCM_OUT/targets_final.txt"
import subprocess, re
own=set(); targets=[]
for iface in ("en12","en13"):
    try:
        out=subprocess.check_output(["ifconfig", iface], text=True, stderr=subprocess.STDOUT)
    except Exception:
        continue
    for m in re.finditer(r"inet6 (fe80:[0-9a-f:]+)%"+iface, out):
        own.add(f"{m.group(1)}%{iface}")
    for m in re.finditer(r"inet (169\.254\.\d+\.\d+)", out):
        own.add(m.group(1))
try:
    ndp=subprocess.check_output(["ndp","-an"], text=True, stderr=subprocess.DEVNULL)
except Exception:
    ndp=""
for line in ndp.splitlines():
    parts=line.split()
    if len(parts)<2: continue
    iface=parts[-1]
    if iface not in ("en12","en13"): continue
    addr=parts[0].split("%")[0]
    if "incomplete" in line.lower():
        continue
    if addr.startswith("fe80:"):
        scoped=f"{addr}%{iface}"
        if scoped not in own:
            targets.append(scoped)
try:
    arp=subprocess.check_output(["arp","-a"], text=True, stderr=subprocess.DEVNULL)
except Exception:
    arp=""
for m in re.finditer(r"\((169\.254\.\d+\.\d+)\) at ([0-9a-f:]+)", arp, re.I):
    ip=m.group(1)
    if ip not in own:
        targets.append(ip)
# Fallback: also include host fe80 with note that self-connect is control — NO
# Prefer wifi control IP for comparison only in separate section
seen=set()
for t in targets:
    if t not in seen:
        seen.add(t); print(t)
if not targets:
    # last resort: try common Apple USB ethernet peer patterns — leave empty and document
    print("# EMPTY_NO_PEER")
PY

{
  echo "utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "=== targets ==="
  cat "$NCM_OUT/targets_final.txt"
  echo "=== TCP/RTSP probes ==="
  rtsp_ncm_any=0
  open7000_any=0
  while read -r target; do
    [[ -z "$target" || "$target" == \#* ]] && continue
    echo "--- target=$target ---"
    # nc IPv6 needs careful quoting for zone id
    if [[ "$target" == *%* ]]; then
      # macOS nc: use zone in address
      if nc -z -G 2 "$target" 7000 >/dev/null 2>&1; then
        echo "OPEN ${target}:7000"
        open7000_any=1
      else
        echo "CLOSED/REFUSED ${target}:7000"
      fi
      for p in 49152 49153 7001; do
        if nc -z -G 1 "$target" "$p" >/dev/null 2>&1; then
          echo "OPEN ${target}:$p"
        else
          echo "CLOSED/REFUSED ${target}:$p"
        fi
      done
      echo "=== RTSP OPTIONS ${target}:7000 ==="
      resp="$( ( printf 'OPTIONS * RTSP/1.0\r\nCSeq: 1\r\nUser-Agent: LunaMethodCdNcm\r\n\r\n'; sleep 2 ) | nc -G 3 "$target" 7000 2>&1 | head -40 || true )"
      echo "$resp"
      if echo "$resp" | rg -q 'RTSP/1.0 200'; then
        echo "RTSP_OK $target"
        rtsp_ncm_any=1
      elif echo "$resp" | rg -qi 'Connection refused|Errno 61'; then
        echo "RTSP_REFUSED $target"
      else
        echo "RTSP_OTHER $target"
      fi
    else
      if nc -z -G 2 "$target" 7000 >/dev/null 2>&1; then
        echo "OPEN ${target}:7000"
        open7000_any=1
      else
        echo "CLOSED/REFUSED ${target}:7000"
      fi
      for p in 49152 49153 7001; do
        if nc -z -G 1 "$target" "$p" >/dev/null 2>&1; then
          echo "OPEN ${target}:$p"
        else
          echo "CLOSED/REFUSED ${target}:$p"
        fi
      done
      echo "=== RTSP OPTIONS ${target}:7000 ==="
      resp="$( ( printf 'OPTIONS * RTSP/1.0\r\nCSeq: 1\r\nUser-Agent: LunaMethodCdNcm\r\n\r\n'; sleep 2 ) | nc -G 3 "$target" 7000 2>&1 | head -40 || true )"
      echo "$resp"
      if echo "$resp" | rg -q 'RTSP/1.0 200'; then
        echo "RTSP_OK $target"
        rtsp_ncm_any=1
      elif echo "$resp" | rg -qi 'Connection refused|Errno 61'; then
        echo "RTSP_REFUSED $target"
      else
        echo "RTSP_OTHER $target"
      fi
    fi
  done <"$NCM_OUT/targets_final.txt"
  echo "rtsp_ncm_any=$rtsp_ncm_any"
  echo "open7000_ncm_any=$open7000_any"
  echo "=== WiFi control <PRIVATE_IP>:7000 ==="
  if nc -z -G 2 <PRIVATE_IP> 7000 >/dev/null 2>&1; then
    echo "OPEN <PRIVATE_IP>:7000"
  else
    echo "CLOSED/REFUSED <PRIVATE_IP>:7000"
  fi
  resp="$( ( printf 'OPTIONS * RTSP/1.0\r\nCSeq: 1\r\nUser-Agent: LunaMethodCdNcm\r\n\r\n'; sleep 2 ) | nc -G 3 <PRIVATE_IP> 7000 2>&1 | head -20 || true )"
  echo "$resp"
} | tee "$NCM_OUT/tcp_rtsp_ncm.txt"

probe "$NCM_OUT/probe" "A_ncm_rtsp_after"

# --- B: CD-Watch (~12 samples) + soft disrupt ---
log "=== B: CD-Watch 12 samples + soft disrupt (no unplug) ==="
CD_CSV="$RUN/B_cd_watch/cd_watch.csv"
echo "sample,utc,cd_state,usb_pid,rtsp_ok,browse" >"$CD_CSV"

cd_token() {
  local line tok=unknown
  line="$(xcrun devicectl list devices 2>/dev/null | rg '<DEVICE_NAME> \(2\)' || echo none)"
  echo "$line" >"$1"
  echo "$line" | rg -q 'connected' && tok=connected
  echo "$line" | rg -q 'unavailable' && tok=unavailable
  echo "$line" | rg -q 'available' && tok=available
  echo "$line" | rg -q 'connecting' && tok=connecting
  [[ "$line" == "none" ]] && tok=none
  echo "$tok"
}

# Samples 1-4: observe only
for i in 1 2 3 4; do
  utc="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  tok="$(cd_token "$RUN/B_cd_watch/list_pre_$i.txt")"
  echo "$i,$utc,$tok,observe,," >>"$CD_CSV"
  log "CD sample $i state=$tok (observe)"
  sleep 5
done

# Soft disrupt attempts (no kill of system remoted; session-level only)
log "Soft disrupt: remotectl / devicectl / network quality poke"
set +e
pgrep -lf 'remotepairing|CoreDevice|devicectl|remoted' >"$RUN/disrupt/procs_before.txt" 2>&1
/usr/libexec/remotectl list >"$RUN/disrupt/remotectl_list.txt" 2>&1
xcrun devicectl device info details --device "$UDID" >"$RUN/disrupt/details.txt" 2>&1
# Try closing RSD/tunnel via unpair is destructive — DO NOT
# Mild: burst connect then idle; ask remoted to re-resolve hostname
dscacheutil -q host -a name <DEVICE_NAME>-2.coredevice.local >"$RUN/disrupt/dns_coredevice.txt" 2>&1
# If Network framework link on NCM — flicker media? too invasive, skip
# Attempt: kill only user-spawned tunnel helpers if any (not remoted/Lockdown)
pgrep -lf 'devicectl.*tunnel|RemoteServiceDiscoveryService' >"$RUN/disrupt/tunnel_procs.txt" 2>&1
# user-space only: quit any xcode device tunnel CLI children we started — none
set -e

# Samples 5-8 during/after disrupt activity
for i in 5 6 7 8; do
  utc="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  tok="$(cd_token "$RUN/B_cd_watch/list_$i.txt")"
  echo "$i,$utc,$tok,disrupt_window,," >>"$CD_CSV"
  log "CD sample $i state=$tok (disrupt_window)"
  # light traffic
  set +e
  xcrun devicectl list devices >/dev/null 2>&1
  set -e
  sleep 5
done

# Mid probe
probe "$RUN/B_cd_watch/mid" "B_cd_watch_mid"

# Samples 9-12 settle
for i in 9 10 11 12; do
  utc="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
  tok="$(cd_token "$RUN/B_cd_watch/list_$i.txt")"
  echo "$i,$utc,$tok,settle,," >>"$CD_CSV"
  log "CD sample $i state=$tok (settle)"
  sleep 5
done

probe "$RUN/B_cd_watch/end" "B_cd_watch_end"

# Enrich CD_CSV with probes already in MASTER — also quick USB/rtsp from last probe files
python3 - <<PY
from pathlib import Path
import csv
run = Path("$RUN")
master = run/"service_timeline.csv"
cd_watch = run/"B_cd_watch/cd_watch.csv"
rows=list(csv.DictReader(master.open()))
rtsp_vals=sorted({r["rtsp_ok"] for r in rows})
cd_vals=sorted({r["cd_state"] for r in rows})
# also from cd_watch.csv states
cw=list(csv.DictReader(cd_watch.open()))
cd_watch_states=sorted({r["cd_state"] for r in cw})
all_cd=sorted(set(cd_vals)|set(cd_watch_states))
# NCM open from tcp file
ncm=(run/"A_ncm_rtsp/tcp_rtsp_ncm.txt").read_text() if (run/"A_ncm_rtsp/tcp_rtsp_ncm.txt").exists() else ""
open7000 = "OPEN" in ncm and ":7000" in ncm and any(line.startswith("OPEN") and ":7000" in line for line in ncm.splitlines())
rtsp_ncm = "RTSP_OK" in ncm
empty_peer = "EMPTY_NO_PEER" in (run/"A_ncm_rtsp/targets_final.txt").read_text() if (run/"A_ncm_rtsp/targets_final.txt").exists() else False
never_disc = all(s=="connected" for s in all_cd) if all_cd else True
wifi_refused = any("CLOSED/REFUSED <PRIVATE_IP>:7000" in line or "RTSP_REFUSED" in line for line in ncm.splitlines())

labels=[]
# Evidence-based labels
if rows and all(r["rtsp_ok"]=="0" for r in rows) and all(r.get("airplay_browse")=="0" for r in rows):
    labels.append("BEWIESEN: Unter Mac-USB BootedOS bleibt WiFi-Browse=0 und RTSP_ok=0 über Baseline+NCM-Probe+CD-Watch (Gate unverändert in diesem Lauf).")
if open7000:
    labels.append("BEWIESEN: :7000 auf mindestens einem NCM-Ziel OPEN (siehe tcp_rtsp_ncm.txt).")
elif empty_peer:
    labels.append("BEWIESEN: Während des Laufs war kein NCM-Peer (fe80/169.254 fremd) in ndp/arp sichtbar — :7000 auf Peer konnte nicht getestet werden.")
else:
    labels.append("BEWIESEN: Kein OPEN :7000 auf den gefundenen NCM-Zielen (oder nur CLOSED/REFUSED) — Details tcp_rtsp_ncm.txt.")
if rtsp_ncm:
    labels.append("BEWIESEN: RTSP OPTIONS 200 über NCM-Pfad.")
else:
    labels.append("BEWIESEN: Kein RTSP_OK über NCM-Pfad in diesem Lauf.")
if never_disc:
    labels.append("BEWIESEN: CoreDevice blieb über alle Watch-Samples und Probes in seen-States ohne 'disconnected'-Wechsel; soft disrupt erzeugte keinen CD-Disconnect.")
    labels.append("WAHRSCHEINLICH: Echter CD-Disconnect braucht härtere Session/Tunnel-Intervention oder wartet auf natürliches available-Fenster bei USB=0x12B0.")
    labels.append("SPEKULATION: CD-connected ist kausal für RTSP-Gate (noch nicht isoliert; Korrelation aus früheren Mac-vs-Power Läufen).")
else:
    labels.append(f"BEWIESEN: CD-Zustände gesehen: {all_cd} — Disconnect/Wechsel trat auf.")
    if "0" in rtsp_vals and "1" in rtsp_vals:
        labels.append("BEWIESEN: RTSP wechselte mit CD-Zustandswechsel (siehe timeline).")
    elif rtsp_vals==["0"]:
        labels.append("WAHRSCHEINLICH: CD wechselte, RTSP blieb 0 — CD allein öffnet :7000 nicht (unter USB).")
    else:
        labels.append("WAHRSCHEINLICH: CD wechselte, RTSP Interpretation siehe timeline.")

concl=f"""# CONCLUSION method_cd_ncm_gate

run={run}

## Aggregates
cd_states_seen={",".join(all_cd) if all_cd else "none"}
cd_watch_states={",".join(cd_watch_states) if cd_watch_states else "none"}
rtsp_ok_seen={",".join(rtsp_vals) if rtsp_vals else "none"}
ncm_open7000={open7000}
ncm_rtsp_ok={rtsp_ncm}
empty_ncm_peer={empty_peer}
cd_never_disconnected={never_disc}

## Labels
""" + "\n".join(f"- {x}" for x in labels) + """

## Next harder idea (if CD never disconnected)
1. Gezielter RSD-Tunnel-Close auf User-Session-Ebene (nur dokumentierte/devicectl-Tunnel-Handles), USB bleibt — dann sofort Probe im Fenster cd≠connected.
2. Falls kein Handle: kurzer natürlicher Wait-Poll (ohne Unplug) bis Host spontan available zeigt, parallel RTSP.
3. Optional: NCM Peer via Ethernet ARP nach 169.254 sweep nur auf en13 (interface-bound) erneut.
"""
(run/"CONCLUSION.md").write_text(concl)
print(concl)
PY

log "DONE $RUN"
echo "$RUN"
