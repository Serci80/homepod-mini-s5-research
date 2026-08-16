# Boot Timeline — HomePod mini USB→Service

**Status:** Messung erfordert Operator (USB trennen/reconnect)
**Erzeugt:** 20260710_155722 (UTC)

## Anleitung

```bash
chmod +x tools/boot_timeline_capture.sh
./tools/boot_timeline_capture.sh
```

## Meilensteine (Ziel-Schema)

| Meilenstein | Beschreibung |
|-------------|--------------|
| T0 | Operator-Marke unmittelbar nach Reconnect |
| USB_Enumeration | `ioreg` HomePod present |
| AppleUSBHostiOSDevice | IOService match |
| NCM_Interface | en11 oder en12 active |
| remotectl_ncm | `ncm-1` in list |
| CoreDevice_available | devicectl paired available |

Alle Δt in **Millisekunden** relativ zu T0.

**Bisher:** Kein automatisierter Reconnect-Lauf in dieser Session — Rohdaten nach `./tools/boot_timeline_capture.sh` hier ergänzen.

