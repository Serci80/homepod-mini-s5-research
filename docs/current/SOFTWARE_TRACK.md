# Software-Track — freigegeben (2026-07-18)

## Operator-Freigabe

- Desktop-Daten (`/Users/<USER>/Desktop/…`) dürfen bei Bedarf gelesen und für die Forschung genutzt werden.
- Code im Projekt darf umgeschrieben/erweitert werden, wenn es dem Software-Track dient.
- Pad-/HW-Scan auf USB-PID-Wechsel: **abgeschlossen negativ** (immer `4784` = `0x12B0`).

## Belegter Stand

| Spur | Status |
|------|--------|
| USB-Zustände `0x12B0` / `0x1281` / `0x12AC` | **softwaregesteuert** (Host + Firmware) |
| Innere Testpads → PID | **kein Effekt** |
| SecureROM `0x1227` | **nie** gesehen; Force-Pfad nur MRE/SWD dokumentiert (nicht Consumer-Soft) |

## Erlaubte Desktop-Quellen (Inventar)

| Pfad | Nutzen |
|------|--------|
| `Desktop/HomePod_Recovery_Research` | Primärrepo |
| `Desktop/LunaPod_Export` (+ `LunaPod_Export 2`) | MRE/PutIntoDFU, Recovery-Exit, Board-Inventar |
| `Desktop/HomePod_Developer_Door_Research` | Dev-/Door-Spur |
| `Desktop/HomePod_Audio_Research_Working` | Audio/AirPlay |
| `Desktop/usbliter8` | DFU-Exploit-Code (nur relevant wenn `0x1227`) |
| `Desktop/homepod_*` Traces/Captures | historische Logs |
| `Downloads/AudioAccessory5,1_*_Restore.ipsw` | IPSW-Analyse |

## Nächste Arbeit (Software only)

1. Host-APIs weiter kartieren: MobileDevice / AMP / Recovery→Restore (ohne Soft-/Restore-Repeat ohne Auftrag).
2. LunaPod `MRE_DFU_INFRASTRUCTURE_ANALYSIS.md` — **eingebunden** als `docs/MRE_DFU_INFRASTRUCTURE_ANALYSIS.md`.
3. Tools: `tools/software_host_probe.py` live getestet.
4. DDI auto-mount: **FAIL** (kein personalized Image für AudioAccessory 26.5) — siehe `docs/SOFTWARE_TRACK_EXEC_20260718.md`.
5. Gerät nach Restore: **Unactivated** + **BrickState=true** → Home-App-Setup (Operator).
6. `0x1227`: MRE fehlt — Soft-DFU bleibt No-Op.

## Stop-Regeln (weiterhin)

- Kein PutIntoDFU-/Soft-DFU-Repeat ohne expliziten Auftrag.
- Kein usbliter8-Live ohne `0x1227`.
- Kein destruktives Pad-Shorting.
