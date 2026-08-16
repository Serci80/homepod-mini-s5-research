# transferData Read/Write — 2026-08-02

**Artefakte:** `artifacts/transferdata_phase/`

## Kurzfazit

HPM I2C Read/Write unterscheiden sich nur in **`transferData`-Flag `w1`**: **`1` = Read**, **`2` = Write**.  
Beide Pfade nutzen denselben Slot `+0x8a0` und bauen ein **`AppleARMIICCommand`** (Reg-Addr + Payload).

## 1. HPM-Caller (BELEGT)

| API | `w1` | `x2` | `x3` | `x4`/`x5` |
|-----|------|------|------|-----------|
| `writeRegsGated` | **`2`** | `1` | `&reg` | len / data* |
| `readRegsGated` | **`1`** | `1` | `&reg` | len / buf* |

Beide: Disc `0x4ebf`, Slot `+0x8a0`, danach Retry/`IOSleep` wie gehabt.

## 2. `transferData` → `transferDataWithTimestamp` (BELEGT)

`transferData` ist Thin-Wrapper: ruft Slot **`+0x8a8`** mit **`x6 = null`** (kein Timestamp).

`transferDataWithTimestamp` packt Stack-Command:

| Off | Feld |
|-----|------|
| `+0x00` | `AppleARMIICDevice*` |
| `+0x08` | **flags** (`w1`) |
| `+0x10` | Adresslänge |
| `+0x18` | Adress-Puffer* |
| `+0x20` | Datenlänge |
| `+0x28` | Daten-Puffer* |
| `+0x30…` | Timestamp-Out |

→ an `AppleARMIICController` (WorkLoop/`+0x8b8` wenn Bus gelockt).

## 3. Flag-Semantik (BELEGT)

### SoftIIC (`AppleARMSoftIICController::executeIICCommand`)

```
flags = cmd[+0x8]
rw_bit = flags & 1   // 1=Read, 0=Write
```

HPM-Werte: `1` → Read, `2` → Write (`bit0=0`).

### UserClient

| Richtung | Konstruktion |
|----------|----------------|
| Read | `w1 = (scalar0 & ~3) \| 1` |
| Write | `w1 = (scalar0 & ~3) \| 2` |

→ Low-2-Bits = Richtung; höhere Bits optionale Client-Flags.

## 4. SoftIIC-Ablauf (BELEGT, HomePod-relevant)

DeviceTree `i2c3`: `compatible: "iic,soft"` (+ `i2c,t8006` / `s5l8940x`).

1. Adressphase: Bytes aus `cmd[+0x18]` Länge `cmd[+0x10]` (HPM: 1× Reg) via Controller-Write (`+0x910`)  
2. Repeated-Start mit 7-Bit-Slave-Addr + R/W (`rw_bit`)  
3. Datenphase:  
   - Write (`rw=0`): Bytes aus `cmd[+0x28]` → `+0x910`  
   - Read (`rw=1`): Bytes → `cmd[+0x28]` via `+0x918`

Klassisches I2C-Registerprotokoll: **Write-Reg → Restart → Read/Write Data**.

## 5. Kette bis 4CC (Zusammenfassung)

```
Ace/HPM 4CC Reg-Op
  → AppleHPMARMI2C::{read,write}RegsGated
  → setI2CAddr (get/setIICConfig)
  → AppleARMIICDevice::transferData(w1=1|2, …)
  → AppleARMIICCommand auf Stack
  → SoftIIC executeIICCommand
  → CD3217 Wire: [reg][payload]
```

## Abgrenzung

Hardware-`AppleS5L8940XI2CController::executeIICCommand` existiert parallel; B520-`i2c3` ist **`iic,soft`**.

## Nächstes (optional)

1. `AppleS5L8940XI2C` execute nur als Kontrast.  
2. Live `uvdmlog=7` / I2C-Trace.  
3. Mac-Host-HPM-Pfad beim UVDM zum HomePod.


## Update

Mac-Host Live: **`artifacts/mac_host_hpm_phase/REPORT.md`** — Host = **SPMI** (`usbc,sn201202x,spmi`); HomePod-Gerät = I2C/CD3217.


## Update

Mac-Host SPMI-Slots: **`artifacts/spmi_transfer_phase/REPORT.md`**.
