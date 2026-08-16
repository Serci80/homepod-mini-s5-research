# usbliter8 — Property Matrix (Leitfrage)

**Methode:** nur Quellcode/Build/Boards — kein README.  
**Stand:** 2026-07-16

## Antwort kompakt

| Frage | Urteil |
|-------|--------|
| Ist **RP2350 absolut zwingend**? | ❌ **nein** — RP2040-Boards (`pico.cmake`, `adafruit_feather_rp2040.cmake`) sind First-Class im Tree |
| Ist RP2350 für **Zuverlässigkeit** bevorzugt? | ✔ **ja** — `main.c` Warnung + 156 MHz + längere Delays + E9-Workarounds |
| Was ist die **harte** Eigenschaft? | ✔ Bit-genaues **USB-FS-Host**-Timing (PIO Bitbang) + IRQ-freie Race-Fenster + DMA-TX + Dual-Core-Isolation |
| HomePod-Validierung jetzt? | ❌ **BLOCKED** — kein Consumer-`0x1227` (Soft+Restore negativ) |

---

## Pflicht-Eigenschaften (ohne = Stack bricht)

| ID | Eigenschaft | Beleg | Portabel? |
|----|-------------|-------|-----------|
| P1 | USB FS Host, Bit-Level Token/Data/Handshake | `bus_raw_token_data` / `pb_transfer` → `pio_usb_bus_send_token` + `usb_transfer` + `wait_handshake` | ⚠ jedes Backend mit gleichem Timing |
| P2 | ≥3 PIO SMs (TX/RX/EOP) *oder äquivalent* | `pio_usb` SM 0/1/2 | ❌ nicht PIO-frei ohne neues Backend |
| P3 | `sys_clk` Vielfaches von 12 MHz | `main.c` Kommentar + clkdiv | ✔ wenn Backend eigenes Timing hat |
| P4 | DMA speist TX | `PIO_USB_DMA_TX_DEFAULT` | ⚠ oder CPU-Poll mit Jitter-Risiko |
| P5 | Dual execution context (Core1 USB) | `usb.c` `multicore_launch_core1` | ⚠ Thread/IRQ-Priorität möglich |
| P6 | IRQ mask während Race | `save_and_disable_interrupts` in `bus_raw_token_data` | ✔ |
| P7 | Hot path nicht aus XIP | `__not_in_flash` / `__not_in_flash_func` | ⚠ SRAM/ITCM |
| P8 | D+/D− GPIO Bitbang Pins | `PIO_USB_DP_PIN_DEFAULT` boards | ✔ pinmux |

## Tuning (bricht nicht Build, verändert Race-Erfolg)

| ID | Eigenschaft | RP2040 | RP2350 | Label |
|----|-------------|--------|--------|-------|
| T1 | sys_clk | 120 MHz | 156 MHz | ✔ `main.c` |
| T2 | t8006 inter-ACK delay | 10 µs | 20 µs | ✔ `exploit.c` config |
| T3 | t8020 delay | 5 µs | 10 µs | ✔ |
| T4 | Build type | **Release** Pflicht (MinSizeRel bricht `usb_task`) | MinSizeRel ok | ✔ boards |
| T5 | E9 pad workaround | — | `#ifdef PICO_RP2350` in `pio_usb_ll.h` | ✔ |
| T6 | T8030 | Warnung, Versuch | bevorzugt | ✔ |

## Alternativ-Hardware (abgeleitet, nicht gemessen)

Ein Ersatz-Backend muss **P1+P6** liefern; P2–P5/P7/P8 können anders implementiert sein.

| Plattform | P1 Bit-Level | P5 Isolation | Status |
|-----------|--------------|--------------|--------|
| RP2040 + PIO | ✔ im Tree | ✔ | ✔ supported, reliability ⚠ |
| RP2350 + PIO | ✔ | ✔ | ✔ preferred |
| MCU mit HW-USB-Host only | ❓ Control-Xfer ja, crazy_transfer ❓ | ⚠ | kein Codepfad |
| FPGA ULPI/FS PHY | ⚠ möglich | ⚠ | nicht im Tree |
| ESP32-S3 OTGP | ❓ | ⚠ | nicht im Tree |

---

## ARCH-1 Stand

Workcopy `vendor/usbliter8_arch1/`:

| Item | Status |
|------|--------|
| `usb_host_api.h` + PIO backend | ✔ |
| `bus_raw_token_data` / `pb_transfer` | ✔ |
| `device_identify.c` via `usb_host_*` | ✔ |
| Race-Pfad `crazy_transfer` → `usb_host_raw_token_data` | ✔ |
| `device_identify` → `usb_host_run_job` | ✔ |
| Exploit-Entry → `usb_host_run_job` | ✔ |
| `cfg.dp_pin` → `bus_init` / `usb_bus_set_dp_pin` | ✔ |
| `main.c` → `usb_host_system_*` | ✔ |
| Mac contract test (identify + dp_pin + boot) | ✔ PASS |
| Race/T8030 ohne direktes `bus_t` in Exploit | ✔ |
| Desk-DFU Regression | ❌ BLOCKED (kein Gerät) |

**Nächster Gain:** NCM→NWPath Userspace-Brücke — **kein** HomePod ohne `0x1227`. Alt-Backend: `docs/USBLITER8_ALT_BACKEND_CONTRACT.md`.

Orthogonal: IPSW — `HostAttached` = AppleUSBDeviceNCM (1g). usbliter8 braucht weiter `0x1227`.
