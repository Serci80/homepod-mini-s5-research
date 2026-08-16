# Claim Matrix

Status values: **CONFIRMED** | **STRONG INDICATION** | **OPEN** | **REFUTED** | **NOT TESTED IN THIS REPOSITORY**

Evidence paths are relative to this repository.

| Claim | Status | Evidence | Counter-evidence | Confidence | Notes |
|-------|--------|----------|------------------|------------|-------|
| USB BootedOS erkannt | CONFIRMED | `docs/USB_BOOTEDOS.md`; `docs/PROJECT_STATUS.md`; `evidence/enter_recovery_preflight_redacted.txt` (Lockdown keys while BootedOS session) | — | high | VID `0x05AC` |
| PID `0x12B0` erkannt | CONFIRMED | `docs/USB_BOOTEDOS.md`; `docs/PROJECT_STATUS.md`; `docs/RECOVERY_CONFIRMED.md` | — | high | BootedOS product ID |
| Lockdown-Verbindung möglich | CONFIRMED | `evidence/enter_recovery_preflight_redacted.txt`; `evidence/recovery_success_redacted.txt` | — | high | MobileDevice path |
| `AMDeviceConnect` erfolgreich | CONFIRMED | `evidence/enter_recovery_preflight_redacted.txt`; `evidence/recovery_success_redacted.txt` (`0x00000000` / `kAMDSuccess`) | — | high | |
| `AMDeviceStartSession` erfolgreich | CONFIRMED | same as Connect | — | high | |
| `AMDeviceEnterRecovery` returns `kAMDSuccess` | CONFIRMED | `evidence/recovery_success_redacted.txt`; `evidence/enter_recovery_orchestrator_redacted.log` | — | high | API acceptance only |
| Enter-Recovery-Befehl tatsächlich gesendet | CONFIRMED | `evidence/recovery_success_redacted.txt` (`ENTER_RECOVERY_SENT yes`); `evidence/enter_recovery_orchestrator_redacted.log` (Phase 2 send) | Preflight: `ENTER_RECOVERY_SENT no` in `enter_recovery_preflight_redacted.txt` | high | Exactly one send in phase 2 |
| Finder erkannte Recovery | CONFIRMED | `docs/RECOVERY_CONFIRMED.md`; UI observation documented; local screenshot (gitignored) | — | high | Visible confirmation, separate from API |
| Echter Zustandswechsel bestätigt | CONFIRMED | `docs/RECOVERY_CONFIRMED.md` (PID `0x12B0` → `0x1281`); `docs/PROJECT_STATUS.md` | — | high | USB + Finder; not deduced from API alone |
| `kAMDSuccess` allein beweist Zustandswechsel | REFUTED | — | Separation in README Research Summary; exit path shows RC=0 without BootedOS (`evidence/exit_recovery_failed_redacted.txt`) | high | Success code ≠ durable mode proof |
| Recovery-PID beobachtet | CONFIRMED | `docs/USB_BOOTEDOS.md`; `docs/RECOVERY_CONFIRMED.md`; `docs/PROJECT_STATUS.md` (`0x1281`) | — | high | |
| Software Recovery Exit funktioniert | REFUTED | — | `evidence/exit_recovery_failed_redacted.txt`; `docs/RECOVERY_EXIT_RESULTS.md` | high | No return to BootedOS |
| `AMRecoveryModeDeviceSetAutoBoot` erfolgreich (API RC) | CONFIRMED | `evidence/exit_recovery_failed_redacted.txt` (`rc=0x00000000`) | Device stayed Recovery | high | API RC only |
| `AMRecoveryModeDeviceReboot` erfolgreich (API RC) | CONFIRMED | `evidence/exit_recovery_failed_redacted.txt` (`rc=0x00000000`) | Device stayed Recovery | high | API RC only |
| RC=0 führte zu BootedOS | REFUTED | — | `evidence/exit_recovery_failed_redacted.txt`; `docs/RECOVERY_EXIT_RESULTS.md` | high | Primary negative result |
| irecovery-Varianten führten zu BootedOS | REFUTED | — | `evidence/exit_recovery_failed_redacted.txt`; `docs/RECOVERY_EXIT_RESULTS.md` | high | setenv/saveenv/reboot/go/-n |
| Finder Update/Restore bringt zurück zu BootedOS | CONFIRMED | `docs/RECOVERY_EXIT_RESULTS.md`; `docs/PROJECT_STATUS.md` (RestoreOS `0x12AC` → BootedOS `0x12B0`) | — | high | Only proven return path; firmware path |
| Sleep vorhanden | REFUTED | — | `docs/OPEN_QUESTIONS.md`; `docs/CONTROL_PANEL.md`; README | high | No notification name / no successful post |
| Wake vorhanden | REFUTED | — | same | high | |
| USB-Audio-Interface vorhanden | NOT TESTED IN THIS REPOSITORY | — | No SPAudio / USB-audio capture archived here | n/a | Do not claim |
| Recovery-Panel löst nur bestätigte Aktionen aus | CONFIRMED | `tools/homepod_control_panel.sh`; `docs/CONTROL_PANEL.md` | Exit/Sleep/Wake disabled; Enter requires 2× `RECOVERY` | high | No auto-send on start; no Restore wired |

### Notes

- Prefer citing non-empty redacted evidence listed in `evidence/INDEX.md`.
- Do not treat API `kAMDSuccess` / RC=0 as proof of BootedOS↔Recovery transition without USB/Finder (or equivalent) confirmation.
