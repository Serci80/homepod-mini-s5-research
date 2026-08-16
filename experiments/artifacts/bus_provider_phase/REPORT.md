# Bus-Provider / HomePod HPM-Pfad — 2026-08-02

**Artefakte:** `artifacts/bus_provider_phase/`

## Kurzfazit

1. HomePod mini (**B520AP**): HPM = **`AppleHPMARMI2C`** über **`usbc,cd3217`** auf **`i2c3`** (DeviceTree BELEGT).  
2. Bus `@HPMARM+0x118` = **`AppleARMIICDevice*`** (`AppleARMPlatform`).  
3. Slot **`+0x8a0`** = **`AppleARMIICDevice::transferData`** (PAC-ZTV BELEGT).

## 1. HomePod DeviceTree (BELEGT)

Quelle: IPSW `AudioAccessory5,1_26.5_23L471` → `DeviceTree.b520ap`  
(`artifacts/bus_provider_phase/dt/`)

```
i2c3:
  device_type: "i2c"
  compatible: "i2c,t8006" / "i2c,s5l8940x" / "iic,soft"
  hpm:
    compatible: "usbc,cd3217"
    hpm-class-type: 0
    usbc-fw-personality: "HPM,24"
    usbc-flash-update: 1
```

| Personality-String | HPM-Klasse |
|--------------------|------------|
| **`usbc,cd3217`** | **`AppleHPMARMI2C`** |
| `usbc,sn201202x,iic` | AppleHPMARMI2C |
| `usbc,sn201202x,spmi` / `usbc,cbtl1702,spmi` | AppleHPMARMSPMI |

→ HomePod mini nutzt den **I2C**-Pfad, nicht SPMI (SPMI im DT nur für PMU).

## 2. Provider-Kette (BELEGT)

```
AppleHPMARMI2C::start
  getProperty("iicProvider")  [optional Match]
  → safeMetaCast(AppleARMIICDevice::metaClass)
  → self[+0x118] = AppleARMIICDevice*
```

Kext: **`com.apple.driver.AppleARMPlatform`**.

`setI2CAddr` speichert Device-Addr in `ARMI2C+0x13c` und ruft Config-Slots am Provider auf.

## 3. `AppleARMIICDevice`-Vtable (BELEGT, PAC XOR `0x0b00c000`)

| Slot | Methode | Disc (Callsite HPM) |
|------|---------|---------------------|
| **`+0x888`** | `getIICConfig(AppleARMIICConfig*)` | `0x3b4c` |
| **`+0x890`** | `setIICConfig(AppleARMIICConfig*)` | `0x9cf9` |
| **`+0x898`** | `lockIICBus(bool)` | — |
| **`+0x8a0`** | **`transferData(uint, ull, uchar*, ull, uchar*)`** | **`0x4ebf`** |
| **`+0x8a8`** | `transferDataWithTimestamp(…)` | — |

### `writeRegsGated` → `transferData`

| Arg | Wert | Bedeutung |
|-----|------|-----------|
| `w1` | `2` | Write-Modus |
| `x2` | `1` | Adresslänge (1 Byte Reg) |
| `x3` | `&reg` | Registeradresse |
| `x4` | `len` | Payload-Länge |
| `x5` | `data*` | Payload |

Wire: `[reg_addr][payload…]` — unverändert.

## 4. SPMI-Abgrenzung

`AppleARMSPMIDevice` (@`+0x118` bei `AppleHPMARMSPMI`) nutzt andere Slots (`+0x8e0` / `+0x8a8` in `writeRegs`). Für B520/HomePod mini **nicht** der HPM-Pfad.

## 5. Bezug UVDM / aUFC

Lokaler HPM-Chip (CD3217) wird per I2C/`transferData` mit 4CC-Regs (`0x08`/`0x13`/…) angesprochen; darüber laufen `aUFC`-Access inkl. Protocol-ID.  
Userspace-UC bleibt entitlement-gesperrt.

## Nächstes (optional)

1. Live Mac-Host: welches HPM (I2C/SPMI) beim angeschlossenen HomePod-UVDM.  
2. `transferData` w1-Werte außer `2` (Read-Pfad).  
3. `uvdmlog=7` → Syslog `extData`.


## Update

transferData R/W: **`artifacts/transferdata_phase/REPORT.md`** (`w1=1` Read / `w1=2` Write; SoftIIC Command).


## Update

Mac-Host Live-HPM: **`artifacts/mac_host_hpm_phase/REPORT.md`**.


## Update

SPMI-Device-Slots benannt: **`artifacts/spmi_transfer_phase/REPORT.md`**.
