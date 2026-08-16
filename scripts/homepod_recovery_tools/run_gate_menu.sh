#!/usr/bin/env bash
# run_gate_menu.sh — interaktives Menü für run_gate_test.sh
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
RUNNER="$SCRIPT_DIR/run_gate_test.sh"
RUNS="$ROOT/evidence/runs"

if [[ ! -x "$RUNNER" ]]; then
  echo "ERROR: $RUNNER not executable" >&2
  exit 1
fi

while true; do
  cat <<'EOF'

HomePod Research Gate Runner
1. G0 – Power-only
2. G1 – Mac-USB Baseline
3. G2 – Recovery
4. G3 – Finder Update/Restore
5. G4 – Firmwarevergleich
6. Letzten Lauf anzeigen
7. Evidenzordner öffnen
8. Beenden

EOF
  read -r -p "Auswahl [1-8]: " choice
  case "$choice" in
    1)
      read -r -p "Optionale Notiz: " note || true
      if [[ -n "${note:-}" ]]; then
        "$RUNNER" G0 --note "$note"
      else
        "$RUNNER" G0
      fi
      ;;
    2)
      read -r -p "Optionale Notiz: " note || true
      if [[ -n "${note:-}" ]]; then
        "$RUNNER" G1 --note "$note"
      else
        "$RUNNER" G1
      fi
      ;;
    3) "$RUNNER" G2 ;;
    4) "$RUNNER" G3 ;;
    5) "$RUNNER" G4 ;;
    6)
      if [[ -f "$RUNS/LATEST_GATE.txt" ]]; then
        lid="$(cat "$RUNS/LATEST_GATE.txt")"
        echo "LATEST: $lid"
        if [[ -f "$RUNS/$lid/README.md" ]]; then
          cat "$RUNS/$lid/README.md"
        else
          ls -la "$RUNS/$lid" 2>/dev/null || echo "missing dir"
        fi
      else
        echo "Kein LATEST_GATE.txt — noch kein Gate-Lauf."
      fi
      ;;
    7)
      mkdir -p "$RUNS"
      open "$RUNS" 2>/dev/null || echo "Öffne manuell: $RUNS"
      ;;
    8) exit 0 ;;
    *) echo "Ungültige Auswahl" ;;
  esac
done
