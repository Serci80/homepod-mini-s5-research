# HomePod Recovery Research

## Research Summary

**Device:**  
HomePod mini / `AudioAccessory5,1` / `B520AP`

**OS:**  
26.5 / `23L471`

**Transport:**  
USB BootedOS → MobileDevice / Lockdown session

**Confirmed:**
- `AMDeviceConnect` succeeds
- `AMDeviceStartSession` succeeds
- `AMDeviceEnterRecovery` returns `kAMDSuccess`
- `ENTER_RECOVERY_SENT = yes`
- Finder later identifies the device in recovery mode
- software recovery-exit attempts did not return the device to BootedOS

**Not proven:**
- `kAMDSuccess` alone guarantees a state transition
- a reliable software-only exit from recovery exists
- Sleep/Wake control exists

**Primary blocker:**  
No confirmed software path returns the HomePod from recovery to BootedOS without Finder Update/Restore.

### Three separate observations (do not collapse into one causal chain)

| # | Observation | Meaning |
|---|-------------|---------|
| 1 | API accepted the request | `AMDeviceEnterRecovery` returned `kAMDSuccess` (`0x00000000`) |
| 2 | Command was sent | Tool logged `ENTER_RECOVERY_SENT=yes` (exactly one Lockdown `EnterRecovery`) |
| 3 | USB/Finder later confirmed recovery | USB PID `0x1281` and Finder recovery UI observed after the send |

API success and `ENTER_RECOVERY_SENT` are **not** by themselves proof of a durable mode change. The mode change is a **later, independent** confirmation (USB/Finder).

### Audit matrices

- [CLAIM_MATRIX.md](docs/CLAIM_MATRIX.md)
- [REPRODUCTION_MATRIX.md](docs/REPRODUCTION_MATRIX.md)
- [ERROR_CODE_REGISTER.md](docs/ERROR_CODE_REGISTER.md)
- [NEGATIVE_RESULTS.md](docs/NEGATIVE_RESULTS.md)
- [RECOVERY_CALL_GRAPH.md](docs/RECOVERY_CALL_GRAPH.md)
- [CONTROL_PANEL.md](docs/CONTROL_PANEL.md)
- [evidence/INDEX.md](evidence/INDEX.md)

---

Lokale Sammlung belastbarer Ergebnisse zur USB-/MobileDevice-/Recovery-Forschung
am **HomePod mini** (`AudioAccessory5,1` / `B520AP`).

## Kurzstatus

| Funktion | Status |
|----------|--------|
| Status lesen | bestätigt |
| Enter Recovery (API + send + later USB/Finder) | bestätigt (drei Stufen getrennt) |
| Exit Recovery per Tool | fehlgeschlagen (RC=0, blieb Recovery) |
| Exit über Finder Update/Restore | bestätigt (einziger belegter Rückweg) |
| Sleep | nicht belegt |
| Wake | nicht belegt |

## Gerät

- HomePod mini · ProductType `AudioAccessory5,1` · Board `B520AP`
- USB BootedOS erkannt über PID **`0x12B0`**
- CoreDevice (parallel, nicht der EnterRecovery-Pfad): paired / wired tunnel wenn BootedOS
- Enter Recovery: Lockdown `AMDeviceEnterRecovery` → API `kAMDSuccess` + `ENTER_RECOVERY_SENT=yes`; später USB PID **`0x1281`** / Finder Recovery
- Software-Exit: `AMRecoveryModeDeviceSetAutoBoot(true)` + `AMRecoveryModeDeviceReboot` → RC=0, **blieb Recovery**
- irecovery-Varianten: ebenfalls **keine** Rückkehr zu BootedOS
- Einziger belegter Rückweg: **Finder Aktualisieren/Wiederherstellen**
- Sleep/Wake: **nicht belegt**
- Control Panel startet **keine** Recovery-Aktion automatisch

## Start

Doppelt klicken: `START_PANEL.command`  
oder: `./tools/homepod_control_panel.sh`

Lokale IDs: `config/homepod_local.json` (nicht für Git — siehe `.gitignore`).  
Panel-Dokumentation: [docs/CONTROL_PANEL.md](docs/CONTROL_PANEL.md).

## Struktur

- `tools/` — Control Panel
- `docs/` — konsolidierte Erkenntnisse + Audit-Matrizen
- `source/` — C-/Shell-Quellen (Enter/Exit Recovery)
- `evidence/` — redigierte Logs (+ `INDEX.md` mit SHA-256)
- `screenshots/` — **nur lokal** (gitignored; nicht Teil der öffentlichen Evidence)

## License

MIT — see [LICENSE](LICENSE).
