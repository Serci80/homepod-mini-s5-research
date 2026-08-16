# Ace-Target / I2C-Provider — 2026-08-02

**Artefakte:** `artifacts/ace_target_i2c_phase/`

## Kurzfazit

1. **`Ace+0xc`** = `IOPortTransportComponentCCAddress` aus `getAddress()`; live am HomePod = **`1` (`SOP`)**.  
2. Bus-Objekt `@HPMARM+0x118` ist **`AppleARMIICDevice*`** (I2C) bzw. **`AppleARMSPMIDevice*`** (SPMI).  
3. Slot **`+0x8a0`** bleibt unbenannt (externe Klasse), Framing unverändert belegt.

## 1. Ace-Target ↔ SOPType (BELEGT)

### Quelle

`createWithSOPTarget(addr, hpm)` → `str w21, [Ace, #0xc]` mit `addr = IOPortTransportComponentCC::getAddress()`.

### Property-Mapping (`Endpoint::setProperties`)

```
idx = (Ace+0xc) - 1
if idx > 2 → "Error"
else jumptable @ __DATA_CONST:
  [0] "SOP"
  [1] "SOPPrime"
  [2] "SOPPrimePrime"
→ setProperty("SOPType", …)
```

| `Ace+0xc` | `SOPType` | extData Byte3 |
|-----------|-----------|---------------|
| **1** | **SOP** | `len & 0x1f` |
| 2 | SOPPrime | `0x40 \| (len & 0x1f)` |
| 3 | SOPPrimePrime | `0x80 \| (len & 0x1f)` |
| sonst | Error | Fail `Unsupported target` |

### Live HomePod

Alle sichtbaren EPs: **`SOPType = "SOP"`** → **`Ace+0xc = 1`**.

Protocol-ID-Read (offset 0, len 4, localEP 0, remoteEP 1):

```
extData = 00 00 05 04
```

(`byte2 = (1<<2)|1 = 0x05`, `byte3 = 4`)

## 2. Bus `+0x118` — Provider-Klasse (BELEGT)

### I2C-Pfad (`AppleHPMARMI2C::start`)

1. `getProperty("iicProvider")` am Provider  
2. Wenn gesetzt: `propertyMatching(key, iicProviderValue)` → `waitForMatchingService` → `safeMetaCast(…, AppleARMIICDevice::metaClass)` → **`[+0x118]`**  
3. Fallback: Provider selbst als `AppleARMIICDevice` casten  

Import (undefiniert in HPM): `__ZN17AppleARMIICDevice9metaClassE`.

`writeRegsGated` / `setI2CAddr` nutzen dann:

| Slot | Rolle (Framing) | Disc (Callsite) |
|------|-----------------|-----------------|
| **`+0x8a0`** | Transfer: `w1=2` write, `w2=1` addr-len, `[reg][payload]` | `0x4ebf` |
| **`+0x888`** | Adresse lesen (Buffer) | `0x3b4c` |
| **`+0x890`** | Adresse setzen | `0x9cf9` |

Methode bei `+0x8a0` liegt **außerhalb** AppleHPM (AppleARMIIC / Platform-I2C).

### SPMI-Pfad (`AppleHPMARMSPMI::start`)

Provider → `safeMetaCast(…, AppleARMSPMIDevice::metaClass)` → **`[+0x118]`**.

Import: `__ZN18AppleARMSPMIDevice9metaClassE`.

Andere Slots (nicht `+0x8a0`): u. a. **`+0x8e0`**, **`+0x8a8`** in `ARMSPMI::writeRegs`.

HomePod-KC enthält **`AppleHPMARMSPMI::…`**-Strings → SPMI-Pfad für dieses Gerät **wahrscheinlich**; I2C-Analyse bleibt für ARMI2C-Plattformen und als Framing-Referenz gültig.

## 3. Abgrenzung `+0x118`

| Objekt | `+0x118` |
|--------|----------|
| `AppleHPMARMI2C` / `ARMSPMI` | IIC-/SPMI-Device* |
| `IOPortTransportProtocolAppleUVDM` | `AppleHPMCommandGate*` (anderer Typ!) |

## 4. Live / UC

Unverändert: Userspace braucht `com.apple.private.AppleUVDMUserClient.access`.  
Mit `uvdmlog=7` erwartet: `extData: 0x04050000` (LE) bei Access-Read auf SOP.

## Update

Bus-Provider / HomePod DT: **`artifacts/bus_provider_phase/REPORT.md`**  
(`usbc,cd3217` → ARMI2C; `+0x8a0` = `AppleARMIICDevice::transferData`)
