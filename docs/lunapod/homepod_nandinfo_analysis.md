# NANDInfo-Analyse — lokal, nur Struktur

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Zeitstempel:** `20260710_141546`  
**Quelle des Blobs:** Lockdown `AMDeviceCopyValue(device, "com.apple.disk_usage", "NANDInfo")` → CFData  
**Lokale Rohdatei (nicht im Export):** `private/nand/NANDInfo.bin`  
**Fetch-Quellcode:** `tools/lockdown_nandinfo_fetch.c`  
**Analyse-Skript:** `tools/analyze_nandinfo.py`

---

## 1. Belegt

| Messgröße | Wert |
|-----------|------|
| Dateigröße | `35216` Bytes |
| SHA-256 | `bfe7afc180ec190f705093abbf3a7c43125524dfbae9aafa16bcfe899a442590` |
| Shannon-Entropie | `0.959840` bit/Byte (Max 8.0) |
| `file` | `data` |
| Null-Bytes | `32223` |
| Nicht-Null-Bytes | `2993` |
| Trailing-Null-Bytes | `13019` |
| `size % 16` | `0` |
| Druckbare Strings (`strings -n 4`) | `0` |
| `plutil -lint` | Fehler: Unexpected character at line 1 |
| `plutil -convert xml1` | fehlgeschlagen (kein Property List) |
| Python `plistlib.loads` | `InvalidFileException` |
| Magic `bplist00` | nein |
| Magic gzip (`1f 8b`) | nein |
| Magic ZIP (`PK`) | nein |
| Leading ASN.1 `0x30` | nein (Leading `0x01`) |
| Erste 8 Bytes (hex) | `0100000001000000` |
| Session Fetch | Connect/StartSession/CopyValue/Stop/Disconnect jeweils erfolgreich; nur Key `NANDInfo` |

Erste 256 Bytes und letzte 256 Bytes: siehe geschwärzte/exportierte Hexdumps (letzte 256 Bytes = ausschließlich `00`).

---

## 2. Format erkannt

| Frage | Ergebnis |
|-------|----------|
| Dateiformat laut `file` | unspezifisch `data` |
| Property List (binär/XML) | **nein** (plutil + plistlib negativ) |
| Bekanntes Kompressionsformat (gzip/zip/zstd/lz4 Magic) | **nein** |
| ASN.1-DER (starke Hinweise) | **nein** → ASN.1-Parser nicht ausgeführt |
| Komprimiert/verschlüsselt (heuristisch) | Entropie sehr niedrig → **kein** Hinweis auf starke Kompression/Verschlüsselung |
| Erkannte Schlüssel (Plist) | keine (kein Plist) |
| Strukturtypen (Plist) | keine |

---

## 3. Interpretation (nicht als Spezifikation belegt)

| Beobachtung | Einordnung |
|-------------|------------|
| `35216 = 2201 × 16` | Größe passt exakt auf 16-Byte-Raster |
| Prefix-Muster `u32 LE`, `u32 LE`, `u64 LE` | Für die ersten Einträge sichtbar (z. B. field0=1..14, field1 oft `1`) |
| Angenommenes Layout | little-endian `u32` + `u32` + `u64` pro 16 Bytes |
| Bei diesem Layout | `2201` Datensätze; davon `1374` komplett null; `827` nicht null; `589` verschiedene field0-Werte |
| field1-Histogramm (Layout-Annahme) | u. a. `0→1851`, `1→295`, weitere kleine Zähler |
| Bedeutung der Tags/Werte | **nicht ermittelt** (keine Host-Doku/Strings `NANDInfo` in MobileDevice/AMPDevicesAgent gefunden) |
| NAND / Partitionen / Controller / Wear-Leveling | **nicht ermittelt** aus dem Blob; Key-Name lautet geräteseitig `NANDInfo` unter `com.apple.disk_usage` |

---

## 4. Nicht ermittelt

- Offizielle Formatbeschreibung von `NANDInfo`
- Semantik einzelner Tag-/Wert-Felder
- Ob das 16-Byte-Layout über die gesamte Datei die intendierte Struktur ist
- Partitionstabellen, Controller-IDs, Wear-Leveling-Metriken als benannte Felder
- Inhaltliche Auswertung von `NANDInfo` jenseits der Strukturmetriken oben

---

## 5. Export-Inhalt / Ausschlüsse

**ZIP enthält:** Bericht, `lockdown_nandinfo_fetch.c`, `analyze_nandinfo.py`, geschwärzte Textausgaben (Metriken, Hexdump first/last 256, plutil-Fehler, Record-Layout-Metriken).

**ZIP enthält nicht:** `NANDInfo.bin`, vollständige Strings-Ausgabe, Probe-Binärdateien, Hexdumps mit privaten Kennungen (in first/last 256 keine UDID/MAC/Serial als Text).

Rohdaten verbleiben nur unter `private/nand/` (gitignored).
