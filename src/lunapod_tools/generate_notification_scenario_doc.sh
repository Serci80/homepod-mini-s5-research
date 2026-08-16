#!/bin/bash
# generate_notification_scenario_doc.sh — ein Szenario in notification_event_map.md mergen.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LOGDIR="${1:?usage: generate_notification_scenario_doc.sh LOGDIR SCENARIO}"
SCENARIO="${2:-baseline}"
OUT="$ROOT/docs/notification_event_map.md"
LOG="$LOGDIR/${SCENARIO}.stdout.txt"

observed=$(rg '^SUMMARY_observed\t' "$LOG" 2>/dev/null | awk '{print $2}' | sort -u || true)
not_observed=$(rg '^SUMMARY_not_observed\t' "$LOG" 2>/dev/null | awk '{print $2}' | sort -u || true)
events=$(rg -c '^event_index' "$LOG" 2>/dev/null || true)
events=${events:-0}

{
  echo "# notification_proxy — Event Map (HomePod mini)"
  echo ""
  echo "**Aktualisiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo ""
  echo "## Szenario: \`$SCENARIO\`"
  echo ""
  echo "**Log:** \`$LOG\`"
  echo "**Events:** $events"
  echo ""
  echo "### Beobachtet (Reihenfolge + Timestamps im Log)"
  echo ""
  if [ -n "$observed" ]; then
    rg '^event_' "$LOG" 2>/dev/null | head -200 || true
  else
    echo "(keine Events — erwartbar bei baseline ohne Zustandsänderung)"
  fi
  echo ""
  echo "### Eingetreten"
  echo ""
  if [ -n "$observed" ]; then
    echo "$observed" | while read -r n; do echo "- \`$n\`"; done
  else
    echo "- (keine)"
  fi
  echo ""
  echo "### Registriert, aber nicht eingetreten"
  echo ""
  if [ -n "$not_observed" ]; then
    echo "$not_observed" | while read -r n; do echo "- \`$n\`"; done
  else
    echo "- (alle registrierten Names feuerten mindestens einmal)"
  fi
  echo ""
  echo "## Referenz: baseline"
  echo ""
  echo "Baseline ohne Zustandsänderung = 0 Events. Jede Abweichung in anderen Szenarien ist signifikant."
  echo ""
  echo "## Katalog"
  echo ""
  echo "Weitere Szenarien: \`tools/notification_catalog.txt\`"
  echo ""
  echo "\`\`\`bash"
  echo "./tools/run_notification_scenario.sh <scenario> [udid]"
  echo "\`\`\`"
} > "$OUT"

echo "Wrote $OUT"
