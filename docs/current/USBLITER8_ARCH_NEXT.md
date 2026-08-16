# Architektur-Skizze: USB-Host-Backend-Abstraktion

**Zweck:** usbliter8 nicht „portieren“, sondern so schneiden, dass PIO-RP-Backend austauschbar wird — ohne Exploit-Logik zu zerstören.

## Ist-Zustand (✔)

```
exploit.c ──usb_bus_execute──► usb.c (core1) ──► bus.c ──► pio_usb_*
```

`bus.h` ist bereits eine dünne Fassade; Implementierung ist hart an `pio_usb`.

## Soll-Zustand (Vorschlag)

```
exploit / identify
        │
        ▼
   usb_host_api.h     (init, reset, control_xfer, raw_setup_data, irq_guard)
        │
   ┌────┴────┐
   ▼         ▼
pio_rp     (später) alt_backend
(bus.c)    stub
```

### API-Mindestmenge (aus tatsächlicher Nutzung)

Abgeleitet aus `bus.c` + `pb_transfer`/`crazy_transfer`:

1. `host_init(cfg)`  
2. `wait_connect()` / `port_reset(hold_ms)`  
3. `ep0_open(maxpacket)`  
4. `control_xfer(setup8, data, len, in, timeout)`  
5. `raw_token_data_handshake(token, encoded, len) → handshake`  ← Race-Pfad  
6. `irq_critical_begin/end`  

Ohne (5) kein checkm8; ohne (1–4) kein Identify.

## Plan-Bewertung

| Plan | Inhalt | Gain | Risiko |
|------|--------|------|--------|
| **A** | `usb_host_api` + PIO als erstes Backend (Refactor) | Messbar, Backends später | mittel (Regression) |
| **B** | DFU-Entry-Forschung HomePod (`dfu_pid_watch`) | schaltet usbliter8 erst sinnvoll | niedrig Soft |
| **C** | Timing-Capture: zweites Gerät snifft D+/D− während crazy_transfer | kalibriert Delays empirisch | braucht HW |
| **D** | Alternativ-MCU-Spike nur wenn API steht + DFU da | sonst Spekulation | hoch |

**Auswahl jetzt:** **B parallel zu A (dünn)**. Ohne DFU ist A trotzdem wertvoll (Regressionstests auf Desk-DFU-Gerät falls vorhanden), aber B ist der HomePod-Blocker.

## Fortschritt 2026-07-16

Workcopy: `vendor/usbliter8_arch1/` (Original unangetastet).

- `bus_raw_token_data` + `pb_transfer` darauf umgestellt  
- `pio_usb_host_backend.c` implementiert `usb_host_api.h`  
- `device_identify.c` portabel über `usb_host_control_xfer`  
- Race: `crazy_transfer` / `fcall_crazy_transfer` / `push_base` / `reset_dma_buf` → `usb_host_raw_token_data` via `usb_host_bind_bus`  
- `main.c` Boot: `usb_host_system_start` / `usb_host_system_reset_ep0`  
- Alt-Backend-Contract: `docs/USBLITER8_ALT_BACKEND_CONTRACT.md`  
- Mac: `host_api_contract_test` PASS  
- H-DFU-4 Soft+Restore negativ → `docs/H_DFU4_CONSUMER_DFU.md`  
- HomePod-Live weiter **BLOCKED** (kein `0x1227`)

### Offen
1. Desk-DFU Regression (nicht HomePod)  
2. Residual `bus_t` nur noch innerhalb Race-Helfern (via `usb_host_bus`)
