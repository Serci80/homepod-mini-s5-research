#!/bin/bash
# generate_wlan_change_report.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LOGDIR="${1:?usage: generate_wlan_change_report.sh LOGDIR}"
OUT="$ROOT/docs/wlan_change_report.md"
SCEN="$ROOT/docs/scenario_results.md"
LOG="$LOGDIR/notification/wlan_change.stdout.txt"

grep_count() { grep -c "$1" "$2" 2>/dev/null || echo 0; }
grep_field() { grep "$1" "$2" 2>/dev/null | awk '{print $2}' | tr '\n' ', ' | sed 's/,$//' || true; }

relay_events=$(grep_count '^event_index' "$LOG")
observed=$(grep_field '^SUMMARY_observed	' "$LOG")
[ -z "$observed" ] && observed="(keine)"

lockdown_changed="0"
if [ -f "$LOGDIR/before/lockdown_sweep.stdout.txt" ] && [ -f "$LOGDIR/after/lockdown_sweep.stdout.txt" ]; then
  lockdown_changed=$("$ROOT/tools/compare_lockdown_scenarios.sh" \
    "$LOGDIR/before" "$LOGDIR/after" wlan_change 2>/dev/null \
    | grep 'Geänderte Keys' | sed 's/.*\*\*//' | tr -d '*' || echo "?")
fi

nonce_before=$(grep 'PersonalizationNonce_hex_prefix' "$LOGDIR/before/image_mounter.stdout.txt" 2>/dev/null | head -1 | awk '{print $2}' || echo "?")
nonce_after=$(grep 'PersonalizationNonce_hex_prefix' "$LOGDIR/after/image_mounter.stdout.txt" 2>/dev/null | head -1 | awk '{print $2}' || echo "?")
nonce_status=$([ "$nonce_before" = "$nonce_after" ] && echo "stabil" || echo "geändert")

apps_before=$(grep '^app_CFBundleIdentifier' "$LOGDIR/before/instproxy.stdout.txt" 2>/dev/null | awk '{print $2}' | sort -u | wc -l | tr -d ' ')
apps_after=$(grep '^app_CFBundleIdentifier' "$LOGDIR/after/instproxy.stdout.txt" 2>/dev/null | awk '{print $2}' | sort -u | wc -l | tr -d ' ')
inst_status=$([ "$apps_before" = "$apps_after" ] && echo "stabil ($apps_before Apps)" || echo "geändert")

wl_plist() {
  local phase="$1"
  local p="$LOGDIR/lockdown_${phase}/plist/${phase}/com_apple_mobile_wireless_lockdown.pass1.plist"
  [ -f "$p" ] || return
  echo "| $phase | $(plutil -extract InstanceName raw -o - "$p" 2>/dev/null || echo '?') |"
}

global_diff() {
  local key="$1"
  local b="$LOGDIR/lockdown_before/plist/before/_global_.pass1.plist"
  local a="$LOGDIR/lockdown_after/plist/after/_global_.pass1.plist"
  [ -f "$b" ] && [ -f "$a" ] || return
  local vb va
  vb=$(plutil -extract "$key" raw -o - "$b" 2>/dev/null || echo "?")
  va=$(plutil -extract "$key" raw -o - "$a" 2>/dev/null || echo "?")
  echo "| \`$key\` | $vb | $va |"
}

{
  echo "# wlan_change — Szenario-Report"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "**Log:** \`$LOGDIR\`"
  echo ""
  echo "## Aktion"
  echo ""
  echo "WLAN am HomePod oder Router geändert (120 s Monitor). USB verbunden lassen."
  echo ""
  echo "## Ergebnis"
  echo ""
  echo "| Prüfpunkt | Ergebnis |"
  echo "|-----------|----------|"
  echo "| Notification Events | **$relay_events** — $observed |"
  echo "| \`wireless_sync_failed\` beobachtet? | $(grep -q 'wireless_sync_failed' <<< "$observed" && echo ja || echo nein) |"
  echo "| Lockdown Keys Δ (Typ/Größe) | $lockdown_changed |"
  echo "| PersonalizationNonce | $nonce_status |"
  echo "| installation_proxy | $inst_status |"
  echo ""
  echo "## Lockdown \`(global)\`"
  echo ""
  echo "| Key | before | after |"
  echo "|-----|--------|-------|"
  global_diff WiFiAddress || true
  global_diff BootSessionID || true
  global_diff HostAttached || true
  echo ""
  echo "## \`com.apple.mobile.wireless_lockdown\`"
  echo ""
  echo "| Phase | InstanceName |"
  echo "|-------|--------------|"
  wl_plist before || true
  wl_plist after || true
  echo ""
  echo "## Events (Log-Auszug)"
  echo ""
  echo "\`\`\`"
  grep -E '^(event_|SUMMARY_|recv_messages|listen_)' "$LOG" 2>/dev/null | head -40 || echo "(kein Log)"
  echo "\`\`\`"
} > "$OUT"

echo "Wrote $OUT"

if ! grep -q '## wlan_change' "$SCEN" 2>/dev/null; then
  cat >> "$SCEN" <<EOF

---

## wlan_change

Siehe \`docs/wlan_change_report.md\` — Log: \`$LOGDIR\`

| Prüfpunkt | Ergebnis |
|-----------|----------|
| Notification Events | $relay_events |
| Lockdown Δ | $lockdown_changed Keys |
| instproxy | $inst_status |
EOF
fi
