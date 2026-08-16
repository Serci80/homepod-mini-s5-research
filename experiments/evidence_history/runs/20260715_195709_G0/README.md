# Gate-Test
- Gate: G0
- Startzeit: 2026-07-15T17:57:09Z
- Endzeit: 2026-07-15T18:02:52Z
- Dauer: 343s
- Dry-run: 0
- Note: Apple 20W Power-only
- HomePod-Zustand vorher: siehe before/
- HomePod-Zustand nachher: siehe after/
- USB-PID vorher: none
- USB-PID nachher: none
- LED vorher: weiß
- LED nachher: weiß
- AirPlay sichtbar: yes
- RAOP sichtbar: yes
- HostAttached: n/a
- ExternalConnected: n/a
- Sink Allocation: n/a
- Fehler: none
- Benutzerbeobachtung:
```
LED_before=weiß
airplay_sichtbar=j
normal_reaktion=j
extra=nein
LED_after=weiß
```

## Ergebnis

Nur Korrelationen / Differenzen — **keine automatische Kausalität**.

BEWIESEN:
- Evidenzordner erzeugt: `/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/20260715_195709_G0`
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
