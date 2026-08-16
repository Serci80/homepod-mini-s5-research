# I2C/SPMI-Framing, Side-Regs, Boot-Args — 2026-08-02

**Artefakte:** `artifacts/i2c_4cc_frame_phase/`

## Kurzfazit

I2C-Write ist **`[1-Byte Reg-Addr] + Payload`** über den Bus-Controller (`w1=2` Write, `w2=1` Addr-Len).  
Side-Regs **`0x12`/`0x13`** sind die **4-Byte-Control-Writes** vor den Engine-Chunks.  
Boot-Args **`uvdmlog`/`uvdmdebug`** werden in `Protocol::start` geparst; Verbose-Logs prüfen **Bitmasken** (Ace: Bit1).

## 1. I2C-Framing (BELEGT)

```
AppleHPMARMI2C::writeRegs(addr, data, len)
  → Gate → vtable +0xa20 = writeRegsGated

writeRegsGated:
  setI2CAddr()                    // Device-Addr aus Objekt +0x13c
  strb addr → stack byte
  bus[+0x118] vtable +0x8a0:
      w1 = 2                      // Write
      w2 = 1                      // Address length = 1 Byte
      x3 = &addr_byte
      x4 = len                    // Payload-Länge
      x5 = data*
```

`AppleHPMBusController::writeRegs` gleiches Muster (`+0x8a0`, `w1=2`, `w2=1`).

**Wire:** I2C-Transaktion = Registeradresse (1 B) + Daten. Reg **`0x63`** usw. sind schlicht diese Addr-Bytes.

## 2. SPMI (BELEGT Auszug)

`AppleHPMARMSPMI::writeRegs`: Timer aus, dann Bus-Ops mit Parameter **`w2 = 0x12`** oder **`0x2`** je Flag `@+0x112` — das ist **SPMI-Transaktionsmodus/-länge**, nicht dasselbe Objekt wie 4CC-Side-Reg `0x12` (Zahlen-Koinzidenz möglich).

Base-`AppleHPMARM::{read,write}Regs` = Stub `return 0`; produktiv I2C/SPMI.

## 3. Side-Reg `0x12` / `0x13` (BELEGT + Inferenz)

In `atomic4CC` nach Lock:

| Schritt | Slot | `w2` / Bedeutung |
|---------|------|------------------|
| Poll/Read | `+0x8d0` | `x2` = width-Len **8 oder 16** (Transfergröße) |
| Control-Write | `+0x8c0` | **`0x13`** (width1) / **`0x12`** (width2), Len **4** |
| Engine-Writes | `+0x8c0` | `0x09,0x60…0x63` bzw. `0x11,0x64…0x67`, Chunk ≤`0x40` |

Control-Write-Buffer = Funktionsargument `uchar*` (früh `stp` nach `sp+0x30`) — typisch FourCC-/Command-Kontext vom Caller.

**Starke Inferenz:** `0x12`/`0x13` = 4CC-**Control/Status**-Register (Mode abhängig von 8- vs 16-Bit-Pfad); `0x60–0x63` / `0x64–0x67` = **Datenfenster**.

## 4. Parallel: `AppleVDM*Register` (BELEGT)

Separater HPM-API-Pfad (nicht `aUFC`-atomic4CC):

- `AppleVDMWriteRegister` / `AppleVDMReadRegister` / Stream-*  
- Header enthält **Apple-VID `0x5AC`** (`movk … #0x5ac`), Response-Check ebenfalls `>>16 == 0x5ac`  
- Nützlich als zweites UVDM-Registermodell; Wire geht über andere vtable-Slots (`+0x900`/`+0x908`)

## 5. Boot-Args `uvdmlog` / `uvdmdebug` (BELEGT)

In `IOPortTransportProtocolAppleUVDM::start`:

```
PE_parse_boot_argn("uvdmlog",   &gAppleUVDMLogBootArgs,   4)
  bei Parse-Fail → Default **1**
PE_parse_boot_argn("uvdmdebug", &gAppleUVDMDebugBootArgs, 4)
  bei Parse-Fail → Default **0**
IOLog beider Werte
```

Globals: `_gAppleUVDMLogBootArgs` / `_gAppleUVDMDebugBootArgs` (`AppleUVDM.kext`).

Verbose-Gates:

| Check | Ort | Bedeutung |
|-------|-----|-----------|
| `tbz … #1` auf Log-Byte | Ace (`readAccess` etc.) | Bit **1** → Ace-IOLogs |
| `tbz … #2` | Endpoint (`readAccess` / HPM `execute4Cc`) | Bit **2** → Endpoint/HPM-Logs |

Default `uvdmlog=1` setzt nur Bit0 → **Ace/Endpoint-Verbose oft noch aus**. Für volle Logs z.B. `uvdmlog=6` (Bits 1+2) oder `uvdmlog=7`.

**Voraussetzung:** NVRAM/Boot-Arg + Reboot (User).

## 6. Gesamtkette (aktualisiert)

```
Userspace UC (Entitlement)
  → Endpoint/Ace readAccess (aUFC)
    → Ace::execute4cc / AppleHPM::atomic4CC
      → Lock 4cc
      → Read/Poll (+0x8d0)
      → Write Ctrl Reg 0x12|0x13 (4 B)
      → Write Data Regs 0x09/0x60-0x63 (oder 0x11/0x64-0x67)
        → I2C: [reg][payload…]  /  SPMI: bus framing
      → !CMD / ABRT
```

## Update

Control-Bytes: **`artifacts/control_bytes_phase/REPORT.md`**  
Ace-Target / Provider: **`artifacts/ace_target_i2c_phase/REPORT.md`** (`AppleARMIICDevice` @ `+0x118`).