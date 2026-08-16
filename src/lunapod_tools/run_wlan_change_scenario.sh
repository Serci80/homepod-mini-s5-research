#!/bin/bash
# run_wlan_change_scenario.sh — wlan_change: Vor/Nach-Snapshots + notification observe (120 s).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STAMP="$(date -u +%Y%m%d_%H%M%S)"
LOGDIR="${1:-$ROOT/logs/phase4/wlan_change_$STAMP}"
MD="/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice"
DOMAINS="$ROOT/tools/lockdown_domain_candidates.txt"
CATALOG="$ROOT/tools/notification_catalog.txt"
SCENARIO="wlan_change"
SETTLE_AFTER="${SETTLE_AFTER:-5}"
AFTER_RETRIES="${AFTER_RETRIES:-4}"
AFTER_RETRY_SLEEP="${AFTER_RETRY_SLEEP:-6}"

mkdir -p "$LOGDIR"/{before,after,notification,lockdown_before,lockdown_after}
export LUNAPOD_ROOT="$ROOT"

UDID=""
if /usr/libexec/remotectl get-property ncm-1 ProductType >/dev/null 2>&1; then
  UDID=$(/usr/libexec/remotectl get-property ncm-1 UniqueDeviceID 2>/dev/null | tail -1 | sed 's/.*=> //' || true)
fi
UDID="${UDID_OVERRIDE:-$UDID}"
UDID_ARGS=()
[ -n "$UDID" ] && UDID_ARGS=(--udid "$UDID")

echo "WLAN_CHANGE_SCENARIO_START logdir=$LOGDIR udid=${UDID:-auto}"

build() {
  local src="$1" bin="$2"
  clang -o "$bin" "$src" "$MD" -framework CoreFoundation
}

build "$ROOT/tools/lockdown_domain_sweep.c" "$ROOT/tools/lockdown_domain_sweep"
build "$ROOT/tools/image_mounter_query_probe.c" "$ROOT/tools/image_mounter_query_probe"
build "$ROOT/tools/installation_proxy_exhaustive_probe.c" "$ROOT/tools/installation_proxy_exhaustive_probe"
build "$ROOT/tools/notification_multi_observe.c" "$ROOT/tools/notification_multi_observe"

snapshot_phase() {
  local phase="$1"
  local ld="$LOGDIR/lockdown_${phase}"
  local out="$LOGDIR/${phase}"
  mkdir -p "$ld" "$out"

  echo "=== Lockdown sweep ($phase) ==="
  if ! "$ROOT/tools/lockdown_domain_sweep" --outdir "$ld" --run-id "$phase" --pass 1 \
    --domains "$DOMAINS" "${UDID_ARGS[@]}" | tee "$out/lockdown_sweep.stdout.txt"; then
    return 1
  fi
  grep -q $'^SWEEP_END' "$out/lockdown_sweep.stdout.txt" || return 1

  echo "=== image_mounter ($phase) ==="
  if [ -n "$UDID" ]; then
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
    if snapshot_phase "$phase"; then return 0; fi
    [ "$attempt" -lt "$AFTER_RETRIES" ] && sleep "$AFTER_RETRY_SLEEP"
    attempt=$((attempt + 1))
  done
  return 1
}

echo ""
echo "######## PHASE 1: BEFORE ########"
snapshot_phase "before"

echo ""
echo "######## PHASE 2: WLAN MONITOR (120 s) ########"
echo ">>> JETZT WLAN ändern: Home-App → <REDACTED_NAME> → WLAN, oder Router/SSID wechseln <<<"
echo ">>> USB-Kabel währenddessen NICHT trennen (sonst Transport-Noise) <<<"
NOTIF_ARGS=()
[ -n "$UDID" ] && NOTIF_ARGS+=("$UDID")
NOTIF_ARGS+=("$SCENARIO" "" "$CATALOG")
"$ROOT/tools/notification_multi_observe" "${NOTIF_ARGS[@]}" | tee "$LOGDIR/notification/${SCENARIO}.stdout.txt"

echo ""
echo "######## PHASE 3: AFTER ########"
sleep "$SETTLE_AFTER"
snapshot_phase_with_retry "after" || true

echo ""
echo "######## PHASE 4: REPORT ########"
"$ROOT/tools/generate_wlan_change_report.sh" "$LOGDIR" || true

echo "WLAN_CHANGE_SCENARIO_END logdir=$LOGDIR"
