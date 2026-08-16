#!/bin/bash
# generate_incoming_payload_matrix.sh — markdown matrix from probe stdout.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LOG="${1:?usage: generate_incoming_payload_matrix.sh probe.stdout.txt}"
OUT="$ROOT/docs/incoming_payload_matrix.md"

{
  echo "# Incoming Payload Matrix — HomePod mini (<REDACTED_NAME>)"
  echo ""
  echo "**Generiert:** $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "**Log:** \`$LOG\`"
  echo ""
  echo "**Methode:** L0=leer, L1=Command, L2=Shell, L3=Dummy-Metadaten (keine Binärdaten, keine IPA)"
  echo ""
  echo "| Dienst | Command | Payload | Status | Error | ErrorCode | Recv | Conn OK | Device alive |"
  echo "|--------|---------|---------|--------|-------|-----------|------|---------|--------------|"
} > "$OUT"

awk '
  /^PROBE_ROW_BEGIN/ {
    svc=""; cmd=""; lvl=""
    for (i=2;i<=NF;i++) {
      split($i,a,"=")
      if (a[1]=="service") svc=a[2]
      if (a[1]=="command") cmd=a[2]
      if (a[1]=="level") lvl=a[2]
    }
  }
  /^response_Status/ { st=$2 }
  /^response_Error/ { err=$2 }
  /^response_ErrorCode/ { ec=$2 }
  /^response_recv/ { recv=$2 }
  /^PROBE_ROW_END/ {
    conn=""; alive=""
    for (i=2;i<=NF;i++) {
      split($i,a,"=")
      if (a[1]=="conn_open") conn=a[2]
      if (a[1]=="device_alive") alive=a[2]
    }
    printf "| `%s` | `%s` | %s | %s | %s | %s | %s | %s | %s |\n",
      svc, cmd, lvl, st, err, ec, recv, conn, alive
    st=err=ec=recv=conn=alive=""
  }
' "$LOG" >> "$OUT"

{
  echo ""
  echo "## Zusammenfassung"
  echo ""
  alive=$(rg '^FINAL_device_alive' "$LOG" 2>/dev/null | awk '{print $2}' || echo "?")
  fails=$(rg '^FINAL_stability_failures' "$LOG" 2>/dev/null | awk '{print $2}' || echo "?")
  echo "- **Gerät nach Probe stabil:** $alive"
  echo "- **Stability failures während Lauf:** $fails"
  echo ""
  echo "## Interpretation"
  echo ""
  echo "- **UnknownCommand** = Command nicht implementiert"
  echo "- **InvalidArgument / Missing* / ApplicationVerificationFailed** = Command existiert, Payload unzureichend/ungültig"
  echo "- **Complete / BrowsingApplications** = Metadaten-Request akzeptiert"
  echo "- **SecureStart != 0** = Dienst nicht erreichbar"
  echo ""
} >> "$OUT"

echo "Wrote $OUT"
