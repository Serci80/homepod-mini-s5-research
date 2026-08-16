# Gate-Test
- Gate: G1
- Startzeit: 2026-07-15T17:54:22Z
- Endzeit: 2026-07-15T17:54:22Z
- Dauer: 0s
- Dry-run: 1
- Note: dry-run G1 verify
- HomePod-Zustand vorher: siehe before/
- HomePod-Zustand nachher: siehe after/
- USB-PID vorher: none
- USB-PID nachher: none
- LED vorher: dry-run
- LED nachher: dry-run
- AirPlay sichtbar: no_or_unknown
- RAOP sichtbar: no_or_unknown
- HostAttached: HostAttached => true
- ExternalConnected: ExternalConnected => true
- Sink Allocation: n/a
- Fehler: none
- Benutzerbeobachtung:
```
LED_before=dry-run-mock
airplay_sichtbar=unbekannt (dry-run)
normal_reaktion=unbekannt (dry-run)
extra=dry-run
LED_after=dry-run-mock
```

## Ergebnis

Nur Korrelationen / Differenzen — **keine automatische Kausalität**.

BEWIESEN:
- Evidenzordner erzeugt: `/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/20260715_195422_G1`
- before/after Snapshots vorhanden (oder dry-run mocks)
- Siehe `diff/summary_diff.txt` für Extrakte

WAHRSCHEINLICH:
- (manuell vom Operator zu ergänzen nach Review der Diffs)

SPEKULATION:
- (keine automatischen Kausalaussagen)

## Offene Punkte
- Manuelle Review der mdns-/USB-Rohdaten
- LED-/AirPlay-Operatorantworten prüfen

## Nächster sinnvoller Gate-Test
- Nach G0: G1 zur Mac-USB-Reproduktion
- Nach G1: G0 falls noch kein Power-only
- G2/G3 nur mit expliziter Freigabe und Restore-Plan
