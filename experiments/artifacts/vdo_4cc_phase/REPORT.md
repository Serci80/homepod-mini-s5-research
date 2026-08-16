# VDO / Protocol-ID / 4CC Phase — 2026-08-02

**Artefakte:** `artifacts/vdo_4cc_phase/`  
**Kontext:** Userspace-UC weiter zu; reine Statik + Abgleich Live-Registry.

## 1. Woher kommt Protocol ID 4? (BELEGT)

In `AppleUVDMEndpoint::setProperties`:

1. Setzt `IOUserClientClass` = `AppleUVDMUserClient`
2. Setzt `SOPType` (Strings: `SOP` / `SOPPrime` / `SOPPrimePrime` / `Error`)
3. Liest **Protocol-VDO** über Interface-VTable `+0x880` (4 Bytes, Out-Buffers)
4. Bei Erfolg: Wert `@sp+0x38` → `getProtocolType(id)` → Property **`Protocol Type`**
5. Derselbe Wert als `OSNumber` → Property **`Protocol ID`**
6. Fail-Logs: `ProtocolVDO is 0!` / `Can't get protocol ID, failCode 0x%X`

Live HomePod: ID **4** → Name **IECS Protocol** (Namenstabelle 0–6).

Adapter-DataEPs: Protocol-Props fehlen → Protocol-VDO-Read schlägt fehl oder wird übersprungen (`ProtocolVDO is 0` / bit0 clear) — **STARKE INFERENZ** aus Code+Live.

## 2. AppleVDO-Typen (BELEGT Jumptable-Strings)

`getAppleVDOType(u8)`: `cmp w0,#8`; sonst `"Unknown"`.

Jumptable `@0xfffffe0008229318` löst auf (KC/cstring-Offsets der UVDM-Sektion):

| Typ | Name |
|-----|------|
| 0 | Reserved |
| 1 | Serial Number |
| 2 | Vendor |
| 3 | Product |
| 4 | User String |
| 5 | Model |
| 6 | Manufacturer |
| 7 | Firmware Version |
| 8 | Hardware Version |

**Passt zur Live-Registry:** Adapter hat FW/Model/User String/…; HomePod Product/Manufacturer/Serial.

### VDO-Header-Bytes in `Ace::getAppleVDOs` (BELEGT)

Nach Read von 8 Byte Header:

| Off | Feld |
|-----|------|
| +4..+5 | Länge u16 LE (`orr` → `w25`) |
| +6 | Alloc-Größe für Payload (`IOMallocData`) |
| +7 | Typ-Byte → `getAppleVDOType` |

Zusätzlich: Protocol-Dict bekommt **`Number of VDOs`** (Byte `@+6` der Count-Struktur) und **`EP Length`** (u16 `@+4/+5` einer anderen Struktur).

HPM-Register-Read: Cmd **`0x4b`**, Buffer **`0x40`**.

## 3. Protocol-Namen vs VDO-Typen (nicht verwechseln)

| Tabelle | IDs | Beispiele |
|---------|-----|-----------|
| Endpoint **Protocol ID** | 0–6 (+Reserved≥7) | Discovery, **IECS**, Charger Auth… |
| **AppleVDO type** | 0–8 | Serial Number, Product, Firmware… |

## 4. FourCC / execute4Cc (Nachzug)

| FourCC | Ace | HPM |
|--------|-----|-----|
| aUFC | Access/resetAccess | `atomic4CC` |
| sUFC | Stream | `atomic4CC` |
| mUFC | setUVDMMode (Log: `CFUm failed`) | `atomic4CC` |
| pUFC | **kein** Ace-`mov` Imm-Caller im Driver | nur Switch in `atomic4CC` |

`Ace::execute4cc` → `[HPMARM vtable+0x8d0]`; Response kann FourCC **`!CMD`** sein (`memcmp`).

`AppleHPMInterface::execute4Cc(ushort width, …)` akzeptiert width **8** oder **16**.

## 5. Boot-Args (BELEGT Strings)

- `uvdmlog`
- `uvdmdebug`

(Nicht live getestet.)

## 6. Live-Abgleich (unverändert)

Root/User: Endpoint-Open `0xe00002c1` / `0xe00002c2` — VDO/aUFC-Pfad userspace nicht ausübbar.

## Nächstes

1. `setProperties` Protocol-VDO-Read: exaktes Offset/Format der 4 Bytes.  
2. `execute4Cc` HW-Register nach width-Check.  
3. Optional: `uvdmlog=1` Boot-Arg (nur mit User-OK, Reboot).
