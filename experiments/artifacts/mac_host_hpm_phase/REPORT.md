# Mac-Host-HPM bei Live-UVDM — 2026-08-02

**Artefakte:** `artifacts/mac_host_hpm_phase/`  
**Live:** Mac-Host mit angeschlossenem HomePod mini @ `Port-USB-C@1` (+ 20W-Adapter @ `@2`)

## Kurzfazit

1. **Mac-Host** spricht seinen USB-C-PD-Controller über **`AppleHPMARMSPMI`** / **`usbc,sn201202x,spmi`** an — **nicht** I2C.  
2. **HomePod-Gerät** (B520 DT) nutzt lokal **`AppleHPMARMI2C`** / **`usbc,cd3217`** / SoftIIC.  
3. UVDM über CC ist dieselbe Stack-Familie (`AppleUVDM`/`Ace`/`aUFC`); nur der **lokale HPM-Bus** unterscheidet sich.  
4. `uvdmlog` derzeit **nicht** aktiv (keine Syslog-Treffer; NVRAM ohne Rechte).

## 1. Live UVDM-Registry (BELEGT)

### Port-USB-C@1 — HomePod

| Property | Wert |
|----------|------|
| Description | `Port-USB-C@1/CC/SOP/AppleUVDM` |
| Product | HomePod |
| VID / PID | `1452` (`0x05AC`) / `30464` (`0x7700`) |
| EP Length (Protocol) | 44 |
| Number of VDOs | 3 |
| Number of Data EPs | 1 |
| DataEP1 SOPType | **SOP** |
| DataEP1 Protocol | **IECS Protocol / ID 4** |
| DataEP1 EP Length | 76 |
| IOUserClientClass | AppleUVDMUserClient |
| AppleUVDMUserClient Instanzen | **0** (kein offener UC) |

### Port-USB-C@2 — 20W Adapter

| Property | Wert |
|----------|------|
| User String | 20W USB-C Power Adapter |
| EP Length | 512 |
| Data EPs | 2 |
| VDOs | 9 |
| DataEP Protocol props | absent (nur SOP + UC-Class) |

Roh: `ioreg_ProtocolAppleUVDM_full.txt`, `ioreg_AppleUVDMEndpoint.txt`.

## 2. Mac-Host HPM-Bus (BELEGT)

### Klasse / Match

| Item | Wert |
|------|------|
| IOClass | **`AppleHPMARMSPMI`** |
| IONameMatch | **`usbc,sn201202x,spmi`** |
| Instanzen (IOKitDiagnostics) | **3** |
| `AppleHPMARMI2C` Instanzen | **0** |

### Registry-Pfad (Port 1 → HomePod-UVDM)

```
AppleARMPE/arm-io/…/nub-spmi-a0@88908000/AppleSPMIController
  /hpm0@C/AppleHPMARMSPMI
  /AppleHPMDeviceHALType3@C
  /Port-USB-C@1
  → …/CC/SOP/AppleUVDM → DataEP1
```

Analog `hpm1@A` → `Port-USB-C@2`.

Property `UsbIOPort` bestätigt denselben Pfad.

### Weitere Klassen-Counts (Live)

| Klasse | Count | Bedeutung |
|--------|-------|-----------|
| AppleHPMARMSPMI | 3 | Host-HPM aktiv |
| AppleHPMARMI2C | 0 | Host nutzt kein I2C-HPM |
| AppleARMSPMIDevice | 8 | SPMI-Devices |
| AppleARMSPMIController | 1 | SPMI-Controller |
| AppleARMIICDevice | 7 | I2C existiert, aber nicht für HPM |
| AppleS5L8940XI2CController | 3 | Hardware-I2C |
| AppleARMSoftIICController | 0 | kein SoftIIC auf diesem Mac |
| AppleUVDMAceInterface | 2 | 2× Ace (beide Ports mit UVDM) |
| AppleUVDMEndpoint | 3 | HomePod EP1 + Adapter EP1/2 |
| AppleUVDMUserClient | 0 | kein Client offen |

## 3. Abgrenzung Host vs Accessory (BELEGT)

| Ebene | Mac-Host (dieses System) | HomePod mini (B520 DT) |
|-------|--------------------------|-------------------------|
| HPM-Klasse | `AppleHPMARMSPMI` | `AppleHPMARMI2C` |
| Compatible | `usbc,sn201202x,spmi` | `usbc,cd3217` |
| Bus-Provider `@+0x118` | `AppleARMSPMIDevice*` | `AppleARMIICDevice*` |
| Transfer | SPMI-Slots (`+0x8e0`/`+0x8a8` …) | `transferData` `+0x8a0` |
| SoftIIC | nein (Count 0) | `iic,soft` auf `i2c3` |
| UVDM/Ace/aUFC | ja (Host-Stack) | ja (Geräte-Firmware/Stack) |

**Wichtig:** Die I2C→`transferData`-Kette aus `transferdata_phase` beschreibt den **HomePod-lokalen** CD3217-Pfad.  
Der **Mac**, der Live-UVDM zum HomePod fährt, geht lokal über **SPMI**.

## 4. SPMI-Framing (Host, aus Prior-RE — BELEGT)

`AppleHPMARMSPMI::writeRegs` (KC):

- Bus `@+0x118` = SPMI-Device  
- andere Vtable-Slots als I2C (`+0x8e0`, `+0x8a8`, …)  
- Flag `@+0x112` steuert Parameter `w2` (`0x12` vs `0x2`) — SPMI-Transaktionsmodus, **nicht** 4CC-Reg `0x12`

4CC-Registerkarte (`0x08`/`0x13`/Fenster) bleibt Ace-seitig gleich; nur der darunterliegende Transport wechselt.

## 5. `uvdmlog` (BEOBACHTUNG)

| Check | Ergebnis |
|-------|----------|
| `log show` 5m UVDM/extData/aUFC | keine Treffer |
| `nvram boot-args` | Exit 1 (keine Rechte in dieser Session) |
| Erwartung laut Prior-RE | `uvdmlog` default 1; verbose z. B. `uvdmlog=7` + Reboot |

Ohne Boot-Arg-Änderung und Reboot kein zusätzlicher Kernel-Log zu `extData`.

## 6. Implikation für weitere Arbeit

1. **Host-seitige Wire-Analyse** (Mac → HomePod UVDM): SPMI/`AppleARMSPMIDevice` priorisieren, nicht SoftIIC.  
2. **Geräte-seitige** CD3217/I2C-Kette bleibt für HomePod-KC/DT gültig.  
3. Userspace-UC unverändert entitlement-gesperrt (`AppleUVDMUserClient` Count 0).  
4. Optional: `sudo nvram boot-args="… uvdmlog=7"` → Reboot → `log stream`.

## Policy

Kein Entitlement-Bypass. Observational Live + Static RE only.


## Update

SPMI-Transfer (Host): **`artifacts/spmi_transfer_phase/REPORT.md`** — `register0Write` + `extRegisterWrite(0xa0)` / `extRegisterRead(0x20)`.


## Update

SPMI-Controller: **`artifacts/spmi_controller_phase/REPORT.md`**.


## Update

Boot-Args gesperrt: **`artifacts/uvdmlog_blocker_phase/REPORT.md`**.
