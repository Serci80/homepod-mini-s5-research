# Mac-Host ohne Pico — Ergebnis

**Run:** `20260716_210559_t8006_mac_host_no_pico`

## Ausgeführt
| Schritt | Ergebnis |
|---------|----------|
| Gate | `0x12B0` BootedOS → BLOCKED |
| `irecovery -q` | Unable to connect (kein DFU) |
| pyusb am Mac | Gerät offen, Device-Descriptor gelesen |
| Descriptor | `idVendor=0x05AC` `idProduct=0x12B0` (nicht `0x1227`) |

## Verdict
**Pico ist nicht der Blocker.** Mac-USB-Host erreicht denselben Zustand: HomePod = BootedOS-Composite, nicht SecureROM-DFU.

checkm8-Klasse (crazy_transfer / Overwrite) **nicht** gestartet — würde gegen falschen USB-Mode laufen und ist ohne `0x1227` sinnlos. Kein neues Exploit-PoC geschrieben.
