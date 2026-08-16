# Syslog live — abgeschlossen (soft-BLOCKED)

**Run:** `evidence/runs/20260716_202957_syslog_diagnose`  
**Gerät:** AudioAccessory5,1 / audioOS 26.5 / paired ✔  
**Skript:** `tools/homepod_syslog_diagnose.sh`

## Ergebnis

| Pfad | Start | Daten |
|------|-------|-------|
| `com.apple.syslog_relay` (live-old) | ✔ ENTER_OK (~40 ms) | ❌ **0 Zeilen** in 8 s (offen, still) |
| `com.apple.os_trace_relay` PidList | ✔ **156 PIDs** | Service spricht Protokoll |
| `os_trace_relay` syslog-Stream | — | ❌ **ConnectionResetError** beim Start-Request |

Frühere Timed-Captures (`live-old` 15 s, `live --userspace` 20 s) = **0 Bytes** — konsistent.

## Verdict

- Lockdown-Relays **existieren**, liefern aber **keinen nutzbaren Live-Stream** auf diesem Consumer-HomePod.
- Kein Tunnel-/Restore-Aufwand mehr für InsufficientPower-Live-Logs.
- AirPlay/Power-Kette bleibt auf **Code+HW-Synthese** (bereits ✔).

**Label:** soft-BLOCKED — Track geschlossen.
