# atomic4CC HAL / Register-Pfad — 2026-08-02

**Artefakte:** `artifacts/atomic4cc_hal_phase/` (+ Disasms unter `protocol_vdo_phase/`)

## Kurzfazit

`aUFC`-Access landet in **`AppleHPM::atomic4CC`**. Dort ist die 4CC-Engine ein **Block von HPM-Registeradressen**:

| width | Side-Reg (zuerst, 4 B) | Engine-Regs (Chunk-Writes bis 0x40 B) |
|-------|------------------------|--------------------------------------|
| 1 (8) | **`0x13`** | **`0x09`, `0x60`, `0x61`, `0x62`, `0x63`** |
| 2 (16) | **`0x12`** | **`0x11`, `0x64`, `0x65`, `0x66`, `0x67`** |

`+0x8c0` = Write-Pfad, `+0x8d0` = Read/Poll-Pfad (gleiche PAC-Discs in Ace::`execute4cc` und `atomic4CC`).

## 1. Call-Hierarchie (BELEGT)

```
Ace::readAccess  →  FourCC "aUFC", width=1
  → Ace::execute4cc          (Ace vtable +0x1a8)
       → [Ace+0x18] HPMARM*  vtable +0x8d0 / +0x8c0

AppleHPMInterface::execute4Cc
  → [iface+0x1088]  vtable +0x9a8 = AppleHPM::atomic4CC  (Disc 0x6715, Symbol 0xfffffe0009e54ef8)

AppleHPM::atomic4CC
  → get4ccLockStatus (+0x9c0) / set4ccLock(+0x9c8)   BELEGT Symbole
  → Write  (+0x8c0, Disc 0xe3a3)
  → Read   (+0x8d0, Disc 0x4d5e)
  → Antwort: memcmp "!CMD" / zero / "ABRT"
```

Base-`AppleHPMARM::{read,write}Regs` sind Stub-`return 0`; echte Bus-I/O in **I2C/SPMI**-Subclass.

## 2. Register-Sequenz in `atomic4CC` (BELEGT)

Nach FourCC-Match (`aUFC`/`sUFC`/`mUFC`/`pUFC`) und Lock:

1. Optional/zuerst: Write **4 Bytes** an Reg aus `sp+0x2c` → **`0x13`** bzw. **`0x12`**
2. Loop `i = 0..4`: Write Payload-Chunks (≤`0x40`) an Reg-Bytes aus Const-Pool + Cmd-Byte:
   - Pool width8 (`uzp1`): `0x09, 0x60, 0x61, 0x62` @ `sp+0x64`
   - Cmd-Byte: `0x63` @ `sp+0x68` → **5. Register**
   - width16: `0x11, 0x64, 0x65, 0x66` + **`0x67`**
3. Read/Poll über `+0x8d0` (Len oft 4, dann Payload), Timeout, `!CMD`/`ABRT`

Const-Pools (UVDMDriver / HPM, identisch):

```
width8:  09 00 60 00 61 00 62 00   → nach uzp1: 09 60 61 62
width16: 11 00 64 00 65 00 66 00   → nach uzp1: 11 64 65 66
+ CMD-Byte 0x63 bzw. 0x67
```

## 3. Slot-Namen (Status)

| VTable-Slot | Disc | Symbol / Rolle |
|-------------|------|----------------|
| AppleHPM `+0x9a8` | `6715` | **`atomic4CC`** BELEGT |
| AppleHPM `+0x9c0` | `bc38` | **`get4ccLockStatus`** BELEGT |
| AppleHPM `+0x9c8` | `7603` | **`set4ccLock`** BELEGT |
| `+0x8c0` | `e3a3` | Write-Helper (Reg-Addr in `w2`, Buf, Len) — Name nicht in nm; verhält sich wie blockweises Reg-Write |
| `+0x8d0` | `4d5e` | Read/Poll-Helper — analog |

Statische PAC-Decode der `+0x8c0`/`+0x8d0`-Ziele auf `AppleHPM`/`AppleHPMARM`-ZTVs landete teils mitten in anderen Funktionen → nur Disc+Callsite als Beleg, kein Symbolname.

## 4. Ace `+0x908` vs `+0x140` (BELEGT funktional)

| Slot | Disc | Decode / Symbol |
|------|------|-----------------|
| Ace `+0x140` | `df8f` | **`Ace::readAccess`** BELEGT |
| Ace `+0x1a8` | `9ab2` | **`Ace::execute4cc`** BELEGT |
| Ace `+0x908` | `aec3` | PAC-Decode außerhalb Driver (Fixup/Thunk) |
| Protocol `+0x908` | `2681` | von `readAccessForStart` genutzt → `Protocol::readAccess` → Ace `+0x140` |
| Endpoint `+0x880` | `bf22` | **`Endpoint::readAccess`** → Ace `+0xa8` Slot `+0x908` (Caller-Disc `2681`) |

`Endpoint+0xa8` ist Ace (`initWithSelf`). Endpoint-Access und Protocol-Access konvergieren auf **`Ace::readAccess` / `aUFC`**; Slot `+0x908` ist die Interface-Nummer der Transport-API, `+0x140` die Ace-Implementierung.

## 5. Abgrenzung zu `0x4b`/`0x4c`

`isDataEPValid` / `getAppleVDOs` nutzen HPM-**ReadRegs**-Cmd **`0x4b`/`0x4c`** (Identity/Valid) — anderer Register-Raum als die 4CC-Engine `0x09`/`0x60–0x63`.

## Live

Unverändert: Userspace braucht `com.apple.private.AppleUVDMUserClient.access`.

## Update

I2C-Framing, Side-Regs, Boot-Args: **`artifacts/i2c_4cc_frame_phase/REPORT.md`**
