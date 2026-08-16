# USB Enumeration Root Cause – Phase 4.2

## Root Cause (kurz)

**USB2/USB3-Transports am Mac-Port sind nicht Active** (`TransportsActive` = nur `CC`), obwohl sie provisioniert und als Host „Ready/Authorized“ sind.  
XHCI: **ConnectCount = 0** → kein `IOUSBHostDevice` → kein usbmux-Gerät.

Vollbericht: [`artifacts/usb_enum_phase42/REPORT.md`](../artifacts/usb_enum_phase42/REPORT.md)

## Neu vs. Phase 4.0

Phase 4.0: fehlender UVDM-Client.  
Phase 4.2: **USB-Enum bricht auf IOPort-Transport-Ebene ab** — bevor MobileDevice überhaupt relevant wird.

## Nächster Schritt

Anderes **Datenkabel**/Port; Erfolg = `TransportsActive` enthält USB2/USB3 **und** XHCI ConnectCount ≥ 1 **und** PID `0x12B0`.
