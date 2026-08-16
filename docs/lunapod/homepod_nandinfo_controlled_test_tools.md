# Kontrollierte NANDInfo-Messreihe B → C → D — Werkzeuge

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Snapshots unverändert belassen:** A, B  
**Automatisch erfasst in diesem Schritt:** keine (kein C/D-Fetch, kein Neustart)

---

## 1. Vorhandene Snapshots (lokal, nicht exportiert)

| Label | Pfad | SHA-256 |
|-------|------|---------|
| A | `private/nand/snapshots/NANDInfo_A.bin` | `bfe7afc1…2590` |
| B | `private/nand/snapshots/NANDInfo_B.bin` | `8c0444a7…759b` |

---

## 2. Erweiterter Vergleicher

`tools/compare_nandinfo.py` vergleicht jeden geänderten 16-Byte-Block parallel als:

| Sicht | Layout |
|-------|--------|
| `u32x4` | 4 × uint32 LE |
| `u64x2` | 2 × uint64 LE |
| `u32_u32_u64` | uint32, uint32, uint64 LE |
| `raw` | 16 Bytes hex |

Pro Änderung zusätzlich: Offset, Deltas aller vier u32, beider u64, Legacy-Darstellung, raw vorher/nachher, Byte-Änderungsmaske.

Gruppierung identischer Deltas (u. a. Hervorhebung von `|delta| ∈ {795,115,1503,61,11}`).

---

## 3. Messplan (manuell)

Regeln während der gesamten Reihe:

- HomePod **nicht** neu starten
- keine anderen Tests parallel
- nur NANDInfo-GetValue über `./tools/fetch_nand_snapshot.sh`
- keine weiteren Lockdown-Domains

### Snapshot C — Idle

1. Gerät unbedient lassen.
2. **10 Minuten** warten (keine Musik, keine Siri-Interaktion, keine weiteren Probes außer dem Fetch).
3. Sofort danach:

```bash
./tools/fetch_nand_snapshot.sh C
```

### Snapshot D — Musik

1. Direkt nach C: **exakt 5 Minuten** Musikwiedergabe starten/laufen lassen.
2. HomePod nicht neu starten.
3. Sofort danach:

```bash
./tools/fetch_nand_snapshot.sh D
```

### Auswertung nach C und D

```bash
./tools/run_controlled_after_CD.sh
```

Schreibt lokal (nicht für Rohblob-Export):

| Datei | Inhalt |
|-------|--------|
| `private/nand/analysis/B_vs_C_idle.txt` | Multi-View Diff B→C |
| `private/nand/analysis/C_vs_D_music.txt` | Multi-View Diff C→D |
| `private/nand/analysis/B_C_D_classification.txt` | Klassifikation |

---

## 4. Klassifikationslabels (beobachtend)

| Label | Kriterium |
|-------|-----------|
| `time_only` | geändert B→C, unverändert C→D |
| `music_additional` | geändert C→D |
| `constant` | unverändert B→C und C→D |
| `falling_instant` | mindestens ein u32-/u64-Delta &lt; 0 auf einem Schritt |
| `mirrored_or_duplicate_counter` | gleiches Nicht-Null-Delta an ≥2 Offsets im selben Schritt |
| `structure_unclear` | Änderung ohne klare Zuordnung zu den obigen Mustern allein |

**Nicht** als NAND-Wear, Temperatur oder I/O interpretieren ohne kontrollierten Beleg.

---

## 5. ZIP-Inhalt

`exports/homepod_nandinfo_controlled_test_tools.zip`:

- dieser Bericht
- `compare_nandinfo.py`
- `fetch_nand_snapshot.sh`
- `run_controlled_after_CD.sh`
- optionaler A↔B-Selbsttest-Log (ohne Blobs)

Nicht enthalten: NANDInfo-Blobs, Fetch-Binaries.
