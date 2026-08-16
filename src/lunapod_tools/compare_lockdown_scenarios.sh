#!/bin/bash
# compare_lockdown_scenarios.sh — diff Keys zwischen zwei Lockdown-Sweeps.
# Usage: compare_lockdown_scenarios.sh BASE_LOGDIR SCENARIO_LOGDIR [label]
set -euo pipefail
BASE="${1:?usage: compare_lockdown_scenarios.sh BASE_LOGDIR SCENARIO_LOGDIR [label]}"
SCEN="${2:?}"
LABEL="${3:-scenario_vs_baseline}"
OUT="${4:-}"

BASE_PASS=""
SCEN_PASS=""
if [ -f "$BASE/lockdown_sweep.stdout.txt" ]; then
  BASE_PASS="$BASE/lockdown_sweep.stdout.txt"
else
  BASE_PASS=$(ls "$BASE"/sweep_*_pass1.stdout.txt 2>/dev/null | head -1 || true)
fi
if [ -f "$SCEN/lockdown_sweep.stdout.txt" ]; then
  SCEN_PASS="$SCEN/lockdown_sweep.stdout.txt"
else
  SCEN_PASS=$(ls "$SCEN"/sweep_*_pass1.stdout.txt 2>/dev/null | head -1 || true)
fi

if [ -z "$BASE_PASS" ] || [ -z "$SCEN_PASS" ]; then
  echo "FATAL missing sweep stdout in $BASE or $SCEN" >&2
  exit 1
fi

tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' EXIT

awk '/^KEY/ {
  line=$0
  dom=""; key=""; typ=""; sz=""
  if (match(line, /domain=[^[:space:]]+/)) { dom=substr(line,RSTART+7,RLENGTH-7) }
  if (match(line, /key=[^[:space:]]+/)) { key=substr(line,RSTART+4,RLENGTH-4) }
  if (match(line, /type=[^[:space:]]+/)) { typ=substr(line,RSTART+5,RLENGTH-5) }
  if (match(line, /size=[^[:space:]]+/)) { sz=substr(line,RSTART+5,RLENGTH-5) }
  if (dom != "" && key != "") print dom "\t" key "\t" typ "\t" sz
}' "$BASE_PASS" | sort -u > "$tmpdir/base.tsv"

awk '/^KEY/ {
  line=$0
  dom=""; key=""; typ=""; sz=""
  if (match(line, /domain=[^[:space:]]+/)) { dom=substr(line,RSTART+7,RLENGTH-7) }
  if (match(line, /key=[^[:space:]]+/)) { key=substr(line,RSTART+4,RLENGTH-4) }
  if (match(line, /type=[^[:space:]]+/)) { typ=substr(line,RSTART+5,RLENGTH-5) }
  if (match(line, /size=[^[:space:]]+/)) { sz=substr(line,RSTART+5,RLENGTH-5) }
  if (dom != "" && key != "") print dom "\t" key "\t" typ "\t" sz
}' "$SCEN_PASS" | sort -u > "$tmpdir/scen.tsv"

{
  echo "# Lockdown Diff — $LABEL"
  echo ""
  echo "**Base:** \`$BASE\`"
  echo "**Scenario:** \`$SCEN\`"
  echo ""
  echo "## Geänderte Keys (Typ/Größe)"
  echo ""
  echo "| Domain | Key | Base | Scenario |"
  echo "|--------|-----|------|----------|"
} > "$tmpdir/out.md"

join -t $'\t' -a1 -a2 -e '—' -o 0,1.3,1.4,2.3,2.4 "$tmpdir/base.tsv" "$tmpdir/scen.tsv" 2>/dev/null | while IFS=$'\t' read -r dom key bt bs st ss; do
  [ "$bt" = "$st" ] && [ "$bs" = "$ss" ] && continue
  echo "| \`$dom\` | \`$key\` | $bt ($bs) | $st ($ss) |" >> "$tmpdir/out.md"
done

changed=$(join -t $'\t' -a1 -a2 -e '—' -o 0,1.3,1.4,2.3,2.4 "$tmpdir/base.tsv" "$tmpdir/scen.tsv" 2>/dev/null | while IFS=$'\t' read -r dom key bt bs st ss; do
  [ "$bt" = "$st" ] && [ "$bs" = "$ss" ] && continue
  echo "$dom/$key"
done | wc -l | tr -d ' ')

{
  echo ""
  echo "## Zusammenfassung"
  echo ""
  echo "- Geänderte Keys: **$changed**"
  echo ""
} >> "$tmpdir/out.md"

cat "$tmpdir/out.md"
if [ -n "$OUT" ]; then
  cp "$tmpdir/out.md" "$OUT"
  echo "Wrote $OUT"
fi
