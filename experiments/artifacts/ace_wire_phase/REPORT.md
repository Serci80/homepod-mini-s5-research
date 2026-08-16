# Ace Wire Phase — UVDM Access → HPM 4CC

**Datum:** 2026-08-02  
**Artefakte:** `artifacts/ace_wire_phase/`

## Kurzfazit

Userspace/`Endpoint` Access landet in **`AppleUVDMAceInterface::execute4cc`** → **`AppleHPM::atomic4CC`**, mit FourCC **`aUFC`** (Access) bzw. **`sUFC`** (Stream). Das ist der belegte Host-Wire-Pfad über den USB-C/HPM-Controller — nicht IECS-Register-API direkt.

## Callchain (BELEGT)

```
AppleUVDMUserClient::readAccess/writeAccess
  → AppleUVDMEndpoint::readAccess/writeAccess   (EP# @ +0xa0, iface @ +0xa8)
    → AppleUVDMAceInterface::readAccess/writeAccess
      → pack header (Magic + offset + EP-Feld + len)
      → Ace vtable +0x1a8 = execute4cc(...)
        → [Ace+0x18] AppleHPMARM* → AppleHPM::atomic4CC / execute4Cc
```

Lock: `Ace+0x10` (`IORecursiveLockHaveLock`); bei Fehlschlag erst Lock-Methode vtable `+0x198`, dann erneut `+0x1a8`; Unlock `+0x1a0`.  
Log bei Fail: `"atomic4cc failed or couldn't lock"`.

## FourCC-Tabelle (BELEGT HPM + Ace)

| FourCC | LE u32 | Ace-Methode | Rolle |
|--------|--------|-------------|-------|
| **aUFC** | `0x43465561` | `readAccess` / `writeAccess` / `resetAccess` | Access-Kanal |
| **sUFC** | `0x43465573` | `readStream` / `writeStream` | Stream-Kanal |
| **mUFC** | `0x4346556d` | `setUVDMMode` | UVDM-Mode |
| **pUFC** | (String in HPM) | (HPM `atomic4CC` Switch) | weitere Op — Ace-Caller hier nicht vertieft |

`AppleHPM::atomic4CC` vergleicht per `strncmp` gegen `"aUFC"|"sUFC"|"mUFC"|"pUFC"`.

## Access-Header (BELEGT, erneut + Response)

**Request (`extData`, 4 Bytes LE):**

| Off | Feld |
|-----|------|
| 0–3 | Magic `aUFC` |
| ( gepackt in Bytes nach Magic auf Stack `sp+0x48` ) | |
| 0–1 | `offset` u16 LE |
| 2 | `(localEP<<5) \| (remoteEP<<2) \| 1` |
| 3 | Länge: Typ1 `len&0x1f`; Typ2 `0x40\|…`; Typ3 `0x80\|…` (`Ace+0xc` = SOP-Target) |

**Response (aus `outExtData`, BELEGT Parsing):**

| Quelle | Bedeutung |
|--------|-----------|
| `ldrsb` Byte @ `outExtData+2` | Status; Bit31 gesetzt → Fehler `0xe00002bc` |
| Bits `[2:6]` dieses Bytes | → optional `failCode`-Out |
| Byte @ `outExtData+3` `& 0x1f` | `returnLen` |

## TransportParameters (BELEGT Ace)

`getTransportParameters` schreibt fest:

| Off | Wert | Deutung (STARKE INFERENZ) |
|-----|------|---------------------------|
| 0–1 | `0x0040` | max Message length 64 |
| 2 | `0x10` | (Param) |
| 3 | `0x14` | (Param) |

Stream-Pfad loggt bei `len > 0x40`: *"Message length exceeds maximum… See getTransportParameters."*

## getAppleVDOs (BELEGT Teil)

1. `IOMallocData(0x40)`  
2. Call `[Ace+0x18]` vtable **`+0xa18`** mit `w1=0x4b`, Buffer, Len `0x40` (HPM-Register-/Cmd-Read)  
3. `"Number of VDOs"` aus Buffer-Byte  
4. `"EP Length"` = u16 aus Bytes `@+4` und `@+5`  
5. Typ-Byte → `getAppleVDOType` (0–8, sonst `"Unknown"`)  
6. Log: *Found AppleVDO of type %s and of length %u at offset %u*

Protocol-ID-Property-Set auf Endpoint: in diesem Schnitt **nicht** vollständig bis `setProperty("Protocol ID")` verfolgt (separat `getProtocolType` + Enum-Pfad).

## Ace-Objektlayout (BELEGT `createWithSOPTarget`)

| Off | Inhalt |
|-----|--------|
| `+0xc` | SOP-Target-Typ (1/2/3 für Len-Encoding) |
| `+0x10` | Recursive Lock |
| `+0x18` | `AppleHPMARM*` |

## Abgrenzung IECS

| Kanal | API | Max |
|-------|-----|-----|
| UVDM Access/Stream | HPM **4CC** `aUFC`/`sUFC` | ≈64 (`0x40`) |
| Lokales HPM-IECS | `readIECSReg` / `writeIECSReg` | 64 |

Gleicher Längenballpark, **andere** Einstiege. Protocol ID 4 („IECS Protocol“) bleibt Endpoint-Metadaten; der Wire-Op heißt trotzdem **aUFC**.

## DFU

Kein Hinweis, dass `aUFC`/`sUFC` SecureROM-DFU triggern. HPM „forced DFU“/ADFU bleibt Controller-Firmware-Pfad.

## Nächste sinnvolle Schritte

1. `execute4Cc` Payload-Format Richtung PD-SOP (nach 4CC-Match).  
2. Endpoint-Enum: wo `Protocol ID=4` aus VDO-Bytes gesetzt wird.  
3. `pUFC`-Caller im Ace/Driver finden.
