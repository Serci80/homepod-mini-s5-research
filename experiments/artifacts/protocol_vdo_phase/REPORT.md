# Protocol-VDO / Enum / execute4Cc — 2026-08-02

**Artefakte:** `artifacts/protocol_vdo_phase/`

## Kurzfazit

Das „Protocol-VDO“ ist **kein** separater HPM-Cmd-`0x4b`-Kanal. Nach `isDataEPValid` liest `setProperties` die Protocol-ID als **erste 4 Bytes eines Access-Reads** (`aUFC`, Len=4, Offset=0) über `AppleUVDMEndpoint::readAccess` → Ace/`aUFC`/`atomic4CC`.

## 1. Endpoint-Objekt (BELEGT `initWithSelf`)

| Off | Inhalt |
|-----|--------|
| `+0x90` | Provider / Self-Service |
| `+0x98` | Property-Dictionary |
| `+0xa0` | EP-Nummer |
| `+0xa4` | Protocol ID (nach `getProtocolType`) |
| `+0xa8` | `AppleUVDMAceInterface*` |
| `+0xb0` | initial **Kopie von `+0xa8`** (Ace) |
| `+0xb8` | Name/Log-Objekt |

## 2. `setProperties` — Protocol-ID-Pfad (BELEGT)

1. `IOUserClientClass` = `AppleUVDMUserClient`
2. Plug-in UUID / `IOCFPlugInTypes`
3. `SOPType`
4. **`Ace::isDataEPValid`** via `[EP+0xb0]` Ace-vtable **`+0x180`** (Retry≤3, `IOSleep(5)`)
5. Wenn valid bit0:
   - Call **`AppleUVDMEndpoint::readAccess`** — Endpoint-vtable **`+0x880`** (PAC-Disc `0xbf22`, Symbol `fffffe000a84d830`)
   - Args: `buf` 4 Bytes, `len=4`, `offset=0`, `failCode*`
6. `protocolId = *(u32*)buf` → `getProtocolType` → Props **Protocol Type** / **Protocol ID**
7. Fail: `ProtocolVDO is 0!` / `Can't get protocol ID`

**Format:** 4-Byte little-endian Integer (HomePod live: **4** = IECS).

### Korrektur früherer Notation

Früher als „Ace/Interface-vtable `+0x880`“ notiert — **korrekt:** Endpoint-vtable `+0x880` = `Endpoint::readAccess`. Ace::`readAccess` sitzt bei Ace-vtable **`+0x140`** (Disc `0xdf8f`).

## 3. Read-Kette (BELEGT)

```
Endpoint::readAccess
  → [EP+0xa8] Ace, vtable-Slot +0x908 (Caller-Disc 0x2681), Args wie Ace::readAccess
     (w1=0 local, w2=epNum, buf, len, …, offset, failCode)

IOPortTransportProtocolAppleUVDM::readAccess  (@ +0x100 Ace*)
  → Ace vtable +0x140 = Ace::readAccess (Disc 0xdf8f), max len 0x14

Ace::readAccess
  → FourCC Imm 0x43465561 = "aUFC"
  → Header (Offset LE, EP-Flags), max payload abhängig Target (u.a. 0x40)
  → Ace::execute4cc → AppleHPM::atomic4CC
```

`readAccessForStart` (Protocol): Retry-Schleife, ruft **Protocol-vtable `+0x908`** (= `Protocol::readAccess`-Familie, Disc `0x2681`) auf — Enum vor UserClient.

## 4. `Ace::isDataEPValid` (BELEGT)

- Alloc `0x40`
- HPM-Read `[Ace+0x18]`: Cmd **`0x4b`** oder **`0x4c`** (abhängig Ace-State `@+0xc`)
- Bit-Tests auf Buffer-Bytes → `valid`
- **Separater** Kanal zu Identity-VDOs / Enum-Valid — nicht die Protocol-ID selbst

## 5. `AppleHPMInterface::execute4Cc` (BELEGT Start)

- Log `4cc = %s`
- **`width` ∈ {8,16}**, sonst `0xe00002bc`
- FourCC-Bytes Byte-Swap, dann Delegation an Device/`atomic4CC`-Pfad
- Ende der Funktion nach Transfer-Call (`retab`) — kein `setPinConfiguration`

## 6. `AppleHPM::atomic4CC` (BELEGT Kern)

| width-Arg | Payload-Len | Side-Param (`w10`) | Cmd-Byte (`sp+0x68`) |
|-----------|-------------|--------------------|-------------------------|
| 1 | 8 | `0x13` | `0x63` |
| 2 | 16 (`0x10`) | `0x12` | `0x67` |

- Gate, dann `strncmp` FourCC: **`aUFC` | `sUFC` | `mUFC` | `pUFC`**
- Bei Match: Lock-Pfad (vtable `+0x9c0` / `+0x9c8`), Transfer (vtable `+0x8d0`), Antwort-Check **`!CMD`** / **`ABRT`**, Timeout via absolutetime
- Const-Pool (nach `uzp1`): Breiten-8 → Bytes aus `\t\`ab`, Breiten-16 → aus `\x11def`

Register-Nummer im engeren Sinn = dieser **Cmd/Param-Pfad** (`0x63`/`0x67` + `0x12`/`0x13`), nicht ein separates MMIO-Literal in Ace.

## 7. `poweredStart` / Enum

- `poweredStart`: Status-/Fehler-`IOLog`; EP-Aufbau über `setAvailableEPs` → Endpoint-Init → `setProperties`
- `readAccessForStart`: chunked Access-Read mit Retry-Log `Retry%d: status=0x%X, failCode=0x%X`, Mask/`0xff`-Längenlogik

## 8. Kanal-Abgrenzung

| Kanal | Einstieg | Zweck |
|-------|----------|--------|
| HPM `0x4b`/`0x4c` | `isDataEPValid`, `getAppleVDOs` | EP-Valid + Identity-VDOs |
| FourCC `aUFC` | Access read/write **inkl. Protocol-ID** (Offset 0, Len 4) | Nutzdaten + Protocol-Prop |
| `sUFC` / `mUFC` / `pUFC` | Stream / Mode / HPM-only | wie zuvor |
| Endpoint Prop Protocol ID | nach Valid + Access-Read | Typ (IECS=4) |

## Live

Unverändert: ohne UC-Entitlement `com.apple.private.AppleUVDMUserClient.access` keine Ausübung von Userspace.

## Update

HAL/Register: siehe **`artifacts/atomic4cc_hal_phase/REPORT.md`**  
(4CC-Engine-Regs `0x09`/`0x60–0x63` bzw. `0x11`/`0x64–0x67`; Side `0x13`/`0x12`).
