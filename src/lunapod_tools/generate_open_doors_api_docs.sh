#!/bin/bash
# generate_open_doors_api_docs.sh — API maps for doors 2–4 from campaign logs.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LOGDIR="${1:?usage: generate_open_doors_api_docs.sh LOGDIR [SCENARIO]}"
SCENARIO="${2:-baseline}"
DOCS="$ROOT/docs"
IM_LOG="$LOGDIR/image_mounter/sweep.stdout.txt"
IP_LOG="$LOGDIR/installation_proxy/exhaustive.stdout.txt"
NOTIF_DIR="$LOGDIR/notification"

# Door 2 — mobile_image_mounter
IM_MAP="$DOCS/mobile_image_mounter_api_map.md"
{
  echo "# mobile_image_mounter — API Map (HomePod mini)"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "**Log:** \`$IM_LOG\`"
  echo "**Modus:** read-only (kein MountImage, Upload, Roll*)"
  echo ""
  echo "## Kommandos"
  echo ""
  echo "| Query | SecureStart | Status | Notizen |"
  echo "|-------|-------------|--------|---------|"
} > "$IM_MAP"

if [ -f "$IM_LOG" ]; then
  awk '
    /^QUERY_BEGIN/ { q=$2 }
    /^SERVICE_START/ { svc=$2; ss=$4 }
    /^send_rc/ { if (q=="") q=svc; }
    /^response_Status/ { st=$2 }
    /^response_Error/ { err=$2 }
    /^QUERY_END/ {
      note = (err != "" ? err : "")
      printf "| `%s` | %s | %s | %s |\n", q, ss, st, note
      q=""; st=""; err=""; ss=""
    }
  ' "$IM_LOG" >> "$IM_MAP" 2>/dev/null || true
else
  echo "| (kein Log) | — | — | Lauf ausstehend |" >> "$IM_MAP"
fi

# Door 3 — installation_proxy
IP_MAP="$DOCS/installation_proxy_api_map.md"
{
  echo "# installation_proxy — API Map (HomePod mini)"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "**Log:** \`$IP_LOG\`"
  echo "**Modus:** read-only (Browse/Lookup/LookupArchives)"
  echo ""
  echo "## Browse-Varianten"
  echo ""
  echo "| Query | Apps | Fehler |"
  echo "|-------|------|--------|"
} > "$IP_MAP"

if [ -f "$IP_LOG" ]; then
  awk '
    /^QUERY_BEGIN/ { q=$2; apps=0; err="" }
    /^apps_in_pages/ { apps=$2 }
    /^response_Error/ { err=$2 }
    /^QUERY_END/ { printf "| `%s` | %s | %s |\n", q, apps, err; q="" }
  ' "$IP_LOG" >> "$IP_MAP" 2>/dev/null || true

  echo "" >> "$IP_MAP"
  echo "## App-Metadaten (alle Keys)" >> "$IP_MAP"
  echo "" >> "$IP_MAP"
  awk '
    /^QUERY_BEGIN/ && /Lookup_com\.apple\.DiagnosticsService/ { in_diag=1; print "### DiagnosticsService"; print "" }
    /^QUERY_BEGIN/ && !/Lookup_com\.apple\.DiagnosticsService/ { in_diag=0 }
    in_diag && /^app_/ { print "- " $0 }
  ' "$IP_LOG" >> "$IP_MAP" 2>/dev/null || true

  echo "" >> "$IP_MAP"
  echo "## Alle Bundle-IDs" >> "$IP_MAP"
  echo "" >> "$IP_MAP"
  echo "" >> "$IP_MAP"
  echo "## Alle Metadaten-Keys (Browse)" >> "$IP_MAP"
  echo "" >> "$IP_MAP"
  rg '^app_' "$IP_LOG" 2>/dev/null | sed 's/\t.*//' | sort -u | while read -r k; do
    echo "- \`${k#app_}\`" >> "$IP_MAP"
  done || true
else
  echo "| (kein Log) | — | Lauf ausstehend |" >> "$IP_MAP"
fi

# Door 4 — notification_proxy
NOTIF_MAP="$DOCS/notification_event_map.md"
{
  echo "# notification_proxy — Event Map (HomePod mini)"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "**Log-Verzeichnis:** \`$NOTIF_DIR\`"
  echo ""
  echo "**Referenz:** Baseline ohne Zustandsänderung = 0 Events (alle 15 Names registriert, keiner feuert)."
  echo ""
  echo "## Szenarien"
  echo ""
  echo "| Szenario | Events | Eingetreten | Nicht eingetreten |"
  echo "|----------|--------|-------------|-------------------|"
} > "$NOTIF_MAP"

shopt -s nullglob
for f in "$NOTIF_DIR"/*.stdout.txt; do
  scen=$(basename "$f" .stdout.txt)
  events=$(rg -c '^event_index' "$f" 2>/dev/null || true)
  events=${events:-0}
  observed=$(rg '^SUMMARY_observed\t' "$f" 2>/dev/null | awk '{print $2}' | tr '\n' ', ' | sed 's/,$//' || true)
  not_obs=$(rg '^SUMMARY_not_observed\t' "$f" 2>/dev/null | wc -l | tr -d ' ' || true)
  [ -z "$observed" ] && observed="(keine)"
  echo "| \`$scen\` | $events | $observed | $not_obs Names |" >> "$NOTIF_MAP"
done

{
  echo ""
  echo "## Event-Timeline (alle Logs)"
  echo ""
  for f in "$NOTIF_DIR"/*.stdout.txt; do
    scen=$(basename "$f" .stdout.txt)
    echo "### \`$scen\`" >> "$NOTIF_MAP"
    echo "" >> "$NOTIF_MAP"
    rg '^event_(index|timestamp|elapsed_ms|Name|Command)' "$f" 2>/dev/null | head -80 >> "$NOTIF_MAP" || echo "(keine Events)" >> "$NOTIF_MAP"
    echo "" >> "$NOTIF_MAP"
  done
  echo "## Katalog (manuell auslösbare Szenarien)"
  echo ""
  echo "Siehe \`tools/notification_catalog.txt\` — für gezielte Runs:"
  echo ""
  echo "\`\`\`bash"
  echo "./tools/run_notification_scenario.sh <scenario> [udid]"
  echo "\`\`\`"
  echo ""
} >> "$NOTIF_MAP"

echo "Wrote $IM_MAP $IP_MAP $NOTIF_MAP"
