# MAC-USB-AUDIT-001 — Kurzfassung

Vollbericht: [`docs/MAC_USB_AUDIT_001.md`](../../docs/MAC_USB_AUDIT_001.md)

**Verdict:** Kein nachweisbarer dauerhafter Mac-USB-/Finder-Stack-Schaden durch HomePod-Forschung oder `macvdmtool`.

**Härtester Gegenbeleg:** Nach Reboot 21:06 enumeriert Live-HomePod `0x12B0` (UDID `…<REDACTED_DEVICE_ID>…`, „<DEVICE_NAME>“, audioOS 26.6) mit Mux/`ideviceinfo`. Forschungsunit war `…<DEVICE_ID_FRAGMENT_REDACTED>…`.

**Host:** macOS 26.2 (25C56), SIP on, keine boot-args, usbmuxd stock.
