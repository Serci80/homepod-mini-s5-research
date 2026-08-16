# Gate-Test
- Gate: G1
- Startzeit: 2026-07-15T18:05:11Z
- Endzeit: 2026-07-15T18:07:57Z
- Dauer: 166s
- Dry-run: 0
- Note: Mac USB Baseline
- HomePod-Zustand vorher: siehe before/
- HomePod-Zustand nachher: siehe after/
- USB-PID vorher: 0x12B0
- USB-PID nachher: 0x12B0
- LED vorher: orange blinkend
- LED nachher: orange blinkend
- AirPlay sichtbar: yes
- RAOP sichtbar: no_or_unknown
- HostAttached:   "HostAttached" => true
- ExternalConnected:   "ExternalConnected" => true
- Sink Allocation: 500
- Fehler: none
- Benutzerbeobachtung:
```
LED_before=orange blinkend
airplay_sichtbar=n
normal_reaktion=n
extra=nein
LED_after=orange blinkend
```

## Ergebnis

Nur Korrelationen / Differenzen — **keine automatische Kausalität**.

BEWIESEN:
- Evidenzordner erzeugt: `/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/20260715_200511_G1`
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
