#!/bin/bash
# generate_usb_reconnect_report.sh — Vergleichsmatrix usb_reconnect vs. andere Szenarien.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LOGDIR="${1:?usage: generate_usb_reconnect_report.sh LOGDIR}"
OUT="$ROOT/docs/usb_reconnect_report.md"
SCEN="$ROOT/docs/scenario_results.md"

extract_nonce() {
  local f="$1" label="$2"
  rg "PersonalizationNonce_hex_prefix" "$f" 2>/dev/null | head -2 | while read -r line; do
    echo "$label: $(echo "$line" | awk '{print $2}')"
  done
}

extract_devmode() {
  local f="$1"
  rg '^response_DeveloperModeStatus' "$f" 2>/dev/null | head -1 | awk '{print $2}' || echo "?"
}

count_instproxy_apps() {
  local f="$1"
  rg '^app_CFBundleIdentifier' "$f" 2>/dev/null | awk '{print $2}' | sort -u | wc -l | tr -d ' '
}

instproxy_hash() {
  local f="$1"
  rg '^app_CFBundleIdentifier' "$f" 2>/dev/null | awk '{print $2}' | sort -u | shasum | awk '{print $1}'
}

lockdown_changed="?"
if [ -f "$LOGDIR/before/lockdown_sweep.stdout.txt" ] && [ -f "$LOGDIR/after/lockdown_sweep.stdout.txt" ]; then
  lockdown_changed=$("$ROOT/tools/compare_lockdown_scenarios.sh" \
    "$LOGDIR/before" "$LOGDIR/after" usb_reconnect 2>/dev/null \
    | rg '^\- Geänderte Keys' | sed 's/.*\*\*//' | tr -d '*' || echo "?")
fi

relay_events=$(rg -c '^RELAY_EVENT' "$LOGDIR/notification/monitor.stdout.txt" 2>/dev/null || true)
relay_events=${relay_events:-0}
transport=$(rg '^TRANSPORT_EVENT' "$LOGDIR/notification/monitor.stdout.txt" 2>/dev/null | awk '{print $4}' | tr '\n' ', ' | sed 's/,$//' || true)
observed=$(rg '^SUMMARY_observed\t' "$LOGDIR/notification/monitor.stdout.txt" 2>/dev/null | awk '{print $2}' | tr '\n' ', ' | sed 's/,$//' || true)
[ -z "$observed" ] && observed="(keine RelayNotifications)"

nonce_before=$(rg 'PersonalizationNonce_hex_prefix' "$LOGDIR/before/image_mounter.stdout.txt" 2>/dev/null | head -1 | awk '{print $2}' || echo "?")
nonce_after=$(rg 'PersonalizationNonce_hex_prefix' "$LOGDIR/after/image_mounter.stdout.txt" 2>/dev/null | head -1 | awk '{print $2}' || echo "?")
nonce_status=$([ "$nonce_before" = "$nonce_after" ] && echo "stabil" || echo "**GEÄNDERT (unerwartet)**")

dev_before=$(extract_devmode "$LOGDIR/before/image_mounter.stdout.txt")
dev_after=$(extract_devmode "$LOGDIR/after/image_mounter.stdout.txt")
dev_status=$([ "$dev_before" = "$dev_after" ] && echo "stabil" || echo "geändert")

apps_before=$(count_instproxy_apps "$LOGDIR/before/instproxy.stdout.txt")
apps_after=$(count_instproxy_apps "$LOGDIR/after/instproxy.stdout.txt")
hash_before=$(instproxy_hash "$LOGDIR/before/instproxy.stdout.txt")
hash_after=$(instproxy_hash "$LOGDIR/after/instproxy.stdout.txt")
inst_status=$([ "$hash_before" = "$hash_after" ] && echo "stabil ($apps_before Apps)" || echo "geändert")

{
  echo "# usb_reconnect — Szenario-Report"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "**Log:** \`$LOGDIR\`"
  echo ""
  echo "## Hypothese vs. Ergebnis"
  echo ""
  echo "| Prüfpunkt | Erwartet | Ergebnis |"
  echo "|-----------|----------|----------|"
  echo "| Transport Disconnect | ja | $(rg -q 'notification_socket_lost' "$LOGDIR/notification/monitor.stdout.txt" 2>/dev/null && echo '✔ protokolliert' || echo '?') |"
  echo "| Transport Reconnect | ja | $(rg -q 'usb_reconnected' "$LOGDIR/notification/monitor.stdout.txt" 2>/dev/null && echo '✔ protokolliert' || echo '?') |"
  echo "| Relay Notifications | host_detached/attached? | $relay_events Events: $observed |"
  echo "| Lockdown Keys | HostAttached/Session? | $lockdown_changed Keys Δ |"
  echo "| PersonalizationNonce | stabil | $nonce_status |"
  echo "| DeveloperModeStatus | stabil ($dev_before) | $dev_status ($dev_after) |"
  echo "| installation_proxy | stabil | $inst_status |"
  echo ""
  echo "## Vergleichsmatrix (alle Szenarien)"
  echo ""
  echo "| Kanal | baseline | device_rename | reboot | usb_reconnect |"
  echo "|-------|----------|---------------|--------|---------------|"
  echo "| Notification Events | 0 | fired (≥1) | 5 | **$relay_events** |"
  echo "| Transport Disconnect | nein | nein | ja (Reboot) | **$(rg -q TRANSPORT "$LOGDIR/notification/monitor.stdout.txt" 2>/dev/null && echo ja || echo erwartet)** |"
  echo "| Lockdown Keys Δ | 0 | 3 | Nonce/Boot | **$lockdown_changed** |"
  echo "| PersonalizationNonce | stabil | stabil | geändert | **$nonce_status** |"
  echo "| installation_proxy | stabil | stabil | stabil | **$inst_status** |"
  echo "| DeveloperModeStatus | stabil | stabil | stabil | **$dev_status** |"
  echo ""
  echo "## Transport-Timeline"
  echo ""
  echo "\`\`\`"
  rg '^(TRANSPORT_EVENT|RELAY_EVENT|PHASE_)' "$LOGDIR/notification/monitor.stdout.txt" 2>/dev/null || echo "(kein Monitor-Log)"
  echo "\`\`\`"
  echo ""
  echo "## PersonalizationNonce"
  echo ""
  echo "- before: \`$nonce_before\`"
  echo "- after:  \`$nonce_after\`"
  echo ""
  echo "## Lockdown Diff"
  echo ""
  if [ -f "$LOGDIR/before/lockdown_sweep.stdout.txt" ] && [ -f "$LOGDIR/after/lockdown_sweep.stdout.txt" ]; then
    "$ROOT/tools/compare_lockdown_scenarios.sh" "$LOGDIR/before" "$LOGDIR/after" usb_reconnect 2>/dev/null || echo "(Diff fehlgeschlagen)"
  else
    echo "(After-Snapshot fehlt — \`session_failed\` direkt nach Reconnect; erneut mit Wartezeit: \`SETTLE_AFTER=10 AFTER_RETRIES=6 ./tools/run_usb_reconnect_scenario.sh\` oder After manuell nachholen)"
  fi
} > "$OUT"

echo "Wrote $OUT"

# Append summary line to scenario_results if usb_reconnect section missing
if ! rg -q '## usb_reconnect' "$SCEN" 2>/dev/null; then
  cat >> "$SCEN" <<EOF

---

## usb_reconnect (automatisch)

Siehe \`docs/usb_reconnect_report.md\` — Log: \`$LOGDIR\`

| Prüfpunkt | Ergebnis |
|-----------|----------|
| Relay Events | $relay_events |
| Lockdown Δ | $lockdown_changed Keys |
| PersonalizationNonce | $nonce_status |
| instproxy | $inst_status |
EOF
fi
