# T8006_SECUREROM_DESCRIPTOR_CAPTURE_001 — STATUS

**Ergebnis: SUCCESS** (2026-08-07)

| Check | Ergebnis | Label |
|-------|----------|-------|
| Soft-DFU Operator | ACK + `MODE: DFU` | FAKT (`20260807_170022`) |
| Capture | GET_DESCRIPTOR only | FAKT `capture_meta.txt` |
| Nach Capture noch DFU | `irecovery -q` OK | FAKT |
| Rohbytes | `raw_descriptors.bin` | **INKONSISTENT / nicht verifizierbar** |
| Decode + Vergleich | `decoded_descriptors.md` | FAKT (Decode vorhanden) |

### Provenienz-Hinweis zu den Rohbytes

- `capture_meta.txt` dokumentiert `raw_descriptors_len=329`.
- Ältere Statuszeilen nannten `625 B`.
- Die referenzierte `raw_descriptors.bin` fehlt sowohl in der Public Copy als auch im aktuellen Originalordner.
- Der veröffentlichte Decode bleibt technisch brauchbar; der Rohartefakt-Hash ist derzeit **nicht** nachprüfbar.
- Private Nonce-Bytebereiche in Stringdeskriptoren sind in `descriptors_hex.md` / Decode zu anonymisieren bzw. bereits als Struktur zu lesen; Geräte-IDs nur als Platzhalter.

## Kernfunde

1. **`wTransferSize = 0x0800`** live — deckt libirecovery DFU-Chunks.  
2. **DFU Interface `FE/01/00`, 0 Endpoints** — Control-only.  
3. **NONC/SNON = String Index 1**, nicht im Serial (Index 4).  
4. Product-String: `Apple Mobile Device (DFU Mode)`.  
5. Live Config+DFU-Functional byte-gleich dem Layout-Fragment in `descriptors_t8006.h`.
