# NANDInfo Differentialanalyse — Werkzeuge und Anleitung

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Status:** Vorbereitung abgeschlossen; **kein** zweiter Snapshot automatisch erfasst

---

## 1. Snapshot A (gesichert)

| Feld | Wert |
|------|------|
| Quelle | `private/nand/NANDInfo.bin` (unverändert belassen) |
| Kopie | `private/nand/snapshots/NANDInfo_A.bin` |
| Größe | `35216` Bytes |
| SHA-256 | `bfe7afc180ec190f705093abbf3a7c43125524dfbae9aafa16bcfe899a442590` |
| `cmp` Quelle↔A | identisch |

Rohblobs bleiben unter `private/nand/` / `private/nand/snapshots/` (gitignored). Nicht in ZIP.

---

## 2. Werkzeuge

### 2.1 `tools/compare_nandinfo.py`

Arbeitshypothese: 16-Byte-Datensatz = LE `u32 field0`, `u32 field1`, `u64 value`.

Ausgabe u. a.:

- identische / geänderte Datensätze (mit Index und Offset)
- neu gesetzt (war Null) / auf Null gefallen
- `delta_value` des u64
- Häufigkeiten `field0` / `field1` je Snapshot
- konstante Felder über alle übergebenen Snapshots
- monotone Zähler-Kandidaten (field0/field1 konstant, value monoton, mindestens eine echte Änderung)
- Schwärzung nur bei erkannten UDID-/MAC-Mustern im Text

Selbsttest A↔A: `identical=2201`, `changed=0`.

### 2.2 `tools/fetch_nand_snapshot.sh`

Manuell weiterer Snapshot nur über bestehenden NANDInfo-GetValue-Pfad (`lockdown_nandinfo_fetch.c`).

- Schreibt `private/nand/snapshots/NANDInfo_<LABEL>.bin`
- Überschreibt bestehende Dateien nicht
- Label `A` ist gesperrt
- Keine anderen Domains/Services

---

## 3. Anleitung (manuell)

Nach einer gewünschten Wartezeit / Nutzung **ohne** automatische Geräteänderung:

```bash
./tools/fetch_nand_snapshot.sh B
# optional später:
./tools/fetch_nand_snapshot.sh C

/usr/bin/python3 tools/compare_nandinfo.py \
  private/nand/snapshots/NANDInfo_A.bin \
  private/nand/snapshots/NANDInfo_B.bin

# drei Snapshots:
/usr/bin/python3 tools/compare_nandinfo.py \
  private/nand/snapshots/NANDInfo_A.bin \
  private/nand/snapshots/NANDInfo_B.bin \
  private/nand/snapshots/NANDInfo_C.bin
```

---

## 4. Nicht ausgeführt

- kein automatischer Fetch von Snapshot B/C
- keine Geräteänderung
- kein Export von Rohblobs

---

## 5. ZIP-Inhalt

`exports/homepod_nandinfo_diff_tools.zip`:

- `homepod_nandinfo_diff_tools.md` (dieser Bericht)
- `compare_nandinfo.py`
- `fetch_nand_snapshot.sh`

Nicht enthalten: NANDInfo-Blobs, Binärdateien des Fetch-Programms.
