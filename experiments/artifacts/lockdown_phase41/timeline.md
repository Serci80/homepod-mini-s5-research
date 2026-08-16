# Timeline – Wann erscheint Lockdown?

## Chronologie (Gerätezustände)

| Phase | Ereignis | Lockdown/usbmux? | Label |
|-------|----------|------------------|--------|
| T0 | Power an, PD-Negotiation | nein | **STARKE INFERENZ** |
| T1 | AppleUVDM auf CC (`0x7700`, Product HomePod) | nein | **BELEGT** (live) |
| T2a | USB-Gadget noch nicht / nicht mehr als HostDevice | nein — **aktueller Live-Zustand** | **BELEGT** |
| T2b | USB-Enum BootedOS `0x12B0` + IF0 Mux | **ja** — usbmux listet Gerät | **BELEGT** (H-014) |
| T3 | Dual-NCM up → RSD/CoreDevice/Bonjour | Lockdown parallel über Mux; RSD über NCM | **BELEGT** |
| T4 | Pairing/TrustedHost (Session) | GetValue oft schon; EnterRecovery braucht Session | **STARKE INFERENZ** |
| T5 | `AMDeviceEnterRecovery` | Trigger; danach Mux typisch weg | **BELEGT** |
| T6 | USB `0x1281` Recovery | usbmux/Lockdown typisch **nein**; irecovery ja | **BELEGT** |
| T7 | Restore mid `0x12AC` | Restore-Protokoll, nicht normales Lockdown | **BELEGT** |
| T8 | zurück `0x12B0` | Mux/Lockdown wieder möglich | **BELEGT** |
| — | Soft → `0x1227` DFU | nicht aufgetreten | **BELEGT** Negativ |

## Host-seitige Beobachtungen

| Zeitpunkt | Beobachtung | Quelle |
|-----------|-------------|--------|
| 2026-07-22 ~18:00 | `0x12B0`, IF0–4, ideviceinfo, usbmux USB | H-BOOT-014 |
| 2026-07-11+ | EnterRecovery → `0x1281` bestätigt | RECOVERY_CONFIRMED |
| 2026-07-16 | Restore-Watch `0x12B0→0x1281→0x12AC→0x12B0` | H-BOOT-004 / G3 |
| 2026-08-02 ~21:00 | nur UVDM `0x7700`; IOUSB leer; idevice_id fail | Phase 4.1 live |

## Interpretation

```
AppleUVDM sichtbar  ⇏  Lockdown verfügbar
0x12B0 + IF0 Mux    ⇒  Lockdown-Pfad möglich
```

Der Sprung T1→T2b (USB-Gadget startet) ist die **fehlende Voraussetzung** im Live-Zustand. Ursache geräteseitig (Bootstadium, USB-Data nicht enabled, Kabel/Port): **UNBEKANNT** im Detail; Effekt hostseitig: **BELEGT**.
