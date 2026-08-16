# file_relay Source-Test — HomePod (SystemConfiguration)

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Dienst:** `com.apple.mobile.file_relay`  
**Gewählte Source:** `SystemConfiguration`  
**Modus:** ein Lauf, kein Retry, keine zweite Source

---

## Phase 1 — Source-Inventar

Vollständige Tabelle: `source_inventory.md`

**Kernbefund:** Acht Source-Namen in libimobiledevice; zwölf weitere nur in pymobiledevice3; lokal als exakter Source-String nur `Network` (+ Key `Sources`). Dateiname `SystemConfiguration.plist` in MobileDevice, aber nicht der String `SystemConfiguration` als Enum.

---

## Phase 2 — Auswahl

| Kriterium | Entscheidung |
|-----------|--------------|
| Kandidaten ausgeschlossen | `UserDatabases`, `AppleSupport`, `MobileNotes`, `Ubiquity`, `MobileBackup` (Account/Benutzer/App/Cloud) |
| `CrashReporter` | OSS-belegt, aber höheres Privatdaten-Risiko; moderne Tools nutzen andere Dienste (`crashreportmover`) |
| `Network` | Bereits getestet → sofort EOF |
| **Gewählt: `SystemConfiguration`** | In libimobiledevice **und** pymobiledevice3; lokaler Bezug `SystemConfiguration.plist` in MobileDevice; erwartet systemnahe Konfigurationsdateien, keine Benutzer-DB |

---

## Phase 3 — Einmaliger Live-Test

| Feld | Wert |
|------|------|
| Source | `SystemConfiguration` |
| Send-RC | **0** |
| Response-Plist | **nein** (`receive_message_rc=0xE8000084`, `response_dict` null) |
| Status | *nicht empfangen* |
| Error | *nicht empfangen* |
| Rohbytes | **0** |
| EOF/Timeout | `socket_select_immediate=1`, `recv` → **errno 54** (`ECONNRESET`) — kein Timeout, kein sauberes EOF wie bei `Network` |
| Magic Bytes | — |
| Archivtyp | — |
| Dateianzahl | **0** |
| Dateinamen | keine |

**Belegte Schlussfolgerung:** Auch `SystemConfiguration` erzeugt auf dem HomePod keine gerahmte Plist-Antwort und kein Archiv. Das Verhalten unterscheidet sich von `Network` (EOF) durch **Connection Reset** — beides endet mit 0 Nutzdaten.

---

## Artefakte

| Datei | Inhalt |
|-------|--------|
| `homepod_file_relay_source_test.md` | dieser Bericht |
| `source_inventory.md` | Source-Inventar |
| `file_relay_source_test.c` | Quellcode |
| `build_command.txt` | Build-Befehl |
| `live_log_redacted.txt` | bereinigtes Log |
| `filename_inventory_redacted.txt` | leer (kein Archiv) |

Keine Roharchive, keine Binärdateien, keine privaten Kennungen.
