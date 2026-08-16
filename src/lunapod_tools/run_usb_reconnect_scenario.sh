#!/bin/bash
# run_usb_reconnect_scenario.sh — Phase 4 usb_reconnect mit Vor/Nach-Erfassung.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="${1:-$ROOT/logs/phase4/usb_reconnect_$STAMP}"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
DOMAINS="$ROOT/tools/lockdown_domain_candidates.txt"
WAIT_RECONNECT="${WAIT_RECONNECT:-120}"
LISTEN_POST="${LISTEN_POST:-45}"
SETTLE_AFTER="${SETTLE_AFTER:-10}"
AFTER_RETRIES="${AFTER_RETRIES:-6}"
AFTER_RETRY_SLEEP="${AFTER_RETRY_SLEEP:-8}"

mkdir -p "$LOGDIR"/{before,after,notification,lockdown_before,lockdown_after}
export LUNAPOD_ROOT="$ROOT"

UDID=""
if /usr/libexec/remotectl get-property ncm-1 ProductType >/dev/null 2>&1; then
  UDID=$(/usr/libexec/remotectl get-property ncm-1 UniqueDeviceID 2>/dev/null | tail -1 | sed 's/.*=> //' || true)
fi
UDID="${UDID_OVERRIDE:-$UDID}"
UDID_ARGS=()
[ -n "$UDID" ] && UDID_ARGS=(--udid "$UDID")

echo "USB_RECONNECT_START logdir=$LOGDIR udid=${UDID:-auto}"
echo "Hinweis: Vor dem Monitor-Lauf KEIN Kabel trennen."

build() {
  local src="$1" bin="$2"
  clang -o "$bin" "$src" "$MD" -framework CoreFoundation
}

build "$ROOT/tools/lockdown_domain_sweep.c" "$ROOT/tools/lockdown_domain_sweep"
build "$ROOT/tools/image_mounter_query_probe.c" "$ROOT/tools/image_mounter_query_probe"
build "$ROOT/tools/installation_proxy_exhaustive_probe.c" "$ROOT/tools/installation_proxy_exhaustive_probe"
build "$ROOT/tools/usb_reconnect_monitor.c" "$ROOT/tools/usb_reconnect_monitor"

snapshot_phase() {
  local phase="$1"
  local ld="$LOGDIR/lockdown_${phase}"
  local out="$LOGDIR/${phase}"
  mkdir -p "$ld" "$out"

  echo "=== Lockdown sweep ($phase) ==="
  if ! "$ROOT/tools/lockdown_domain_sweep" --outdir "$ld" --run-id "$phase" --pass 1 \
    --domains "$DOMAINS" "${UDID_ARGS[@]}" | tee "$out/lockdown_sweep.stdout.txt"; then
    echo "WARN lockdown_sweep failed phase=$phase" >&2
    return 1
  fi
  if ! grep -q $'^SWEEP_END' "$out/lockdown_sweep.stdout.txt"; then
    echo "WARN lockdown_sweep incomplete phase=$phase" >&2
    return 1
  fi

  echo "=== image_mounter ($phase) ==="
  if [ ${#UDID_ARGS[@]} -gt 0 ]; then
    "$ROOT/tools/image_mounter_query_probe" "$UDID" >"$out/image_mounter.stdout.txt" 2>"$out/image_mounter.stderr.txt" || true
  else
    "$ROOT/tools/image_mounter_query_probe" >"$out/image_mounter.stdout.txt" 2>"$out/image_mounter.stderr.txt" || true
  fi

  echo "=== installation_proxy ($phase) ==="
  if [ -n "$UDID" ]; then
    "$ROOT/tools/installation_proxy_exhaustive_probe" "$UDID" \
      >"$out/instproxy.stdout.txt" 2>"$out/instproxy.stderr.txt" || true
  else
    "$ROOT/tools/installation_proxy_exhaustive_probe" \
      >"$out/instproxy.stdout.txt" 2>"$out/instproxy.stderr.txt" || true
  fi
  return 0
}

snapshot_phase_with_retry() {
  local phase="$1"
  local attempt=1
  while [ "$attempt" -le "$AFTER_RETRIES" ]; do
    echo "=== snapshot $phase attempt $attempt/$AFTER_RETRIES ==="
    if snapshot_phase "$phase"; then
      return 0
    fi
    if [ "$attempt" -lt "$AFTER_RETRIES" ]; then
      echo "Retry in ${AFTER_RETRY_SLEEP}s (Lockdown-Session nach Reconnect braucht oft kurz)..."
      sleep "$AFTER_RETRY_SLEEP"
    fi
    attempt=$((attempt + 1))
  done
  echo "WARN snapshot $phase failed after $AFTER_RETRIES attempts" >&2
  return 1
}

echo ""
echo "######## PHASE 1: BEFORE (Gerät verbunden lassen) ########"
snapshot_phase "before"

echo ""
echo "######## PHASE 2: USB RECONNECT MONITOR ########"
echo ">>> JETZT USB-Kabel trennen, warten, wieder verbinden <<<"
MON_ARGS=(--outdir "$LOGDIR/notification" --wait-reconnect "$WAIT_RECONNECT" --listen-post "$LISTEN_POST")
[ -n "$UDID" ] && MON_ARGS=(--udid "$UDID" "${MON_ARGS[@]}")
"$ROOT/tools/usb_reconnect_monitor" "${MON_ARGS[@]}" | tee "$LOGDIR/notification/monitor.stdout.txt"

echo ""
echo "######## PHASE 3: AFTER (Gerät muss wieder verbunden sein) ########"
echo "Warte ${SETTLE_AFTER}s bis Lockdown-Session nach Monitor frei ist..."
sleep "$SETTLE_AFTER"
snapshot_phase_with_retry "after" || true

echo ""
echo "######## PHASE 4: REPORT ########"
"$ROOT/tools/generate_usb_reconnect_report.sh" "$LOGDIR" || true

echo "USB_RECONNECT_END logdir=$LOGDIR"
