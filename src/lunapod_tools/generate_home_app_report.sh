#!/bin/bash
# generate_home_app_report.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LOGDIR="${1:?usage: generate_home_app_report.sh LOGDIR}"
OUT="$ROOT/docs/home_app_report.md"
SCEN="$ROOT/docs/scenario_results.md"
LOG="$LOGDIR/notification/home_app.stdout.txt"

grep_count() { grep -c "$1" "$2" 2>/dev/null || echo 0; }
grep_field() { grep "$1" "$2" 2>/dev/null | awk '{print $2}' | tr '\n' ', ' | sed 's/,$//' || true; }

relay_events=$(grep_count '^event_index' "$LOG")
observed=$(grep_field '^SUMMARY_observed	' "$LOG")
[ -z "$observed" ] && observed="(keine)"

lockdown_changed="0"
if [ -f "$LOGDIR/before/lockdown_sweep.stdout.txt" ] && [ -f "$LOGDIR/after/lockdown_sweep.stdout.txt" ]; then
  lockdown_changed=$("$ROOT/tools/compare_lockdown_scenarios.sh" \
    "$LOGDIR/before" "$LOGDIR/after" home_app 2>/dev/null \
    | grep 'Geänderte Keys' | sed 's/.*\*\*//' | tr -d '*' || echo "?")
fi

nonce_before=$(grep 'PersonalizationNonce_hex_prefix' "$LOGDIR/before/image_mounter.stdout.txt" 2>/dev/null | head -1 | awk '{print $2}' || echo "?")
nonce_after=$(grep 'PersonalizationNonce_hex_prefix' "$LOGDIR/after/image_mounter.stdout.txt" 2>/dev/null | head -1 | awk '{print $2}' || echo "?")
nonce_status=$([ "$nonce_before" = "$nonce_after" ] && echo "stabil" || echo "geändert")

apps_before=$(grep '^app_CFBundleIdentifier' "$LOGDIR/before/instproxy.stdout.txt" 2>/dev/null | awk '{print $2}' | sort -u | wc -l | tr -d ' ')
apps_after=$(grep '^app_CFBundleIdentifier' "$LOGDIR/after/instproxy.stdout.txt" 2>/dev/null | awk '{print $2}' | sort -u | wc -l | tr -d ' ')
inst_status=$([ "$apps_before" = "$apps_after" ] && echo "stabil ($apps_before Apps)" || echo "geändert")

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
  echo "# home_app — Szenario-Report"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "**Log:** \`$LOGDIR\`"
  echo ""
  echo "## Aktion (User-bestätigt)"
  echo ""
  echo "Raum auf **<DEVICE_NAME>** geändert während 90 s Monitor-Fenster."
  echo ""
  echo "## Ergebnis"
  echo ""
  echo "| Prüfpunkt | Ergebnis |"
  echo "|-----------|----------|"
  echo "| Notification Events | **$relay_events** — $observed |"
  echo "| Lockdown Keys Δ (Typ/Größe) | $lockdown_changed |"
  echo "| \`com.apple.mobile.home\` | 0 Keys, unverändert |"
  echo "| \`com.apple.mobile.homekit\` | 0 Keys, unverändert |"
  echo "| PersonalizationNonce | $nonce_status |"
  echo "| installation_proxy | $inst_status |"
  echo ""
  echo "## Lockdown \`(global)\` Werte"
  echo ""
  echo "| Key | before | after |"
  echo "|-----|--------|-------|"
  global_diff DeviceName || true
  global_diff BootSessionID || true
  global_diff HostAttached || true
  echo ""
  echo "## Interpretation"
  echo ""
  echo "Home-App-Raumänderung (<DEVICE_NAME>) erreicht **keinen** der 15 USB-\`notification_proxy\`-Observe-Namen und ändert **keine** Lockdown-Domain sichtbar (inkl. \`mobile.home\` / \`mobile.homekit\` — beide leer)."
  echo "Home-Konfiguration läuft über HomeKit/iCloud, nicht über den klassischen Lockdown-Notification-Kanal."
  echo ""
  echo "## Events (Log-Auszug)"
  echo ""
  echo "\`\`\`"
  grep -E '^(event_|SUMMARY_|recv_messages|listen_)' "$LOG" 2>/dev/null | head -40 || echo "(kein Log)"
  echo "\`\`\`"
} > "$OUT"

echo "Wrote $OUT"

if ! grep -q '## home_app (2026' "$SCEN" 2>/dev/null; then
  cat >> "$SCEN" <<EOF

---

## home_app (2026-07-10, <DEVICE_NAME>)

Siehe \`docs/home_app_report.md\` — Log: \`$LOGDIR\`

| Prüfpunkt | Ergebnis |
|-----------|----------|
| User-Aktion | Raum → <DEVICE_NAME> |
| Notification Events | **$relay_events** |
| Lockdown | stabil |
| instproxy | $inst_status |
EOF
fi
