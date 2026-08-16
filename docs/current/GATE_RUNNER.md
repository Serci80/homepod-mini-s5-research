# Gate Runner – Dokumentation

**Skripte:**
- `tools/run_gate_test.sh` — G0–G4 mit Evidenzordner
- `tools/run_gate_menu.sh` — interaktives Menü
- wiederverwendet: `tools/capture_state_snapshot.sh`

## Aufruf

```bash
cd HomePod_Recovery_Research
./tools/run_gate_test.sh G0
./tools/run_gate_test.sh G0 --note "Apple 20W Netzteil"
./tools/run_gate_test.sh G1 --dry-run
./tools/run_gate_menu.sh
```

## Evidenzstruktur

`evidence/runs/<YYYYMMDD_HHMMSS>_G#/`

- `README.md` — Ergebnisbericht (ohne automatische Kausalität)
- `metadata.txt`, `commands.log`, `checksums.sha256`
- `before/` `during/` `after/` `diff/`
- `operator_observations.txt`, `led_*.txt`

## Gates

| Gate | Aktion | Extra-Confirm |
|---|---|---|
| G0 | Power-only + mDNS/Netz | Enter + LED/AirPlay Fragen |
| G1 | Mac-USB Baseline + Lockdown-Flags | Enter + LED |
| G2 | EnterRecovery (Projekt-Binary) | `I ACCEPT G2` |
| G3 | Finder assist, kein Auto-Restore | `I ACCEPT RESTORE RISK` |
| G4 | Firmware-Inventar/Hashes | braucht `firmware/COMPATIBILITY.md` + ≥2 Images |

## Dry-Run

`--dry-run` erzeugt vollständige Ordnerstruktur mit Mock-Captures. **Kein** EnterRecovery, kein live USB.

## Abhängigkeiten (vorhanden / keine Install)

- bash, rg, shasum, dns-sd, ioreg, system_profiler, xcrun, remotectl
- optional: `LunaPod_Export/tools/lockdown_domain_sweep`
- optional: `enter_recovery_once` / `exit_recovery_once` Binaries

## shellcheck

Falls nicht installiert: `brew install shellcheck` (bewusst nicht automatisch installiert).

## Sicherheit

Kein Y-Kabel, kein Auto-Restore, keine Recovery-Schleife, keine Evidenz-Löschung.
