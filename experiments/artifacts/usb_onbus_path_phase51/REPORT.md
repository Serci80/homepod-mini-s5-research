# Official path back to `going on bus`

Vollbericht: [`docs/USB_ONBUS_OFFICIAL_PATH.md`](../../docs/USB_ONBUS_OFFICIAL_PATH.md)

**Sollkette:** `SSPS`→MaxPower → UFP/USB-Device → `usbDataConnect(true)` → reprobe → `ForceOffBusDisable?` → **`goOnBus`**.

**Primärer Re-Entry ohne Mux:** Power-Cycle / Kaltboot. iBoot/restoreOS danach, nicht vorher über CC-only.
