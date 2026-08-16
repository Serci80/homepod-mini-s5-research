# Decoded USB descriptors — T8006_SECUREROM_DESCRIPTOR_CAPTURE_001

**Gerät:** AudioAccessory5,1 / b520ap / CPID `0x8006` / ECID `<REDACTED_DEVICE_ID>`  
**Zustand:** SecureROM-DFU (`MODE: DFU`, `SRTG: iBoot-3988.0.0.2.12`)  
**Methode:** ausschließlich Standard-`GET_DESCRIPTOR` (libusb Control IN) — kein SET_INTERFACE, kein DNLOAD, keine DFU-Class-Requests  
**Capture:** 2026-08-07 ≈15:01 UTC · Soft-DFU-Log `HomePod_DFU_Logs/20260807_170022`  
**Nach Capture:** `irecovery -q` weiterhin `MODE: DFU` — **FAKT**

Labels: **FAKT** | **STARKE INFERENZ** | **UNBEKANNT**

---

## 1. Device descriptor — **FAKT**

```
12 01 00 02 00 00 00 40 ac 05 27 12 00 00 02 03 04 01
```

| Feld | Wert | Label |
|------|------|-------|
| bcdUSB | `0x0200` (USB 2.0) | FAKT |
| bDeviceClass/Sub/Protocol | `0x00` / `0x00` / `0x00` (Interface-defined) | FAKT |
| bMaxPacketSize0 | **64** | FAKT |
| idVendor | `0x05AC` | FAKT |
| idProduct | `0x1227` | FAKT |
| bcdDevice | `0x0000` | FAKT |
| iManufacturer | 2 | FAKT |
| iProduct | 3 | FAKT |
| iSerialNumber | 4 | FAKT |
| bNumConfigurations | 1 | FAKT |

---

## 2. Configuration + Interface + DFU Functional — **FAKT**

```
09 02 19 00 01 01 05 80 fa
09 04 00 00 00 fe 01 00 00
07 21 01 0a 00 00 08
```

| Feld | Wert | Label |
|------|------|-------|
| wTotalLength | 25 (`0x0019`) | FAKT |
| bNumInterfaces | 1 | FAKT |
| bConfigurationValue | 1 | FAKT |
| iConfiguration | 5 | FAKT |
| bmAttributes | `0x80` (Bus-powered, no Remote Wakeup) | FAKT |
| bMaxPower | 250 → **500 mA** | FAKT |
| bInterfaceClass | `0xFE` (Application Specific) | FAKT |
| bInterfaceSubClass | `0x01` (Device Firmware Upgrade) | FAKT |
| bInterfaceProtocol | `0x00` (DFU mode, not runtime) | FAKT |
| bNumEndpoints | **0** (nur EP0) | FAKT |
| DFU bmAttributes | `0x01` (bit0: can download) | FAKT |
| wDetachTimeOut | 10 ms | FAKT |
| wTransferSize | **2048 (`0x0800`)** | FAKT |
| bcdDFUVersion | **fehlt** (Descriptor nur 7 Bytes) | FAKT |

---

## 3. String-Deskriptoren — **FAKT**

| Index | Rolle | ASCII |
|-------|-------|-------|
| 0 | LangIDs | `0x0409` (en-US) |
| **1** | Nonces (nicht iSerial!) | ` NONC:<REDACTED> SNON:<REDACTED>` (führendes Space) |
| 2 | iManufacturer | `Apple Inc.` |
| 3 | iProduct | `Apple Mobile Device (DFU Mode)` |
| 4 | iSerialNumber | `CPID:8006 CPRV:11 CPFM:03 SCEP:01 BDID:22 ECID:<REDACTED_DEVICE_ID> IBFL:3C SRTG:[iBoot-3988.0.0.2.12]` |
| 5 | iConfiguration | `Apple Mobile Device (DFU Mode)` (identisch Product) |

### Serial (Index 4) — Rohfelder

Kein `SDOM:`, kein `NONC`/`SNON`, kein `PWND` im Serial-String.

### Nonce-String (Index 1)

libirecovery liest NONC/SNON separat von diesem String — **FAKT** Capture + OSS-Verhalten bestätigt.

---

## 4. Vergleich mit libirecovery- / Surface-001-Annahmen

| Annahme | Erwartung vorher | Live Soft-DFU t8006 | Label |
|---------|------------------|---------------------|-------|
| VID/PID `05AC:1227` | ja | ja | **FAKT** Match |
| DFU Interface `FE/01/00` | ja | ja | **FAKT** Match |
| `wTransferSize == 0x800` | ja (packet_size) | ja `2048` | **FAKT** Match |
| EP0 MaxPacket 64 | üblich | 64 | **FAKT** Match |
| 0 Bulk/Interrupt EPs in DFU | Control-only Upload | `bNumEndpoints=0` | **FAKT** Match |
| Product-String „…(DFU Mode)“ | STARKE INFERENZ | exakt so | **FAKT** bestätigt |
| Serial enthält CPID…SRTG | ja | ja, ohne NONC | **FAKT** |
| NONC/SNON im Serial | oft vermutet zusammen | **separater String Index 1** | **FAKT** (Annahme korrigiert) |
| `SDOM:` im Serial | <REDACTED_DEVICE_ID> | **nicht** im ROM-Serial | **FAKT** Abwesenheit |
| DFU Functional 9 Bytes inkl. bcdDFUVersion | Spec optional | nur **7** Bytes | **FAKT** |
| usbliter8 `descriptors_t8006.h` Fragment `07 21 01 0a 00 00 08` | Exploit-Ressource | **byte-identisch** zum Live-Functional | **FAKT** Layout-Match (Herkunft der Ressource bleibt Exploit-Artefakt) |
| Config `09 02 19 00 01 01 05 80 fa` + Interface | vermutet | **byte-identisch** Live | **FAKT** |

---

## 5. Dateien

| Datei | Inhalt |
|-------|--------|
| `raw_descriptors.bin` | Konkatenation aller erfassten Deskriptoren (625 B) |
| `device_descriptor.bin` | 18 B |
| `config_descriptor_0.bin` | 25 B |
| `string_*.bin/txt` | Manufacturer / Product / Serial |
| `string_index_1.bin/txt` | NONC + SNON |
| `string_index_5.bin/txt` | iConfiguration |
| `descriptors_hex.md` | Hex-Dumps |
| `irecovery_q_at_capture.txt` | geparste Felder vor Capture |
| `capture_meta.txt` | Policy-Nachweis (`set_interface=NO`, …) |

---

## 6. Offene Punkte

| Thema | Status |
|-------|--------|
| Ob String-Index 1 bei jedem Soft-DFU-Reset neu ist | NONC wechselt vs. 2026-08-06 — **FAKT** anderer Nonce; Persistenz **UNBEKANNT** unnötig |
| Weitere String-Indizes >5 | nicht abgefragt; Device listet 2–5 — **STARKE INFERENZ** vollständig |
| GETSTATUS / DNLOAD | absichtlich nicht — Auftrag |
