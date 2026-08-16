#!/bin/bash
# generate_lockdown_domain_docs.sh — build Track 1 markdown from sweep logs.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LOGDIR="${1:?usage: generate_lockdown_domain_docs.sh LOGDIR [SCENARIO]}"
SCENARIO="${2:-baseline}"
DOCS="$ROOT/docs"

MAP="$DOCS/lockdown_domain_map.md"
INTER="$DOCS/lockdown_interesting_domains.md"
DIFF="$DOCS/lockdown_domain_diff.md"

interest_pat='(?i)(audio|microphone|speaker|dsp|siri|voice|diagnostic|hardware|power|thermal|sensor|network|bluetooth|wifi|pair|homekit|hub|nand|developer|battery|disk|internal|wireless|home|accessory|media|airplay)'

{
  echo "# Lockdown Domain Map — HomePod mini (<REDACTED_NAME>)"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "**Log:** \`$LOGDIR\`"
  echo "**Scenario:** $SCENARIO"
  echo ""
  echo "## Zusammenfassung"
  echo ""
} > "$MAP"

total=0 ok=0 invalid=0 perm=0 unsup=0
while IFS= read -r line; do
  [[ "$line" == DOMAIN*domain=* ]] || continue
  total=$((total + 1))
  dom=$(echo "$line" | sed -n 's/.*domain=\([^[:space:]]*\).*/\1/p')
  st=$(echo "$line" | sed -n 's/.*status=\([^[:space:]]*\).*/\1/p')
  keys=$(echo "$line" | sed -n 's/.*keys=\([^[:space:]]*\).*/\1/p')
  case "$st" in
    OK) ok=$((ok + 1));;
    InvalidDomain) invalid=$((invalid + 1));;
    PermissionDenied) perm=$((perm + 1));;
    *) unsup=$((unsup + 1));;
  esac
done < <(cat "$LOGDIR"/sweep_*_pass1.stdout.txt 2>/dev/null || true)

{
  echo "| Metrik | Wert |"
  echo "|--------|------|"
  echo "| Getestete Domains | $total |"
  echo "| OK | $ok |"
  echo "| InvalidDomain | $invalid |"
  echo "| PermissionDenied | $perm |"
  echo "| Unsupported/sonst | $unsup |"
  echo ""
  echo "## Tabelle"
  echo ""
  echo "| Domain | Status | Keys | Bemerkungen |"
  echo "|--------|--------|------|-------------|"
} >> "$MAP"

while IFS= read -r line; do
  [[ "$line" == DOMAIN*domain=* ]] || continue
  dom=$(echo "$line" | sed -n 's/.*domain=\([^[:space:]]*\).*/\1/p')
  st=$(echo "$line" | sed -n 's/.*status=\([^[:space:]]*\).*/\1/p')
  keys=$(echo "$line" | sed -n 's/.*keys=\([^[:space:]]*\).*/\1/p')
  stable=$(echo "$line" | sed -n 's/.*requery_stable=\([^[:space:]]*\).*/\1/p')
  saved=$(echo "$line" | sed -n 's/.*plist_saved=\([^[:space:]]*\).*/\1/p')
  note="requery=$stable"
  [ "$saved" = yes ] && note="$note; json archiviert"
  echo "| \`$dom\` | $st | $keys | $note |" >> "$MAP"
done < <(cat "$LOGDIR"/sweep_*_pass1.stdout.txt 2>/dev/null || true)

{
  echo ""
  echo "## Pairing / DDI"
  echo ""
  echo "- Pairing: erforderlich (AMDeviceStartSession)"
  echo "- Developer Mode: nicht für GetValue erforderlich"
  echo "- DDI: **nicht** erforderlich"
  echo ""
} >> "$MAP"

# Interesting domains
{
  echo "# Lockdown — interessante Domains"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo ""
} > "$INTER"

rg -i 'DOMAIN.*status=OK' "$LOGDIR"/sweep_*_pass1.stdout.txt 2>/dev/null | while read -r line; do
  dom=$(echo "$line" | sed -n 's/.*domain=\([^[:space:]]*\).*/\1/p')
  echo "$dom"
done | sort -u | while read -r dom; do
  echo "$dom" | rg -q "$interest_pat" || continue
  echo "## \`$dom\`" >> "$INTER"
  echo "" >> "$INTER"
  rg "KEY.*domain=$dom" "$LOGDIR"/sweep_*_pass1.stdout.txt 2>/dev/null | sed 's/^KEY.*key=/  - /;s/\ttype=/ (/' | sed 's/$/)/' >> "$INTER" || true
  json=$(find "$LOGDIR/json" -name "*${dom//./_}*.json" 2>/dev/null | head -1)
  [ -n "$json" ] && echo "  - JSON: \`$json\`" >> "$INTER"
  echo "" >> "$INTER"
done

# Diff pass1 vs pass2
{
  echo "# Lockdown Domain Diff — Pass 1 vs Pass 2"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "**Hinweis:** Reboot/WLAN/Home-App-Szenarien = separate Runs mit \`run_lockdown_domain_sweep.sh <scenario>\`"
  echo ""
  echo "| Domain | Pass1 | Pass2 | Stabil |"
  echo "|--------|-------|-------|--------|"
} > "$DIFF"

paste <(rg '^DOMAIN\tdomain=' "$LOGDIR"/sweep_${SCENARIO}_pass1.stdout.txt 2>/dev/null || true) \
      <(rg '^DOMAIN\tdomain=' "$LOGDIR"/sweep_${SCENARIO}_pass2.stdout.txt 2>/dev/null || true) 2>/dev/null | while IFS=$'\t' read -r l1 l2; do
  d1=$(echo "$l1" | sed -n 's/.*domain=\([^[:space:]]*\).*/\1/p')
  s1=$(echo "$l1" | sed -n 's/.*status=\([^[:space:]]*\).*/\1/p')
  s2=$(echo "$l2" | sed -n 's/.*status=\([^[:space:]]*\).*/\1/p')
  k1=$(echo "$l1" | sed -n 's/.*keys=\([^[:space:]]*\).*/\1/p')
  k2=$(echo "$l2" | sed -n 's/.*keys=\([^[:space:]]*\).*/\1/p')
  stab=$([ "$s1" = "$s2" ] && [ "$k1" = "$k2" ] && echo yes || echo no)
  echo "| \`$d1\` | $s1 ($k1 keys) | $s2 ($k2 keys) | $stab |" >> "$DIFF"
done

echo "Wrote $MAP $INTER $DIFF"
