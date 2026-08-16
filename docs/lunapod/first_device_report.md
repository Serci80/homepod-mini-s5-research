# Erster Gerätebericht — HomePod mini

**Datum:** 2026-07-10 13:04:03 (UTC+2)  
**Projekt:** LunaPod_Export  
**Diagnoseart:** ausschließlich lesend  
**Zeitstempel der Logs:** `20260710_130403`

---

## 1. Erkanntes USB-Gerät

| Feld | Wert |
|------|------|
| Produktname (USB) | HomePod |
| Hersteller | Apple Inc. |
| USB-Geschwindigkeit | High Speed (480 Mbit/s) |
| USB-Port-Typ | 5 |
| Quelle | `ioreg -p IOUSB -l -w 0` |

`system_profiler SPUSBDataType` lieferte eine leere Liste (`SPUSBDataType: []`). Die Geräteerkennung stammt ausschließlich aus `ioreg`.

Der USB-Deskriptor zeigt „HomePod“. Eine Unterscheidung HomePod / HomePod mini ist aus diesem Deskriptor nicht möglich.

---

## 2. Modus

| Feld | Wert |
|------|------|
| `irecovery -m` | `ERROR: Unable to connect to device` |
| Modus | nicht ermittelt |

---

## 3. VID / PID

| Feld | Wert |
|------|------|
| VID | `0x05AC` (1452) — Apple Inc. |
| PID | `0x12B0` (4784) |

Das Gerät meldet VID `0x05AC` und PID `0x12B0`. [TheAppleWiki](https://theapplewiki.com/wiki/USB_Product_IDs) führt `0x12B0` als **HomePod**. macOS matched den PID über `AppleUSBHostiOSDevice` (`idProductArray` enthält `0x1290`, `0x12A0`, `0x12B0`) — **iOS-Device-USB**, nicht irecovery-Recovery.

**Vollständige Architekturkarte:** `docs/pid_12b0_architecture.md`

PID `0x12B0` ist in libirecovery **nicht** als Recovery-/DFU-PID hinterlegt (`0x1280`–`0x1283`). Das bedeutet: irecovery ist der falsche Detektor für diesen Zustand, nicht dass der USB-Pfad leer ist.

---

## 4. Geräte-Identifikatoren

Quelle: `irecovery -q` → `ERROR: Unable to connect to device`

| Feld | Wert |
|------|------|
| CPID | nicht ermittelt |
| BDID | nicht ermittelt |
| PRODUCT | nicht ermittelt |
| MODEL | nicht ermittelt |
| SRTG / iBoot-Version | nicht ermittelt |
| ECID | nicht ermittelt via `irecovery`; in IOKit vorhanden und in Logs geschwärzt |

---

## 5. Fehlende Werte

| Wert | Status |
|------|--------|
| Modus | nicht ermittelt |
| CPID | nicht ermittelt |
| BDID | nicht ermittelt |
| PRODUCT | nicht ermittelt |
| MODEL | nicht ermittelt |
| SRTG / iBoot-Version | nicht ermittelt |
| Bedeutung von PID `0x12B0` | **belegt** — HomePod / Apple-iOS-Device-USB; siehe `docs/pid_12b0_architecture.md` |
| `system_profiler` USB-Daten | nicht ermittelt (leere Ausgabe) |
| HomePod vs. HomePod mini | nicht ermittelt |

---

## 6. libirecovery 1.3.1

### 6.1 Installationsstand

| Feld | Wert |
|------|------|
| Homebrew | vorhanden (`5.1.15`) |
| libirecovery | `1.3.1` (via Homebrew installiert) |
| Binary | `/opt/homebrew/bin/irecovery` |

### 6.2 Unterstützte Optionen (`irecovery --help`)

| Option | Beschreibung |
|--------|--------------|
| `-i, --ecid ECID` | Verbindung zu Gerät per ECID |
| `-c, --command CMD` | Befehl auf Gerät ausführen |
| `-m, --mode` | Aktuellen Gerätemodus ausgeben |
| `-f, --file FILE` | Datei an Gerät senden |
| `-k, --payload FILE` | limera1n-Exploit-Payload senden |
| `-r, --reset` | Client zurücksetzen |
| `-n, --normal` | Gerät in Normalmodus rebooten |
| `-e, --script FILE` | Recovery-Skript ausführen |
| `-s, --shell` | Interaktive Shell starten |
| `-q, --query` | Geräteinformationen abfragen |
| `-a, --devices` | Alle bekannten Geräte auflisten |
| `-v, --verbose` | Verbose-Ausgabe |
| `-h, --help` | Hilfe |
| `-V, --version` | Version |

### 6.3 Codebasis-Suche

Untersuchter Pfad: `/opt/homebrew/Cellar/libirecovery/1.3.1/`  
Quellcode-Tarball lokal nicht vorhanden (nur Homebrew-Bottle).

#### Suche nach `0x12B0` / `12b0`

| Datei | Zeile | Inhalt |
|-------|-------|--------|
| Textdateien unter Cellar | — | keine Treffer |
| `include/libirecovery.h` | 41–47 | hinterlegte Modi-PIDs: `0x1280`–`0x1283`, `0x1222`, `0x1227`, `0xF014` — kein `0x12B0` |
| `lib/libirecovery-1.0.5.dylib` | — | `0x12B0` als uint16-Konstante: 0 Vorkommen |

#### Suche nach `AudioAccessory` / `HomePod`

| Datei | Zeile | Inhalt |
|-------|-------|--------|
| `NEWS` | 79 | `Add support for HomePod and HomePod mini (device lookup)` |
| `NEWS` | 100 | `Add January 2023 Macs and 2nd generation HomePod models` |
| `lib/libirecovery-1.0.5.dylib` | — | Strings: `AudioAccessory1,1`, `AudioAccessory1,2`, `AudioAccessory5,1`, `AudioAccessory6,1`, `HomePod (1st gen)`, `HomePod mini`, `HomePod (2nd gen)` |

---

## 7. Ausgeführte Befehle

```bash
which brew && brew --version
brew install libirecovery
system_profiler SPUSBDataType > logs/raw/20260710_130403_system_profiler_SPUSBDataType.txt
ioreg -p IOUSB -l -w 0 > logs/raw/20260710_130403_ioreg_IOUSB.txt
/opt/homebrew/bin/irecovery -m > logs/raw/20260710_130403_irecovery_m.txt
/opt/homebrew/bin/irecovery -q > logs/raw/20260710_130403_irecovery_q.txt
/opt/homebrew/bin/irecovery --help
```

---

## 8. Logs

| Befehl | Geschwärzte Kopie |
|--------|-------------------|
| `system_profiler SPUSBDataType` | `logs/redacted/20260710_130403_system_profiler_SPUSBDataType.txt` |
| `ioreg -p IOUSB -l -w 0` | `logs/redacted/20260710_130403_ioreg_IOUSB.txt` |
| `irecovery -m` | `logs/redacted/20260710_130403_irecovery_m.txt` |
| `irecovery -q` | `logs/redacted/20260710_130403_irecovery_q.txt` |

Rohdaten liegen unter `logs/raw/`. ECID und Seriennummern sind in `logs/redacted/` geschwärzt.

---

## 9. Nächster technischer Schritt

**Erledigt (2026-07-10):** Architekturkarte PID `0x12B0` — `docs/pid_12b0_architecture.md`, Mapper `tools/map_pid_12b0.sh`.

**Offen:** Protokoll-Handshake auf bestehenden SecureStart-Diensten (`mobile_image_mounter`, `notification_proxy`, RSD `tunnelservice`) — nicht erneut irecovery/DFU-Tür suchen.
