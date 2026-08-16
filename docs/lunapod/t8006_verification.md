# T8006-Pfad — Verifikation

**Datum:** 2026-07-10  
**Gerät:** HomePod mini (`ncm-1`), gepairt USB/NCM

---

## Live-Abgleich (belegt)

| Feld | remotectl `ncm-1` | irecovery `-a` | Konsistent |
|------|-------------------|----------------|------------|
| HardwarePlatform | `t8006` | — | — |
| ProductType | `AudioAccessory5,1` | `AudioAccessory5,1` | ja |
| BoardId | `34` (`0x22`) | `0x22` (`b520ap`) | ja |
| ChipID | `32774` (`0x8006`) | `0x8006` | ja |
| Modellname (irecovery) | — | `HomePod mini` | — |

## USB Normalmodus (belegt, frühere Logs)

| Feld | Wert |
|------|------|
| VID:PID | `0x05AC:0x12B0` |
| Interfaces | Mux (usbmuxd) + NCM |
| DFU-Interface | **nicht** sichtbar |

## usbliter8-Relevanz

| Aspekt | Status |
|--------|--------|
| CPID `0x8006` in irecovery-DB | **ja** |
| usbliter8 Public-SoC-Liste | A12, A13, S4, S5 — **t8006 nicht genannt** |
| Gleiche CPID wie Watch4 (`0x8006`) | ja (irecovery-DB) — **kein Beleg für gleichen USB-BootROM-Pfad** |

**Schluss:** SoC-Identität `t8006`/`0x8006`/`b520ap` ist am gepairten Gerät verifiziert. Exploit-Kompatibilität mit usbliter8 bleibt **unbelegt**.
