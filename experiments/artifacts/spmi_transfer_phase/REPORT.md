# Mac-Host SPMI-Transfer (HPM↔AppleARMSPMIDevice) — 2026-08-02

**Artefakte:** `artifacts/spmi_transfer_phase/`  
**Kontext:** Live-Mac = `AppleHPMARMSPMI` / `usbc,sn201202x,spmi` (siehe `mac_host_hpm_phase`).  
**KC:** HomePod/AudioAccessory `AppleHPM` + `AppleARMPlatform` (Klasse identisch zum Host-Pfad).

## Kurzfazit

1. Host-HPM schreibt/liest **nicht** über `transferData`, sondern über **`AppleARMSPMIDevice`**-Slots.  
2. **Write:** `register0Write(reg)` → Poll `registerRead(0)` → **`extRegisterWrite(0xa0, payload)`**.  
3. **Read:** `register0Write(reg)` → Poll → **`extRegisterRead(0x20, buf)`** (+ Längen-Check Reg `0x1f`).  
4. Flag `@HPM+0x112` bit0 wählt SPMI-Modus **`0x12`** vs **`0x2`** (nicht 4CC-Reg `0x12`).  
5. IECS-Puffer: Byte0 = **Länge**; Payload ab Byte1 — analog I2C `[reg][data]`, aber Reg/Payload getrennt auf SPMI.

## 1. Live Host (BELEGT)

| Item | Wert |
|------|------|
| IOClass | `AppleHPMARMSPMI` |
| IONameMatch | `usbc,sn201202x,spmi` |
| IOProviderClass | `AppleARMSPMIDevice` |
| HAL | `AppleHPMDeviceHALType3` @ RID/Address 12 (`0xC`) |
| Port → HomePod UVDM | `…/hpm0@C/…/Port-USB-C@1` |

Roh: `ioreg_hpm_spmi_live.txt`.

## 2. `AppleARMSPMIDevice`-Vtable (BELEGT)

Objekt-vptr = `__ZTV+0x10`. Slot↔Symbol über PAC-Disc + Rebase (HomePod-KC).

| Slot | Methode | Signatur (kurz) | HPM-Disc |
|------|---------|-----------------|----------|
| `+0x888` | `getSPMIConfig` | `(AppleARMSPMIConfig*)` | — |
| `+0x890` | `setSPMIConfig` | `(AppleARMSPMIConfig*)` | — |
| `+0x898` | `lockSPMIBus` | `(bool)` | — |
| `+0x8a0` | `registerWrite` | `(ushort, uchar, uint)` | — |
| **`+0x8a8`** | **`registerRead`** | `(ushort, uchar*, uint)` | **`0x7976`** |
| `+0x8b0` | `transferBusOwnership` | `(uint)` | — |
| `+0x8b8` | `deviceDescriptorBlockRead` | `(uchar*, uint)` | — |
| **`+0x8c0`** | **`extRegisterWrite`** | `(ushort, uchar const*, ulong, uint)` | **`0xb21d`** |
| **`+0x8c8`** | **`extRegisterRead`** | `(ushort, uchar*, ulong, uint)` | **`0xa7d9`** |
| `+0x8d0` | `extRegisterWriteLong` | … | — |
| `+0x8d8` | `extRegisterReadLong` | … | — |
| **`+0x8e0`** | **`register0Write`** | `(uchar, uint)` | **`0x648e`** |
| `+0x910` | `dataWrite` | `(ushort, uchar const*, ulong, uint)` | — |
| `+0x918` | `dataRead` | `(ushort, uchar*, ulong, uint)` | — |

Alle Device-APIs packen ein **`AppleARMSPMICommand`** und rufen Controller-Slot **`+0x948`** → `AppleARMSPMIController::sendCommand` / `AppleSPMIController::executeSPMICommand`.

### Command-Typen (Device-Seite, BELEGT)

| API | `cmd`-Byte (Command`+0x16`) |
|-----|------------------------------|
| `extRegisterWrite` | **`1`** |
| `extRegisterRead` | **`2`** |
| `register0Write` | **`7`** |

## 3. `AppleHPMARMSPMI::writeRegs` (BELEGT)

Ablauf:

```
closeGate → disableHPMRTPCTimer
1) register0Write(reg_addr, mode)          // +0x8e0
2) loop ≤1000×:
     registerRead(0, &st, mode)            // +0x8a8
     until (st & 0x7f) == reg_addr
     else register0Write again + IOSleep(1)
3) extRegisterWrite(0xa0, data+1, len-1, mode)  // +0x8c0
4) register0Write(reg) + poll registerRead(0) again
openGate / error path (u. a. 0xe00002eb sleep)
```

| `HPM[+0x112]` bit0 | `mode` (`w2`/`w3`/`w4`) |
|--------------------|-------------------------|
| 1 | **`0x12`** |
| 0 | **`0x2`** |

**`0xa0`** = fest verdrahtete Extended-Registeradresse für Write-Payload (nicht 4CC-Reg).

## 4. `AppleHPMARMSPMI::readRegs` (BELEGT)

Analog: `register0Write(reg)` + Poll Reg0, dann:

| Schritt | Call |
|---------|------|
| Payload | **`extRegisterRead(0x20, buf, len, mode)`** `+0x8c8` |
| Länge/IECS | `registerRead(0x1f, &len_byte, mode)` — Warnung bei Abweichung |

Read-Fenster = **`0x20`**, Write-Fenster = **`0xa0`** (asymmetrisch, BELEGT).

## 5. IECS-Framing (`writeIECSReg`) (BELEGT)

```
buf[0]  = (uint8_t) len          // Längenbyte
buf[1…] = payload                // memmove
writeRegs(reg, buf, len+1)       // Slot HPM +0x9f8
  → extRegisterWrite(0xa0, buf+1, len, …)
```

Max Payload **64** (`len-1 > 0x3f` → `0xe00002c2`).  
Damit entspricht der logische Inhalt weiterhin **Reg + Daten**; nur der Transport ist SPMI-Register0 + Ext-Window statt I2C `transferData`.

## 6. Kontrast I2C (HomePod-Gerät) vs SPMI (Mac-Host)

| | HomePod CD3217 | Mac-Host sn201202x |
|--|----------------|--------------------|
| Klasse | `AppleHPMARMI2C` | `AppleHPMARMSPMI` |
| Bus | `AppleARMIICDevice::transferData` `+0x8a0` | `register0Write` / `extRegister*` |
| Wire | `[reg][payload]` ein Transfer | Reg via Cmd7; Payload @ `0xa0`/`0x20` |
| R/W-Flag | `transferData` w1 = 1/2 | SPMI cmd 2 vs 1; mode 0x12/0x2 |
| SoftIIC | ja (`iic,soft`) | nein |

4CC-Registerkarte (`0x08`/`0x13`/…) und Ace/`aUFC` liegen **darüber** und bleiben gleich.

## 7. Kette (Host Live → HomePod UVDM)

```
AppleUVDM Ace / aUFC / atomic4CC
  → HPM HAL Type3 Reg-Ops
  → AppleHPMARMSPMI::{read,write}Regs
  → AppleARMSPMIDevice (register0 / extRegister)
  → AppleSPMIController::executeSPMICommand
  → lokal: sn201202x @ SPMI
  → PD/UVDM auf CC → HomePod SOP DataEP
```

Userspace-UC unverändert entitlement-gesperrt.

## Nächstes (optional)

1. `sudo nvram boot-args="… uvdmlog=7"` + Reboot → Syslog `extData` / Ace.  
2. `AppleSPMIController::extendedReadWriteCommand` Wire-Felder.  
3. Mac-Host-KC-Abgleich (gleiche Slots, andere Slide).

## Policy

Kein Entitlement-Bypass. Observational Live + Static RE only.


## Update

Controller-Wire: **`artifacts/spmi_controller_phase/REPORT.md`** — cmd-Index→Opcode, Header-Pack, Dispatch.
