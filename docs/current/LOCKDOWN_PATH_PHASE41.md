# Lockdown Path – Phase 4.1

## Kernbefund

**Live (2026-08-02):** HomePod = nur **AppleUVDM** auf USB-C/CC (`PID 0x7700`), **kein** USB-`0x12B0`, **kein** usbmux-Gerät, **kein** Lockdown.

**Historisch (2026-07-22):** derselbe Pod = volles BootedOS **`0x12B0`** mit IF0-Mux + Lockdown + Dual-NCM (**BELEGT**, H-BOOT-014).

→ `AMDeviceEnterRecovery` scheitert **nicht** primär an Pairing oder UVDM, sondern am **fehlenden USB-Multiplexor-Kanal**.

Detail: [`artifacts/lockdown_phase41/REPORT.md`](../artifacts/lockdown_phase41/REPORT.md)

---

## Zwei Ebenen (nicht verwechseln)

| Ebene | IOKit | PID | Lockdown? |
|-------|-------|-----|-----------|
| PD/CC AppleUVDM | `IOPortTransportProtocolAppleUVDM` | **0x7700** | **nein** |
| USB BootedOS | `IOUSBHostDevice` | **0x12B0** | **ja** (IF0→usbmux) |

Recovery-Trigger bleibt: Mux → Lockdown `EnterRecovery` → **0x1281** (Phase 3.2).

---

## Abschluss

1. **Warum EnterRecovery nicht?** Kein MobileDevice-Attach — nur UVDM.  
2. **Fehlt?** USB-`0x12B0` + IF0 Multiplexor.  
3. **Offiziell herstellbar?** Ja, wenn BootedOS-USB wieder enumeriert (Consumer; kein Bypass).  
4. **Letzte Hürde vor Soft-Recovery?** Ja — der Lockdown/usbmux-Kanal (nach Rückkehr von `0x12B0`).  
5. **Nächster Test:** Observational Watch auf `0x12B0` + `idevice_id`; kein Write.

Kennzeichnung: Aussagen im REPORT mit **BELEGT** / **STARKE INFERENZ** / **HYPOTHESE** / **UNBEKANNT**.
