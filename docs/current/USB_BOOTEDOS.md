# USB BootedOS

> **Kanonische Referenz aller USB-Zustände:** [`docs/H-BOOT-004_USB_STATE_REFERENCE.md`](H-BOOT-004_USB_STATE_REFERENCE.md)

## Erkennung (BootedOS)

- Vendor: `0x05AC` (Apple)
- Product ID BootedOS: **`0x12B0`**
- Product String: typisch „HomePod“
- Interfaces: u. a. USB Multiplexor + NCM (Netzwerk über USB)

## Experimentell bestätigte PIDs (dieses Gerät)

| PID | Bedeutung | Bestätigt |
|-----|-----------|-----------|
| `0x12B0` | BootedOS | JA |
| `0x1281` | Recovery Mode | JA |
| `0x12AC` | RestoreOS (Finder-Restore) | JA |
| `0x1227` | SecureROM DFU | NEIN |

## Hinweise

- Orange LED kann auch bei BootedOS `0x12B0` auftreten (separates Thema; nicht DFU).
- LED aus ist mit Recovery `0x1281` vereinbar.
- DFU-PID wurde auf diesem Gerät nie beobachtet.
