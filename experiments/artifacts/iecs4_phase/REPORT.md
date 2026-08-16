# IECS / Protocol-ID-4 Phase — 2026-08-02

**Scope:** Statische Vertiefung `AppleUVDMDriver` + HomePod-KC-Strings.  
**Artefakte:** `artifacts/iecs4_phase/`

## Kurzfazit

Protocol ID **4** = Name „IECS Protocol“ ist **Metadaten** für Registry/Matching.  
`AppleUVDMEndpoint::{read,write}Access` **verzweigt nicht** nach Protocol ID — derselbe Ace-/PD-Pfad für alle EPs.  
Wire-Header (Ace `readAccess`) ist **BELEGT** (Magic + packed control). Payload-Semantik HomePod weiter **offen**.

## 1. Protocol-Namen-Tabelle (BELEGT)

`AppleUVDMEndpoint::getProtocolType(unsigned int)` @ `0xfffffe000a84d4e4`:

```
cmp w1, #6
b.hi → "Reserved", force ID=7
else → jumptable[ID] → OSString; store ID at this+0xa4
```

| ID | Name |
|----|------|
| 0 | EP Unused |
| 1 | Discovery |
| 2 | Charger FW Update Protocol |
| 3 | Charger Telemetry Update |
| 4 | **IECS Protocol** |
| 5 | Diagnostic Tester |
| 6 | Charger Authentication |
| ≥7 | Reserved (als 7) |

Live HomePod DataEP1: Type=`IECS Protocol`, ID=`4`, EP Length=`76` — **BELEGT**.

Separat: `getAppleVDOType(u8)` kennt Typen **0–8**, sonst `"Unknown"` — andere Tabelle als Protocol ID.

## 2. Endpoint-Layout (BELEGT aus Disasm)

| Offset | Nutzung |
|--------|---------|
| `+0xa0` | EP-Nummer (`ldrb` → Ace `remoteEP`/`local` Arg) |
| `+0xa4` | Protocol ID (von `getProtocolType`) |
| `+0xa8` | Interface-Ptr (Ace/PD) für Access/Stream |
| `+0xb8` | Logging/Name-Objekt |

`initWithEPNumber`: speichert EP-Nummer bei `+0xa0`.  
`setAvailableEPs` → `initWithEPNumber` pro verfügbarem EP.

## 3. Access-Pfad ohne Protocol-Branch (BELEGT)

`Endpoint::readAccess` / `writeAccess`:

1. optional IOLog (`readLen`/`writeLen`, `offset`)
2. `iface = [this+0xa8]`, `ep = [this+0xa0]`
3. vtable Ace `readAccess` @ vtable+`0x908` / `writeAccess` @ +`0x918`
4. bei Fail: log `failCode`

**Kein** `cmp` auf Protocol ID / IECS in diesen Funktionen.

## 4. Ace Wire-Header (BELEGT, `AppleUVDMAceInterface::readAccess`)

Log-Felder: `localEP`, `remoteEP`, `outBufLen`, `offset`.

Header-Aufbau (Little-Endian, 4+ Bytes auf Stack):

| Bytes | Inhalt |
|-------|--------|
| Magic word | `0x43465561` → ASCII **`aUFC`** |
| +0..1 | `offset` als u16 LE |
| +2 | `(localEP << 5) \| (remoteEP << 2) \| 1` |
| +3 | Länge abhängig von Target-Typ `[this+0xc]`: |
| | Typ 1: `outBufLen & 0x1f` |
| | Typ 2: `0x40 \| (outBufLen & 0x1f)` |
| | Typ 3: `0x80 \| (outBufLen & 0x1f)` |
| | sonst: `"Unsupported target"` → `0xe00002c7`-ähnlich |

Danach Lock + weitere PD/HPM-Übergabe (nicht vollständig entpackt).

## 5. Lightning vs HomePod

| | HomePod DataEP1 | LightningAdapter Match | Adapter DataEPs live |
|--|-----------------|------------------------|----------------------|
| Protocol ID | **4** (IECS) | PropertyMatch **9** | **keine** Protocol-Props |
| EP Length | 76 | — | absent |
| Kernel-Client | keiner matched | kext will ID **9** | nicht attached |

ID **9** liegt **außerhalb** `getProtocolType`-Namen 0–6 → für benannte Typen irrelevant; Matching nutzt Roh-Property.

## 6. HomePod-Kernelcache

Dieselbe UVDM-Klassen-/String-Familie wie Mac (`AppleUVDMUserClient`, Protocol-Tabelle, Entitlement-String).  
Zusätzlich lokales HPM-IECS: `kIECSRegisterData1` / `kIECSRegisterCommand` (u. a. `challengeCrypto`), `read/writeIECSReg` max **64**.

**STARKE INFERENZ:** „IECS“ = Register-/Command-Konzept; UVDM-EP Typ 4 exponiert einen *verwandten* Kanal remote — **kein** Beleg, dass UVDM-Access == `hpmIECSRead` Bit-identisch.

## 7. DFU

Weiterhin **kein** Beleg, dass Protocol-4/IECS-over-UVDM SecureROM/DFU steuert.  
HPM „forced DFU“/ADFU = Host-Controller-Firmware, separat.

## 8. Was als Nächstes Sinn macht

1. Ace `readAccess` nach Header bis PD-Message weiterdisassemblieren (VDO/chunking).  
2. `getAppleVDOs` Byte-Layout (woher ID 4 / EP Length 76).  
3. Ohne UserClient: nur statisch / Registry — Live-Payloads weiter blockiert.
