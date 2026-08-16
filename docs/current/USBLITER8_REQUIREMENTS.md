# usbliter8 — Technische Anforderungen (aus Quellcode)

**Stand:** 2026-07-16  
**Methode:** ausschließlich Code/Build/Boards/pio_usb/exploit — **kein** Projekt-README gelesen.  
**Labels:** ✔ bestätigt · ⚠ wahrscheinlich · ❓ unbekannt · ❌ widerlegt

---

## 1. Was das Projekt ist (✔)

Firmware für Raspberry-Pico-Klasse als **USB-Full-Speed-Host**, der Apple-Geräte im **DFU** (`VID 0x05AC`, `PID 0x1227`) erkennt und einen **checkm8-artigen** Overwrite/Shellcode-Pfad fährt.

Identifikation über USB-String-Serial mit `CPID:` (`exploit.c` `decode_usb_sn_cpid`, `device_identify_internal`).

Unterstützte CPIDs im Switch (`exploit_run`):

| CPID | Pfad | Hinweis im Code |
|------|------|-----------------|
| `0x8020` | `t8020_t8006_exploit_run` | A12-Klasse |
| `0x8006` | `t8020_t8006_exploit_run` | **gleicher Pfad**, eigene Offsets/Payloads |
| `0x8030` | `t8030_exploit_run` | unter `#if PICO_RP2040` Warnung „not currently supported … trying anyway“ |

✔ **Bridge zur HomePod-Forschung:** HomePod mini = `AudioAccessory5,1` / CPID **`0x8006`**. usbliter8 hat dafür dedizierte Config (`t8006_config`, Offsets `0x1801…`).  
✔ HomePod-Matrix: DFU-PID **`0x1227` wurde auf diesem Gerät nie beobachtet** (`docs/USB_BOOTEDOS.md`). Ohne DFU greift usbliter8 nicht — unabhängig vom MCU.

---

## 2. Architektur (✔)

```
Core 0 (main / exploit_run / identify)
    │ multicore_fifo CMD
    ▼
Core 1 (usb_task) ──► bus_* ──► pio_usb_host (PIO TX/RX/EOP + DMA TX)
```

- `usb_start()` → `multicore_launch_core1(usb_task)` (`usb.c`)
- Exploit-Logik läuft als `usb_bus_execute(func)` **auf Core 1** (USB-Kontext)
- Rohpakete: `pb_transfer` deaktiviert IRQs, Token+Data, Handshake (`exploit.c`)

---

## 3. Tatsächlich genutzte Silicon-Eigenschaften

### Pflicht (ohne das bricht der Stack) — ✔

| Eigenschaft | Beleg | Warum |
|-------------|-------|--------|
| **PIO ≥ 3 State Machines** (TX, RX, EOP) | `pio_usb_configuration.h` Defaults SM 0/1/2 | USB FS Bitbang, nicht nativer Host-Controller |
| **sys_clk Vielfaches von 12 MHz** | `main.c` Kommentar; `usb_tx.pio` clkdiv 48/6 MHz | PIO-USB-Timing |
| **DMA für USB-TX** | `PIO_USB_DMA_TX_DEFAULT` | TX-FIFO speisen |
| **Dual-Core + FIFO** | `usb.c` multicore | Host-Stack isoliert von Exploit-Orchestrierung |
| **IRQ kurz aus während Token/Data** | `pb_transfer` `save_and_disable_interrupts` | Race-Fenster für checkm8 |
| **Code/CRC in SRAM (`__not_in_flash`)** | pio_usb + crc + exploit hot paths | XIP/Cache-Jitter vermeiden |
| **GPIO D+/D− Bitbang** | Board `PIO_USB_DP_PIN_DEFAULT` | Eigener PHY-Pfad, nicht Pico-USB-Device-Port allein |

### RP2350-spezifisch im Code — ✔ / ⚠

| Punkt | Label | Beleg |
|-------|-------|-------|
| Default-Takt **156 MHz** vs RP2040 **120 MHz** | ✔ | `main.c` `set_sys_clock_khz` |
| Explizite Warnung: RP2040 reliability „not the best“ → „switch to RP2350“ | ✔ | `main.c` |
| t8006 Inter-ACK-Delay: RP2350 **20 µs**, RP2040 **10 µs** | ✔ | `t8006_config` |
| t8020 Delay: RP2350 **10 µs**, RP2040 **5 µs** | ✔ | `t8020_config` |
| T8030 unter RP2040: Warnung, Versuch trotzdem | ✔ | `exploit_run` |
| RP2350-E9 Pad-Errata Workarounds in pio_usb | ✔ | `pio_usb_ll.h` `#ifdef PICO_RP2350` |
| Pico1 Board: **Release** statt MinSizeRel („breaks usb_task“) | ✔ | `boards/pico.cmake` |

### Nicht zwingend RP2350 — ✔ / ⚠

| Aussage | Label |
|---------|-------|
| RP2040 ist im Build/Board-Set vorgesehen (`boards/pico.cmake`, `adafruit_feather_rp2040.cmake`) | ✔ |
| „RP2350 ist die einzige mögliche MCU-Familie überhaupt“ | ❌ widerlegt durch RP2040-Boardfiles + `#elif PICO_RP2040` |
| „RP2350 ist für zuverlässigen Betrieb empfohlen / besser getunt“ | ✔ (Warnung + Delay-Tabellen + Takt) |
| Ob ohne PIO (z. B. nur HW-USB-Host) checkm8-Races möglich sind | ❓ — Codepfad existiert nicht; bräuchte neues Backend |

---

## 4. Anforderungsmodell (abgeleitet)

```
Benötigt:
  (A) USB-FS-Host mit Bit-Level-Kontrolle (SOF/Token/Data/Handshake Timing)
  (B) Deterministische µs-Skala zwischen Transfers (crazy_transfer sleep_us)
  (C) Isolierter USB-Kontext (hier: Core1)
  (D) Payload/Offset-Tabellen pro CPID (Software)

Bevorzugt / Reliability:
  (E) Höherer sys_clk (156 vs 120) bei gleichem 12-MHz-Raster
  (F) Per-CPID Delay-Kalibrierung (bereits im Code)
  (G) Vermeidung aggressiver Size-Opt (RP2040 MinSizeRel bricht)

Nicht belegt als Silicon-Muss:
  (H) RP2350 Hazard3 / Secure Boot / PIO2 extras jenseits E9-Workaround
```

**Antwort auf die Leitfrage:**

> Ist RP2350 wirklich zwingend notwendig?

**❌ Als absolute Hardware-Pflicht: nein** (RP2040 wird gebaut und bedient dieselben PIO/DMA/Dual-Core-Pfade).  
**✔ Als Reliability-/Tuning-Ziel: ja, laut Projektwarnung und Delay-Splits** — besonders relevant für Race-Exploits und T8030.

> Können dieselben Eigenschaften durch andere Hardware bereitgestellt werden?

**⚠ wahrscheinlich ja**, wenn die Plattform liefert: programmierbares I/O oder gleichwertig bitgenaues FS-Host-Timing + DMA + niedrige Interrupt-Latenz + dual execution context.  
**❓** Konkrete Alternativen (ESP32-S3 OTGP, i.MX RT, FPGA ULPI, Linux gadget+raw) sind **nicht** im Tree — nur ableitbar, nicht gemessen.

---

## 5. Bezug HomePod (LUNA) — ohne Reset der Forschung

| Bekannt (LUNA) | usbliter8 |
|----------------|-----------|
| CPID `0x8006` | ✔ Payload vorhanden |
| USB `0x12B0` BootedOS, `0x1281` Recovery | Exploit verlangt **`0x1227` DFU** |
| DFU nie gesehen | **Blocker** für Live-Validierung |
| Soft EnterRecovery ok, Soft-Exit oft fail | Recovery ≠ DFU |

Nächster Forschungshebel (Leitfrage usbliter8, 2026-07-16):

1. ~~DFU Soft / Restore~~ → NEGATIV  
2. ~~H-IPSW-1/1b/1c~~ → Consumer-Wired-Policy dokumentiert (orthogonal zu DFU)  
3. **Property Matrix** → `docs/USBLITER8_PROPERTY_MATRIX.md` ✔  
4. **ARCH-1** Null-Backend + Mac-Contract-Test ✔ → next: identify auf `usb_host_*`  
5. H-PROP-1 Fremdhost → **BLOCKED** (keine HW)  
6. Live usbliter8 am HomePod → **BLOCKED** bis `0x1227`  

---

## 6. Offene Fragen (nur neue)

1. ❓ Wie erzwingt man `0x1227` am HomePod mini (nicht Recovery `0x1281`)?  
2. ❓ Sind die t8006-Delays (10/20 µs) für *dieses* Exemplar kalibriert oder generisch?  
3. ❓ Reicht ein RP2040 bei 120 MHz für t8006 reproduzierbar, wenn DFU da ist?  
4. ❓ Kann ein zweiter Pico als USB-Sniffer den crazy_transfer-Race visualisieren?  
