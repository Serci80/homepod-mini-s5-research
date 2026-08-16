# usbliter8.zip — DFU-Nutzbarkeit (README ignoriert)

## Für HomePod mini / CPID `0x8006` direkt brauchbar

| Artefakt | Nutzen |
|----------|--------|
| `exploit.c` `t8006_config` + `t8006_create_overwrite/shellcode` | ✔ dedizierte Offsets `0x1801…` für t8006 |
| `resources/descriptors_t8006.h` | ✔ Overwrite-Descriptors |
| `resources/shellcode_t8006.h` + `handler_t8006.h` | ✔ Payload/Handler-Bytes |
| Identify: `idVendor==0x5AC && idProduct==0x1227` | ✔ bestätigt: **ohne `0x1227` kein Run** |
| `decode_usb_sn_cpid` aus USB-Serial `CPID:` | ✔ passt zu SecureROM-DFU-Serial |
| `pio_usb` Host-Stack + Boards (RP2040/RP2350) | ✔ HW-Host für Bit-Level wenn DFU da |
| `t8020_t8006_shellcode/` + `usb_req_handler/targets/t8006/` | ✔ Build-Pfade für t8006 |

## Nicht brauchbar / Blocker

| Punkt | Warum |
|-------|--------|
| Entry in SecureROM-DFU | ❌ Code **wartet** auf bereits enumeriertes `0x1227` (`usb_bus_wait_for_device` → identify) |
| BootedOS `0x12B0` / Recovery `0x1281` | ❌ Identify lehnt ab |
| PortDFU `0xF014` | ❌ nicht im Match |

## Fazit für die Forschung

Zip = **Exploit-Backend für t8006 sobald `0x1227` am Bus**.  
Bringt **keinen** Consumer-Coldboot-/Soft-Hebel für Entry. Konsistent mit SecureROM-Synthese.
