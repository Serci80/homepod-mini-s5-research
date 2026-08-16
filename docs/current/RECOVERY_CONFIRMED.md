# Recovery bestätigt

Drei **getrennte** Beobachtungen (keine einzelne Kausalkette):

1. **API accepted the request** — `AMDeviceEnterRecovery` → `kAMDSuccess`
2. **Command was sent** — `ENTER_RECOVERY_SENT=yes` (genau ein Lockdown-`EnterRecovery`)
3. **USB/Finder later confirmed recovery** — PID `0x1281` + Finder Recovery-UI

## Laufzeittest (1–2)

- Tool: `source/enter_recovery_once.c` (`send-once`)
- Skript: `source/homepod_enter_recovery_runtime_test.sh`
- API: `AMDeviceEnterRecovery` (Lockdown Request `EnterRecovery`)
- Connect / StartSession / EnterRecovery: jeweils `kAMDSuccess` (`0x00000000`)
- `ENTER_RECOVERY_SENT=yes`
- Genau ein Request; kein DFU, kein automatischer Restore, kein Firmware-Upload
- Call graph: `docs/RECOVERY_CALL_GRAPH.md`

## Sichtbares Ergebnis (3)

- USB-PID BootedOS `0x12B0` → Recovery `0x1281` (spätere Beobachtung)
- Finder zeigte Wiederherstellungsmodus (UI-Beobachtung; Screenshot nur lokal / gitignored)
- BootedOS danach nicht mehr verfügbar bis Restore/Update

## Abgrenzung

| Pfad | Übergang |
|------|----------|
| Direkter EnterRecovery | BootedOS → Recovery (API+send; state via USB/Finder) |
| Finder-Restore | BootedOS → Recovery → RestoreOS → BootedOS |

Evidence (redigiert): `evidence/recovery_success_redacted.txt`; orchestrator: `evidence/enter_recovery_orchestrator_redacted.log`
