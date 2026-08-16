# T8006_SECUREROM_DFU_SURFACE_001

**Ziel:** Von außen sichtbare SecureROM-DFU-Oberfläche des HomePod mini kartieren.  
**Gerät:** AudioAccessory5,1 · `b520ap` · Platform `t8006` · CPID `0x8006` · BDID `0x22`  
**Modus:** Nur **statische** Analyse vorhandener Logs, libirecovery/idevicerestore, BuildManifest/IPSW und bereits erfasster Descriptor-Fragmente.  
**Verboten in diesem Auftrag:** neue Transfers · Restore · fehlerhafte Images · Exploit.

Labels: **FAKT** | **STARKE INFERENZ** | **HYPOTHESE** | **UNBEKANNT**

---

## 0. Kurzfazit

SecureROM-DFU exponiert ein **USB-DFU-Gerät** `05AC:1227` mit iBoot-Serial-String (Chip/Board/ECID/Nonce/SRTG) und akzeptiert über Class-Requests **ausschließlich** eine personalisierte **iBSS**-IMG4-Payload (Chunks `0x800`). Alles danach ist iBSS/iBEC — nicht mehr SecureROM.

Referenz-Live-Eintritt Soft-DFU: **FAKT**  
`/Users/<USER>/Desktop/HomePod_DFU_Logs/20260806_181933/` (`irecovery -q` → `MODE: DFU`, `SRTG: iBoot-3988.0.0.2.12`).

Roh-USB-Descriptor-Capture dieses Soft-DFU-Laufs: **fehlt** → Descriptor-Karte = Spec + OSS-Erwartung + eingebettetes DFU-Functional-Layout (siehe §2).

---

## 1. Serial-Feldkatalog

### 1.1 Beobachtete Soft-DFU-Werte (Referenzpod)

Quelle: `HomePod_DFU_Logs/20260806_181933/irecovery_verify.txt` + `result.json` — **FAKT**

| Feld | Wert | Herkunft der Anzeige | Label |
|------|------|----------------------|-------|
| CPID | `0x8006` | USB-Serial `CPID:` | FAKT |
| CPRV | `0x11` | Serial `CPRV:` | FAKT |
| BDID | `0x22` | Serial `BDID:` | FAKT |
| ECID | `<REDACTED_DEVICE_ID>` | Serial `ECID:` | FAKT |
| CPFM | `0x03` | Serial `CPFM:` | FAKT |
| SCEP | `0x01` | Serial `SCEP:` | FAKT |
| IBFL | `0x3c` | Serial `IBFL:` | FAKT |
| SRTG | `iBoot-3988.0.0.2.12` | Serial `SRTG:[…]` | FAKT — SecureROM-Build-Tag |
| SRNM | N/A | kein `SRNM:[<REDACTED_DEVICE_ID>]` | FAKT für diesen Lauf |
| IMEI | N/A | kein `IMEI:[…]` | FAKT (kein Cellular) |
| NONC | 32-Byte-Hex (64 Nibbles) | Serial `NONC:` → AP-Nonce | FAKT |
| SNON | 20-Byte-Hex (40 Nibbles) | Serial `SNON:` → SEP-Nonce | FAKT |
| MODE | DFU | Host: `idProduct == 0x1227` | FAKT |
| PRODUCT | AudioAccessory5,1 | **Host-DB** libirecovery (`cpid+bdid`) | FAKT Tool; nicht Serial |
| MODEL | b520ap | Host-DB | FAKT Tool |
| NAME | HomePod mini | Host-DB | FAKT Tool |
| PWND | abwesend | kein `PWND:[…]` im Serial | FAKT Soft-DFU |

UDID vor Soft-DFU: `<REDACTED_DEVICE_ID>` — **FAKT** `result.json` (Mux/Lockdown, nicht DFU-Serial).

### 1.2 Parsing-Vertrag (Host)

libirecovery `irecv_load_device_info_from_iboot_string` (v1.3.1) — **FAKT** OSS:

| Tag | Format | Geparst |
|-----|--------|---------|
| `CPID:` | hex | ja |
| `CPRV:` | hex | ja |
| `CPFM:` | hex | ja |
| `SCEP:` | hex | ja |
| `BDID:` | hex | ja |
| `ECID:` | 64-bit hex | ja |
| `IBFL:` | hex | ja |
| `SRNM:[<REDACTED_DEVICE_ID>]` | bracket | optional |
| `IMEI:[…]` | bracket | optional |
| `SRTG:[…]` | bracket | optional |
| `NONC` / `SNON` | Hex nach `:` bis Space | separate Descriptor-Reads / Tag-Copy |
| `PWND:[…]` | bracket | nur Anzeige in `irecovery -q` |

iBSS-Payload-String-Template (IPSW, **nicht** SecureROM-Dump) — **FAKT** Artefakt:

```
SDOM:%02X CPID:%04X CPRV:%02X CPFM:%02X SCEP:%02X BDID:%02X ECID:%016llX IBFL:%02X
```

(`evidence/…/securerom/ibss_payload_strings.txt`)

Ob Soft-DFU-Serial exakt dieselbe Reihenfolge/`SDOM:` enthält: **UNBEKANNT** (Rohstring nicht gespeichert; nur geparste Felder).

### 1.3 Feldbedeutung (Oberfläche)

| Feld | Rolle für Host | SecureROM-Wirkung |
|------|----------------|-------------------|
| CPID/BDID/ECID | Geräte-Match, TSS | Identität |
| NONC | AP-Ticket / Image4 | Personalization |
| SNON | SEP-Ticket-Pfad (später) | in ROM-Phase oft nur exponiert |
| SRTG | ROM-Version erkennen | Diagnose |
| CPFM/SCEP/IBFL | Fuse/Flags → EPRO/ESEC-Policy | Ticket-Tags |
| PRODUCT/MODEL/NAME | **nur** Host-Lookup | ROM sendet sie nicht als solche |

Bit-genaue Semantik von `IBFL=0x3c` / `CPFM=0x03` am HomePod: **UNBEKANNT** (Werte FAKT; Bit-Lexikon plattformübergreifend HYPOTHESE).

### 1.4 IPSW-Identitätsabgleich

`Restore.plist` / DeviceMap 26.5 — **FAKT** `platform_identity.txt`:

| Key | Wert |
|-----|------|
| BoardConfig | b520ap |
| Platform | t8006 |
| BDID | 34 (`0x22`) |
| CPID | 32774 (`0x8006`) |
| SupportedProductTypeIDs/DFU | `570458118` = `0x22008006` = `(BDID<<24)\|CPID` |

---

## 2. USB-Descriptor-Karte

### 2.1 Was Soft-DFU live belegt

| Item | Wert | Label |
|------|------|-------|
| VID | `0x05AC` | FAKT (irecovery öffnet Apple-DFU) |
| PID | `0x1227` (`IRECV_K_DFU_MODE`) | FAKT MODE DFU |
| Class-Nutzung | DFU Class-Requests `bmRequestType 0x21` / `0xA1` | FAKT OSS-Pfad; Live-Bytes Soft-DFU **UNBEKANNT** |
| Roh Device/Config/DFU-Functional Capture Soft-DFU | — | **UNBEKANNT** (nicht geloggt) |

### 2.2 Erwartetes Layout (Apple DFU-Klasse)

USB-DFU 1.1 + libirecovery/usbliter8 Identify — **STARKE INFERENZ** für t8006 Soft-DFU:

| Descriptor | Erwartung |
|------------|-----------|
| Device | `idVendor=0x05AC`, `idProduct=0x1227`, `bDeviceClass` oft `0x00` (Interface-defined) |
| Configuration | 1 Interface |
| Interface | `bInterfaceClass=0xFE` (Application Specific), `bInterfaceSubClass=0x01` (DFU), `bInterfaceProtocol=0x00` (Runtime oft 1; DFU-Mode 0) |
| DFU Functional (`bDescriptorType=0x21`) | u. a. `wTransferSize` |

Eingebettetes Functional-Fragment in `descriptors_t8006.h` (usbliter8 **Overwrite-Ressource**, kein Soft-DFU-Live-Dump) — Layout-Bytes:

```
09 04 00 00 00 FE 01 00 00   # Interface DFU
07 21 01 0A 00 00 08         # DFU Functional: bmAttributes=0x01, wDetachTimeout=0x000A, wTransferSize=0x0800
```

`wTransferSize = 0x0800` deckt sich mit libirecovery DFU-`packet_size` — **FAKT** OSS / **STARKE INFERENZ** Gerätevertrag.

**Warnung:** `ov_descriptors_t8006[]` ist Exploit-Payload-Material, **kein** belegter Soft-DFU-Capture. Für die Oberflächenkarte nur das DFU-Functional-Layout nutzen.

### 2.3 EP0 / Interface Setup (Host)

libirecovery nach Open — **FAKT** OSS:

1. Set Configuration  
2. Set Interface `(0, 0)` im DFU-Mode  
3. String-Descriptor(s) für Serial / Nonce-Tags  

Bulk/Interrupt-EPs für Image-Upload im DFU-Mode: **nicht** genutzt — Upload = **Control** `0x21/1` — **FAKT** OSS.  
(Recovery `0x1281` nutzt Bulk — andere Welt.)

### 2.4 String-Descriptoren

| Index / Nutzung | Inhalt | Label |
|-----------------|--------|-------|
| `iSerialNumber` | iBoot-Feldstring (CPID/…/SRTG/…) | FAKT Soft-DFU geparst |
| Product-String | typ. „Apple Mobile Device (DFU Mode)“ | STARKE INFERENZ (iBSS-Strings nennen den Namen; Soft-DFU-Raw **UNBEKANNT**) |
| Manufacturer | Apple | STARKE INFERENZ allgemein |

---

## 3. DFU-Request / State-Matrix

USB-DFU 1.1 State-Nummern (Referenz) — **FAKT** Spec; Apple-Nutzung — **FAKT** libirecovery:

| bState | Name | Host-Erwartung |
|--------|------|----------------|
| 2 | dfuIDLE | vor Upload (`GETSTATE`) |
| 5 | dfuDNLOAD-IDLE | nach jedem DNLOAD-Chunk (`GETSTATUS` → `buffer[4]`) |
| 8 | dfuMANIFEST-WAIT-RESET | unerwartet → ABORT (nicht iOS2) |
| 10 | dfuERROR | → CLRSTATUS |

### 3.1 Class-Requests (Host → Device)

`bmRequestType = 0x21` (OUT) / `0xA1` (IN), Interface 0 — **FAKT** libirecovery:

| bRequest | Name | Richtung | Rolle im ROM-Pfad |
|----------|------|----------|-------------------|
| 1 | DFU_DNLOAD | OUT | Chunk `wValue=index`, Länge ≤ `0x800`; letztes Paket ggf. + CRC-Trailer |
| 1, wLength=0 | DNLOAD Finish / ZLP | OUT | `IRECV_SEND_OPT_DFU_NOTIFY_FINISH` |
| 3 | DFU_GETSTATUS | IN | 6 Bytes; Host liest **bState** = Byte `[4]` |
| 4 | DFU_CLRSTATUS | OUT | nach dfuERROR |
| 5 | DFU_GETSTATE | IN | 1 Byte State vor Upload |
| 6 | DFU_ABORT | OUT | unerwarteter State |
| 2 | DFU_UPLOAD | IN | libirecovery `recv_buffer` kann Control `0xA1/2` nutzen — **ob SecureROM t8006 Upload erlaubt: UNBEKANNT** (offizieller Restore braucht es nicht) |
| 0 | DFU_DETACH | — | Runtime-Pfad; SecureROM-DFU typ. irrelevant — **STARKE INFERENZ** |

### 3.2 Upload-Sequenz (OSS-Vertrag)

```
GETSTATE (0xA1,5) → expect 2 (dfuIDLE)
loop i = 0 .. packets-1:
  DNLOAD (0x21,1, wValue=i)  length ≤ 0x800
    [letztes Paket: optional Apple CRC-Trailer 16 B]
  GETSTATUS → bState == 5  (Retry bis 20×)
NOTIFY_FINISH: DNLOAD wValue=packets, wLength=0
GETSTATUS × 2
optional FORCE_ZLP
USB reset (irecv_reset)
```

**FAKT** `irecv_send_buffer` (libirecovery 1.3.1).  
CRC-Trailer-Magic: `dfu_xbuf` enthält `… AC 05 … 'U','F','D', …` — **FAKT** OSS; Gerät akzeptiert das bei Standard-Upload — **STARKE INFERENZ**.

### 3.3 Was SecureROM laut Vertrag liefert

| Aktion | Ergebnis | Label |
|--------|----------|-------|
| Enum + Serial | <REDACTED_DEVICE_ID>ät + Nonces | FAKT Soft-DFU |
| DNLOAD personalisiertes iBSS-IMG4 + Finish | Verify → Jump iBSS | STARKE INFERENZ (idevicerestore; Live-Wire mini fehlt) |
| DNLOAD ohne/ungültiges Ticket | Reject / Error / bleiben in DFU | STARKE INFERENZ Policy; Live-Negativ **nicht** getestet (Auftrag verbietet Fehl-Images) |
| Shell-Commands (`irecv_send_command`) | **Recovery**, nicht SecureROM-DFU | FAKT OSS (`recovery_mode`-Zweig) |

---

## 4. ROM-vs-iBSS-Grenzkriterien

### 4.1 Noch SecureROM

| Kriterium | Beleg |
|-----------|--------|
| `idProduct == 0x1227` | Soft-DFU MODE DFU |
| `SRTG:` gesetzt (z. B. `iBoot-3988.0.0.2.12`) | Soft-DFU — typisch ROM-Tag |
| Kein `PWND:[…]` | Soft-DFU |
| Keine Recovery-Shell | DFU hat keine `irecv_send_command`-Oberfläche |
| Einzige erwartete Image-Komponente: **iBSS** | BuildManifest `Firmware/dfu/iBSS.b520…`, `Personalize: True` |

### 4.2 Image4 / Ticket-Grenze (ROM akzeptiert nur)

| Regel | Inhalt | Label |
|-------|--------|-------|
| Komponente | IM4P type `ibss` + ApImg4Ticket | FAKT Manifest + idevicerestore |
| Personalize | vor Wire; TSS mit NONC/ECID/Chip/Board | FAKT OSS |
| `ApInRomDFU` | RestoreRequestRules setzen bei Rom-DFU + Demote u. a. `EPRO: False` | FAKT `iBSS_RestoreRequestRules.txt` |
| Roh-IM4P ohne Ticket | Production-Ablehnung erwartet | STARKE INFERENZ |
| Andere Komponenten (iBEC, LLB, …) **direkt** an ROM | nicht der offizielle Vertrag | STARKE INFERENZ |

iBSS IPSW 26.5: `Firmware/dfu/iBSS.b520.RELEASE.im4p`, ~1 114 340 B, IM4P `ibss`, Tag `iBoot-13822.120.5` — **FAKT** `candidate_scan.txt`.  
Das ist **Payload-Version**, nicht SecureROM-`SRTG`.

### 4.3 Nach Accept — iBSS-Welt

| Signal | Bedeutung | Label |
|--------|-----------|-------|
| USB Disconnect nach Finish | idevicerestore erwartet Disconnect | FAKT OSS |
| Reconnect oft noch DFU-PID oder Recovery | „noch DFU unter iBSS“ bis iBEC | STARKE INFERENZ OSS; Live-PID mini **UNBEKANNT** |
| Neuer/ändernder Nonce möglich | Re-TSS vor iBEC | FAKT idevicerestore-Pfad |
| iBEC-Send | zweite Stufe; oft weiter DFU-Protokoll bis Jump Recovery `0x1281` | STARKE INFERENZ |
| `Apple Mobile Device (DFU Mode)` String in **iBSS**-Payload | iBSS kann DFU-Protokoll fortsetzen | FAKT Strings — **setzt ROM-Entry nicht** |

### 4.4 Abgrenzung anderer PIDs (nicht diese Oberfläche)

| PID | Modus | ≠ SecureROM-DFU |
|-----|-------|-----------------|
| `0x12B0` | BootedOS | FAKT |
| `0x1281` | Recovery / iBEC-Shell | FAKT |
| `0x12AC` | RestoreOS | FAKT |
| `0xF014` | PortDFU (Ace/Host) | FAKT ≠ AP-ROM |
| `0x7700` | UVDM/PD-Identität | andere Schicht |

---

## 5. Erwartete Live-Trace-Punkte (für späteren Capture)

Nur Beobachtungspunkte — **kein** Auftrag, sie jetzt zu senden.

| # | Zeitpunkt | Was am Bus sichtbar sein sollte | Zweck |
|---|-----------|----------------------------------|-------|
| T0 | Soft-DFU VDM ACK + ~2 s | Disconnect BootedOS `0x12B0` | Übergang |
| T1 | Reenum | Device `05AC:1227` | ROM da |
| T2 | GET_DESCRIPTOR Device/Config/String | Rohbytes Descriptoren + Serial | Lücke §2 schließen |
| T3 | GETSTATE / GETSTATUS idle | bState=2 | Baseline |
| T4 | erster DNLOAD iBSS (Index 0) | Control OUT 0x800 | Upload-Start |
| T5 | DNLOAD Mitte | Index n, GETSTATUS bState=5 | Steady state |
| T6 | letztes DNLOAD (+ CRC-Trailer?) | Finish-Vorbereitung | Trailer verifizieren |
| T7 | DNLOAD wLength=0 (NOTIFY_FINISH) | Manifest | Abschluss |
| T8 | GETSTATUS ×2 + USB reset | Host-seitig | |
| T9 | Disconnect | ROM→iBSS Jump | Grenzkriterium |
| T10 | Reenum | PID/Serial/SRTG vs. vor T4 | ROM vs. iBSS |

Ohne T4–T9 bleibt die Oberflächenkarte Enum-only (bereits Soft-DFU **FAKT**).

---

## 6. Sichere Capture-Strategie DFU→iBSS

Ziel: Wire-Wahrheit ohne Fehl-Images, ohne Exploit, ohne unkontrollierten Brick-Pfad.

### 6.1 Stufe A — Enum-only (empfohlen zuerst)

1. Referenzpod erneut Soft-DFU (`macvdmtool dfu`) — nur bekannter Pfad.  
2. **Nur lesen:** `irecovery -q`, `system_profiler SPUSBDataType` / IOUSB Descriptor-Dump, optional USB-Paketcapture (Wireshark/USBPcap/macOS USB Trace) **ohne** DNLOAD.  
3. Roh-Serial-String + Device/Config/DFU-Functional speichern.  
4. Pod danach normal booten lassen (Kabel ziehen / Zeit / bekannter Reboot) — **kein** Image.

Erfüllt: Descriptor-Lücke schließen. Verletzt Auftrag nicht.

### 6.2 Stufe B — Offizieller iBSS-Upload (nur mit Freigabe)

Nur wenn explizit freigegeben und Restore beabsichtigt:

1. Capture ab T1 aktiv.  
2. Host = Apple Configurator / `idevicerestore` mit **passender** IPSW-BuildIdentity.  
3. TSS + personalisiertes iBSS — **kein** handgeschneidertes/fehlerhaftes Image.  
4. Capture bis T10; danach Restore zu Ende oder Abbruch nur über dokumentierte Host-Tools.  
5. Kein usbliter8, kein limera1n, kein Klartext-iBoot.

### 6.3 Explizit nicht

| Aktion | Grund |
|--------|-------|
| Zufällige/truncated/unpersonalisierte DNLOADs | Fehl-Image-Verbot; unklare Error-Zustände |
| Exploit-/Overwrite-Transfers | außerhalb Auftrag |
| PortDFU/`0xF014`-Verwechslung | andere Silicon-Oberfläche |
| DFU am Forschungs-Pod ohne USB2-Enum | erst Transport-Gate klären |

### 6.4 Artefakt-Schema (wenn Capture kommt)

```
artifacts/t8006_securerom_dfu_surface_001/
  enum/
    irecovery_q.txt
    serial_raw.txt
    device_descriptor.bin
    config_descriptor.bin
  wire/   # nur Stufe B
    capture.pcapng
    timeline.md
```

---

## 7. Offene Fragen (UNBEKANNT)

1. Roh-USB Device/Config/DFU-Functional-Bytes des Soft-DFU-Referenzpods.  
2. Exakter Serial-Rohstring (Reihenfolge, `SDOM:`, Spacing) Soft-DFU.  
3. Ob `wTransferSize` live wirklich `0x0800` (nur OSS + Exploit-Fragment).  
4. Ob SecureROM `DFU_UPLOAD` beantwortet.  
5. GETSTATUS-Vollbytes (`bStatus`, `bwPollTimeout`) am mini — Host nutzt nur `bState`.  
6. PID/Serial/SRTG **sofort nach** erfolgreichem iBSS-Accept (vor iBEC).  
7. Ob CRC-Trailer am t8006-ROM zwingend ist.  
8. Bit-Semantik `IBFL=0x3c` / `CPFM=0x03` spezifisch AudioAccessory5,1.  
9. Ob Soft-DFU-Hold PD aktiv hält (Asahi Mac: ja) — HomePod nicht gemessen.  
10. Forschungs-Pod (`…<DEVICE_ID_FRAGMENT_REDACTED>…`): warum früher ACK ohne `0x1227` — Transport-Gate vs. ROM.

---

## 8. Quellenverzeichnis

| Quelle | Nutzung |
|--------|---------|
| `HomePod_DFU_Logs/20260806_181933/*` | Soft-DFU Serial / Erfolg |
| libirecovery 1.3.1 (`libirecovery.c`, `libirecovery.h`, `irecovery` tool) | DFU-Requests, States, Parsing |
| idevicerestore `src/dfu.c` | iBSS personalize + send + Disconnect-Erwartung |
| IPSW 26.5 BuildManifest / Restore.plist / iBSS IM4P | ApInRomDFU, Pfade, Größen |
| `docs/APPLE_DFU_IBSS_RESTORE_PATH_001.md` | Restore-Kette Kontext |
| `evidence/…/securerom/*` | Entry-Synthese, iBSS-Strings, Rules |
| `artifacts/usbliter8_research_001/…/descriptors_t8006.h` | DFU-Functional-Layout-Fragment (nicht Live) |

---

## 9. Abgrenzung Ace

Ace/`0x0106` erzeugt den DFU-Hold+Reset — **Eingang** zur Oberfläche.  
Diese Karte beginnt bei USB-`0x1227` und endet am Jump nach iBSS. Ace-VDM ist hier absichtlich nicht Gegenstand.
