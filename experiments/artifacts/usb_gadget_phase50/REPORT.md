# Phase 5 – USB Gadget Enable (Summary)

Vollbericht: [`docs/USB_GADGET_ENABLE_PHASE50.md`](../../docs/USB_GADGET_ENABLE_PHASE50.md)

**Wer enabl’t den Gadget?**  
`AppleUSBCController` (Daten-Freigabe) → `AppleT8006USBPhy` → `AppleSynopsysOTGDevice`/`IOUSBDeviceController` (**`going on bus`**) → `AppleUSBDeviceMux`+`NCM`.

**Warum nie Connect?** Kein Soft-Connect am Pod → Host XHCI ConnectCount=0. Mux/NCM sind nicht der Enabler.
