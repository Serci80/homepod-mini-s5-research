# DeviceTree — HPM / Ace-Bezug (b520ap)

**Quelle:** IPSW `Firmware/all_flash/DeviceTree.b520ap.im4p` → decodiert `artifacts/bus_provider_phase/dtree_full.txt`  
**Model:** AudioAccessory5,1 · target-sub-type B520AP · **FAKT**

## Knoten `i2c3` / `hpm`

```
i2c3:
  device_type: i2c
  compatible: i2c,t8006 / i2c,s5l8940x / iic,soft
  hpm:
    compatible: "usbc,cd3217"      # FAKT — Ace2-Familie
    hpm-class-type: 0
    usbc-fw-personality: "HPM,24"  # FAKT
    usbc-flash-update: 1           # FAKT — Update-Fähigkeit signalisiert
    reg / interrupts: …
```

## Mapping AP-Treiber (KC + Bus-Provider-Phase)

| DT compatible | IOKit-Klasse | Label |
|---------------|--------------|-------|
| `usbc,cd3217` | `AppleHPMARMI2C` | FAKT |
| (SPMI-Varianten) | `AppleHPMARMSPMI` | FAKT in KC; **nicht** HomePod-HPM-Pfad |

## Was DT **nicht** liefert

- Kein Firmware-Dateiname / Digest für Ace-ROM  
- Kein Verweis auf IPSW-`im4p` für CD3217  
- Inhalt von `HPM,24`-Personality: **UNBEKANNT** ohne weitere RE
