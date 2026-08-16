# BootedOS-Baseline (Referenz)

Quelle: `docs/STARTING_STATE_AND_USB_IDS.md` §3.2 — AudioAccessory5,1, lokal bestätigt.

| Feld | Erwarteter BootedOS-Wert |
|------|--------------------------|
| Modell | HomePod mini |
| ProductType | AudioAccessory5,1 |
| CoreDevice State | available (paired) |
| USB VID:PID | 0x05AC:0x12B0 |
| USB Product | HomePod |
| USB bcdDevice | 0x0501 / 5.01 |
| USB-Version | 2.10 |
| Geschwindigkeit | High Speed / 480 Mbps |
| Konfiguration | Apple Mobile Device + NCM |
| Interfaces | Apple USB Multiplexor; NCM Control/Data (zweimal) |
| ECID (hex) | <YOUR_ECID> |
| Location ID | 0x01100000 |

Abweichungen (fehlendes NCM/Multiplexor, anderer PID/Product) deuten auf Mode-Wechsel hin.
