# Control-Bytes / 4CC-Registerkarte — 2026-08-02

**Artefakte:** `artifacts/control_bytes_phase/`

## Kurzfazit

Die 4 Bytes an Side-Reg **`0x12`/`0x13`** sind Ace-**`extData`**: Offset + EP-Flags + Längen-Encoding.  
Zusätzlich wird FourCC **`aUFC`** byte-geswappt nach Reg **`0x08`** (width8) bzw. **`0x10`** (width16) geschrieben; Payload läuft über die Engine-Fenster-Regs.

## 1. `extData`-Layout (BELEGT `Ace::readAccess` / `writeAccess`)

4 Bytes little-endian:

| Off | Feld | Konstruktion |
|-----|------|----------------|
| 0 | `offset` lo | `offset & 0xff` |
| 1 | `offset` hi | `offset >> 8` |
| 2 | EP-Flags | `(localEP << 5) \| (remoteEP << 2) \| 1` |
| 3 | Länge/Target | siehe Ace `@+0xc` (SOP-Target) |

Byte3 nach Ace-Target (`Ace+0xc`):

| Target | Byte3 |
|--------|--------|
| 1 | `length & 0x1f` |
| 2 | `0x40 \| (length & 0x1f)` |
| 3 | `0x80 \| (length & 0x1f)` |
| sonst | Fail `Unsupported target` |

Log-String: `"extData: 0x%X"`.

### Beispiel Protocol-ID-Read (Offset 0, Len 4, localEP 0, remoteEP 1)

| Target | Bytes (hex) | u32 LE |
|--------|-------------|--------|
| 1 | `00 00 05 04` | `0x04050000` |
| 2 | `00 00 05 44` | `0x44050000` |
| 3 | `00 00 05 84` | `0x84050000` |

(`byte2 = (1<<2)|1 = 0x05`)

## 2. Wo `extData` auf den Bus geht (BELEGT)

`Ace::execute4cc` (Args: `x4` = extData*):

```
Write +0x8c0:
  w2 = [sp+0x1c]     // 0x13 (width1) oder 0x12 (width2)
  x3 = x25 (= x4)    // extData-Puffer
  w4 = 4
```

→ **genau diese 4 Bytes** landen auf Side-Reg `0x12`/`0x13`.

## 3. Vollständige 4CC-Registerkarte (width1 / Access)

| Reg | Inhalt | Richtung |
|-----|--------|----------|
| **`0x08`** | FourCC byte-swapped (`rev` von `aUFC` → `0x61554643`) | Write, dann Poll-Echo |
| **`0x09`, `0x60`, `0x61`, `0x62`, `0x63`** | Payload-Chunks ≤`0x40` | Write (wenn data≠null) / Read |
| **`0x13`** | `extData` (4 B) | Write |

width2 / 16-Bit-Pfad:

| Reg | Rolle |
|-----|--------|
| **`0x10`** | FourCC (swapped) |
| **`0x11`, `0x64`–`0x67`** | Payload |
| **`0x12`** | `extData` |

## 4. Access-READ Ablauf in `execute4cc` (BELEGT)

Für `readAccess` (data-ptr `x3=0`, FourCC `aUFC`, width=1):

1. Poll/`!CMD`/`ABRT`-Handling  
2. **Write `extData` → Reg `0x13`**  
3. Data-Writes übersprungen (`x28==0`)  
4. **Write `rev(aUFC)` → Reg `0x08`**  
5. Poll-Read bis Echo == FourCC  
6. Payload-Read von Engine-Regs → User-Buffer (`+0x8d0`)  
7. `outExtData` aus Response-Flags

## 5. Bus `+0x8a0` (Framing BELEGT, Symbol offen)

`writeRegsGated` → Objekt `@HPMARM+0x118`, Slot **`+0x8a0`**, Disc Callsite **`0x4ebf`**:

- `w1 = 2` (Write)  
- `w2 = 1` (1-Byte Registeradresse)  
- `x3 = &reg_addr`  
- `x4 = payload_len`  
- `x5 = payload*`

Kein Treffer Disc/`nm` in `AppleHPM` BusController/BusDevice-ZTVs → Provider vermutlich **externes I2C-Nub** (IOI2C / Platform). Framing trotzdem klar: `[reg_addr][payload…]`.

## 6. Abgrenzung

| Mechanismus | Zweck |
|-------------|--------|
| HPM Reg `0x4b`/`0x4c` | VDO / `isDataEPValid` |
| 4CC-Regs `0x08`/`0x10` + Fenster + `0x12`/`0x13` | `aUFC` Access/Stream/Mode |
| `AppleVDM*Register` | parallele API mit VID `0x5AC` |

## Live

UC-Entitlement unverändert nötig. `extData`/`uvdmlog` helfen nur der Analyse.

## Update

Ace-Target + Bus-Provider: **`artifacts/ace_target_i2c_phase/REPORT.md`**  
(HomePod: `Ace+0xc=1` / `SOP` → extData `00 00 05 04`; Bus = `AppleARMIICDevice` / `AppleARMSPMIDevice`.)
Bus bestätigt: **`artifacts/bus_provider_phase/REPORT.md`** — B520 `usbc,cd3217` → I2C; `+0x8a0` = `transferData`.
