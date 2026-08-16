# T8006_SECUREROM_DESCRIPTOR_CAPTURE_001 — STATUS

**Ergebnis: SUCCESS** (2026-08-07)

| Check | Ergebnis | Label |
|-------|----------|-------|
| Soft-DFU Operator | ACK + `MODE: DFU` | FAKT (`20260807_170022`) |
| Capture | GET_DESCRIPTOR only | FAKT `capture_meta.txt` |
| Nach Capture noch DFU | `irecovery -q` OK | FAKT |
| Rohbytes | `raw_descriptors.bin` (625 B) | FAKT |
| Decode + Vergleich | `decoded_descriptors.md` | FAKT |

## Kernfunde

1. **`wTransferSize = 0x0800`** live — deckt libirecovery DFU-Chunks.  
2. **DFU Interface `FE/01/00`, 0 Endpoints** — Control-only.  
3. **NONC/SNON = String Index 1**, nicht im Serial (Index 4).  
4. Product-String: `Apple Mobile Device (DFU Mode)`.  
5. Live Config+DFU-Functional byte-gleich dem Layout-Fragment in `descriptors_t8006.h`.
