# Ace2-Schema-Vergleich (t8012 öffentlich vs. HomePod-IPSW)

## t8012 Ace2 (FAKT öffentlich)

- Chip CD3217, Cortex-M0, ROM + Patch  
- Identstring-Muster `CD3217 … ZACE2-…`  
- Handler `AppleVDM_0x10/0x11/0x12` in FW  
- Host-I²C FourCCs inkl. `VDMs`, Unlock, etc.

## HomePod IPSW / DT / KC

| Merkmal | HomePod-Befund | Match? | Label |
|---------|----------------|--------|-------|
| CD3217 | DT+KC `usbc,cd3217` | ja (Familie) | FAKT |
| ZACE-Identstring in IPSW | nicht gefunden | n/a | FAKT Negativ |
| AppleVDM 0x10-Tabelle in IPSW-Blob | nicht gefunden | — | FAKT Negativ |
| SSPS Power-State | KC `SSPS` / AppleUSBCController | Host-seitig Ace-ähnlich | FAKT AP-Treiber |
| aUFC/sUFC/mUFC/pUFC | KC | UVDM-Access FourCCs | FAKT |
| Gaid/VDMs/DBMa/LOCK in KC | nicht als klare FourCC-Literale (außer SSPS/aUFC-Familie) | teilweise | FAKT/teilweise |
| Ace3 UARP / USBPortController | fehlt in IPSW | gegen Ace3-IPSW-Pfad | FAKT |
| Vollständiger Dispatcher-Vergleich | **unmöglich ohne FW-Image** | — | FAKT |

## Schluss

Belastbare Zuordnung: **Hardware/compatible = Ace2 (CD3217)**.  
**Firmware-Strukturvergleich mit t8012-Dump:** Evidenz endet — kein Blob.
