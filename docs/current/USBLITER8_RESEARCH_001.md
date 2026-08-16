# USBLITER8-RESEARCH-001

**Titel:** Vollständige Quellcode-Analyse von `usbliter8.zip`  
**Quelle:** `/Users/<USER>/Desktop/usbliter8.zip` (Archive 2026-07-16; Inhalt datiert 2026-07-12)  
**Extrakt (ohne `.git`/`__MACOSX`):** `artifacts/usbliter8_research_001/src/`  
**Methode:** Nur Analyse — keine Codeänderungen, kein Flash, kein Exploit-Lauf.  
**Datum Bericht:** 2026-08-05  

Label: **BESTÄTIGT** = direkt im ZIP-Quellcode/README · **INFERENZ** · **HYPOTHESE** · **UNBEKANNT**

---

## Executive Summary

`usbliter8` ist eine **RP2350-/RP2040-Firmware**, die als **USB-Full-Speed-Host** (PIO-Bitbang) ein Apple-Gerät im **SecureROM-DFU** (`VID 0x05AC`, `PID 0x1227`) erkennt und einen **tethered Bootrom-Exploit** (checkm8-Familie / „crazy“ SETUP-Race) ausführt.

**Für CPID `0x8006` (S5 / t8006) existiert bereits ein vollständiger Exploit-Pfad** inkl. eigener Overwrite-Gadgets, Shellcode-, Handler- und Descriptor-Blobs sowie ROM-Offsets — **BESTÄTIGT** in `exploit.c` / `resources/*_t8006.h` / `t8020_t8006_shellcode/targets/t8006/`.

Im gesamten ZIP gibt es **keine** Strings `HomePod`, `AudioAccessory`, `b520` — die Auswahl ist **CPID-basiert**, nicht Produkt-basiert — **BESTÄTIGT**.

Die entscheidende praktische Hürde für HomePod mini ist daher **nicht** „fehlt t8006-Support im Tool“, sondern: **(1)** stabiler SecureROM-DFU `0x1227`, **(2)** elektrischer USB-FS-Host-Pfad (USB-C D+/D− statt Lightning), **(3)** Timing/Kalibrierung auf diesem Exemplar.

---

## 1. Architektur

### 1.1 Schichten

```
┌─────────────────────────────────────────────────────────┐
│ Host-PC (optional)                                      │
│  usbliter8ctl (Python/pyusb) — nur NACH PWND DFU        │
│  demote / boot raw iBoot via Custom DFU-Requests 7/8    │
└──────────────────────────▲──────────────────────────────┘
                           │ USB DFU 0x1227 (nach Exploit)
┌──────────────────────────┴──────────────────────────────┐
│ RP2350/RP2040 Firmware (usbliter8 UF2)                  │
│  main.c     Boot, Clock, LED, Auto/Shell                │
│  usb.c      Core1-Task + FIFO-Kommandos                 │
│  bus.c      PIO-USB Host API-Wrapper                    │
│  exploit.c  Identify + crazy_transfer + SoC-Pfade       │
│  led.c      Status-LED                                  │
│  pio_usb/   USB FS Host Bitbang (D+/D− GPIO)            │
└──────────────────────────▲──────────────────────────────┘
                           │ USB FS Host (PIO)
┌──────────────────────────┴──────────────────────────────┐
│ Apple SoC SecureROM DFU gadget (PID 0x1227)             │
│  CPID aus USB-Serial: 8020 / 8006 / 8030                │
└─────────────────────────────────────────────────────────┘
```

**BESTÄTIGT** aus `main.c`, `usb.c`, `bus.c`, `exploit.c`, `usbliter8ctl`, `README.md`.

### 1.2 Dual-Core-Modell

| Core | Rolle | BESTÄTIGT |
|------|-------|-----------|
| Core0 | `main`, Identify-Orchestrierung, `usb_bus_execute` FIFO | `usb.c`/`main.c` |
| Core1 | `usb_task`: `bus_init`, wait, reset/EP0, Exploit-Callback | `usb.c` |

Alle echten PIO-USB-Transfers laufen auf Core1; Core0 stößt nur Kommandos an — **BESTÄTIGT**.

### 1.3 Host-Komponente

`usbliter8ctl` ist **kein** Teil des Exploits. Es spricht erst Geräte mit `PWND:[…]` im Serial an (`CUSTOM_DEMOTE=7`, `CUSTOM_BOOT=8`, plus DFU_DNLOAD/ABORT) — **BESTÄTIGT**.

---

## 2. Dateistruktur (ZIP)

| Pfad | Zweck |
|------|-------|
| `main.c` | Einstieg, Clock, Auto-/Shell-Mode |
| `usb.c` / `usb.h` | Multicore-USB-Task |
| `bus.c` / `bus.h` | Reset, EP0, Control-Xfer |
| `exploit.c` / `exploit.h` | Identify + Exploit |
| `led.c` / `led.h` / `log.h` | UI/Logging |
| `pio_usb/` | PIO USB Host/Device Library |
| `resources/descriptors_t80{20,06}.h` | ROM-Descriptor-Restore-Blobs |
| `resources/shellcode_t80{20,06,30}.h` | gepflanzte Shellcodes |
| `resources/handler_t80{20,06,30}.h` | USB-Request-Handler-Blobs |
| `t8020_t8006_shellcode/` | ASM-Quellen + `targets/t8020|t8006` Offsets |
| `t8030_shellcode/` | A13-Pfad-Quellen |
| `usb_req_handler/` | Handler-C-Quelle + per-CPID Offsets |
| `boards/*.cmake` | Boardname, D+-Pin, LED |
| `usbliter8ctl` | Post-Pwn Python-Tool |
| `CMakeLists.txt`, `build_release.sh`, `pico_sdk_import.cmake` | Build |
| `README.md` | Hardware/Usage (A12, S4/S5, A13) |

---

## 3. Callgraph: `main()` → Exploit

```
main()
 ├─ set_sys_clock_khz(156000 RP2350 | 120000 RP2040)
 ├─ led_init(); sleep_ms(2000)          // „HUGE impact on reliability“
 ├─ usb_start()                         // launch core1 usb_task
 ├─ usb_bus_init()           → bus_init(pio_usb_host_init)
 ├─ usb_bus_wait_for_device()→ bus_wait_for_connect
 ├─ usb_bus_reset_open_ep0() → close; reset(20ms); open EP0 mps=64
 └─ WITH_AUTO_MODE ? do_auto() : do_shell()
        │
        └─ exploit_run()
             ├─ device_identify(&cpid,&pwnd)
             │    └─ usb_bus_execute(device_identify_internal)
             │         ├─ GET_DESCRIPTOR Device (0x80/0x06/0x0100) timeout 100ms
             │         │    require VID=0x05AC PID=0x1227 else fail
             │         ├─ GET_DESCRIPTOR String iSerial (preflight 2 B, then full)
             │         ├─ decode CPID: from "CPID:XXXX"
             │         └─ pwnd := serial contains " PWND:["
             ├─ if pwnd → return -2
             ├─ sleep_ms(60)
             ├─ switch(cpid):
             │    0x8020|0x8006 → t8020_t8006_exploit_run
             │    0x8030        → t8030_exploit_run
             │    else fail
             ├─ usb_bus_execute(func, &cpid, 3s timeout)
             │    └─ [t8006] create_overwrite; create_shellcode
             │         crazy_transfer(overwrite, ov_size/4)  // SETUP+DATA0 races
             │         sleep_ms(5)
             │         crazy_transfer(shellcode, shc_size/4)
             │         sleep_ms(486)
             ├─ usb_bus_reset_open_ep0()
             └─ device_identify again; require pwnd==true → SUCCESS
```

**BESTÄTIGT** Zeile-für-Zeile in `main.c` / `exploit.c` / `usb.c` / `bus.c`.

### Innerer Race-Kern (`crazy_transfer` / `pb_transfer`)

```
crazy_transfer(buf, n_iter):
  while n_ack < n_iter:
    encode DATA0 packet with 4-byte pattern = buf[n_ack]
    pb_transfer(SETUP token + encoded data):
      save_and_disable_interrupts()
      pio_usb_bus_send_token(SETUP, addr, ep0)
      pio_usb_bus_usb_transfer(encoded)
      wait_handshake() → ACK / timeout / other
      restore_interrupts()
    sleep_us(crazy_delay)   // t8006: 20µs @RP2350, 10µs @RP2040
```

Das ist **kein** normkonformes Control-Transfer-Protokoll, sondern absichtlich „kaputte“/racy SETUP+DATA-Folgen gegen den Apple-USB-Controller im SecureROM — **BESTÄTIGT** (Code + README: „very low level bug of the USB controller“).

---

## 4. USB-Protokoll (Host → Gerät)

### 4.1 Normale Control Transfers (Identify / Cleanup)

| Zweck | bmReq | bReq | wValue | wIndex | wLength | Dir | Timeout | Ort |
|-------|-------|------|--------|--------|---------|-----|---------|-----|
| Get Device Descriptor | `0x80` | `0x06` | `0x0100` | 0 | 18 | IN | 100 ms | `device_identify_internal` |
| Get String (len) | `0x80` | `0x06` | `0x0300\|iSN` | 0 | 2 | IN | 100 ms | ditto |
| Get String (full) | `0x80` | `0x06` | `0x0300\|iSN` | 0 | 2+len | IN | 100 ms | ditto |
| DFU_ABORT (nur T8030-Pfad) | `0x21` | `0x06` | 0 | 0 | 0 | OUT | 100 ms | `t8030_exploit_run` |

Gate: `idVendor==0x5AC && idProduct==0x1227` — sonst Abbruch — **BESTÄTIGT**.

### 4.2 „Crazy“ Transfers (Exploit)

| Element | Wert | Label |
|---------|------|-------|
| Token | `USB_PID_SETUP` (bzw. OUT bei `reset_dma_buf` T8030) | BESTÄTIGT |
| Data PID | meist `USB_PID_DATA0`; T8030 reset: `DATA1` | BESTÄTIGT |
| Payload | 4 Bytes (Pattern aus Overwrite-/Shellcode-Buffer) | BESTÄTIGT |
| Encoding | SYNC+PID+payload+CRC16 → `pio_usb_ll_encode_tx_data` | BESTÄTIGT |
| IRQ | kurz disabled während Token+Data+Handshake | BESTÄTIGT |
| Erfolgskriterium Schleife | `n_ack` erreicht Ziel (`ov_size/4` bzw. `shc_size/4`) | BESTÄTIGT |
| Fail | `n_timeout > 64` | BESTÄTIGT |

### 4.3 Deskriptoren

- **Gerät:** Standard Device Descriptor gelesen (nicht hardcodiert erwartet außer VID/PID).  
- **Exploit-Blobs `ov_descriptors_t8006/t8020`:** werden in den Overwrite-Buffer geschrieben, um „zerstörte“ Descriptor-Regionen im SecureROM-Heap wiederherzustellen — **BESTÄTIGT** (`SETMANY(..., ov_descriptors_t8006, ...)`). Inhalt = Binärarrays in Headers, keine ASCII-Produktnamen.

### 4.4 Post-Pwn Custom Requests (`usbliter8ctl` / `handler.c`)

| bRequest | Name | Wirkung |
|----------|------|---------|
| 0–6 | Standard DFU | an Original-Handler durchgereicht |
| 7 | `CUSTOM_DEMOTE` | `platform_demote()` |
| 8 | `CUSTOM_BOOT` | `platform_set_remote_boot()` + LR-Patch `JUMP_AWAY` |

**BESTÄTIGT** in `usb_req_handler/handler.c` + `usbliter8ctl`.

---

## 5. Timeouts, Delays, States

### 5.1 Delays / Timeouts (Firmware)

| Symbol / Ort | Wert | Label |
|--------------|------|-------|
| Boot settle `main` | `sleep_ms(2000)` | BESTÄTIGT |
| FIFO Default | `100 * 1000` µs | BESTÄTIGT |
| Identify/Execute Default | `200 * 1000` µs; Exploit execute `3e6` µs | BESTÄTIGT |
| Control xfer | `timeout_ms=100` | BESTÄTIGT |
| Bus reset hold | `20` ms + recovery `50` ms | BESTÄTIGT |
| Pre-exploit | `sleep_ms(60)` | BESTÄTIGT |
| t8020 inter-ACK | RP2350 **10 µs**, RP2040 **5 µs** | BESTÄTIGT |
| t8006 inter-ACK | RP2350 **20 µs**, RP2040 **10 µs** | BESTÄTIGT |
| Zwischen Overwrite→Shellcode | `sleep_ms(5)` | BESTÄTIGT |
| Nach Shellcode (t8020/t8006) | `sleep_ms(486)` | BESTÄTIGT |
| `TASK_SLEEP_US` im ROP | `400000` (400 ms) in Overwrite | BESTÄTIGT |
| Auto reconnect fail | `CONNECTION_FAIL_SLEEP_MS=500` | BESTÄTIGT |
| T8030 crazy delay | `2` µs (+ weitere Race-Delays 133/37 µs) | BESTÄTIGT |

### 5.2 LED-Zustände

Booting → Idle → Running → Success/Error — **BESTÄTIGT** (`main`/`exploit` + README).

### 5.3 Exploit-Returncodes

| Code | Bedeutung | Label |
|------|-----------|-------|
| `0` | Erfolg (Serial enthält `PWND:[`) | BESTÄTIGT |
| `-1` | Fail (nicht DFU, Unsupported CPID, Race fail, …) | BESTÄTIGT |
| `-2` | Kein Device-Descriptor / bereits PWND / Auto-Retry-Fall | BESTÄTIGT |

---

## 6. Wie der RP2350 den Apple-USB-Controller anspricht

1. **Physisch:** GPIO D+/D− (typisch GP12/13) an Lightning-Datenleitungen (README) bzw. bei anderen Boards konfigurierbare Pins — **BESTÄTIGT**.  
2. **Elektrisch/Protokoll:** PIO-USB implementiert USB **Full-Speed Host** Bitbang (nicht der native RP USB-Device-Controller als Host für den Exploit) — **BESTÄTIGT** (`pio_usb_host_init`, README „default Mac/PC USB stack can't normally reach it“).  
3. **Enumeration-ähnlich:** Bus-Reset, EP0 öffnen (mps 64), normale GET_DESCRIPTOR — **BESTÄTIGT**.  
4. **Exploit:** Mit deaktivierten IRQs werden SETUP-Tokens + DATA0-Pakete so schnell/racy gesendet, dass der SecureROM-USB-DMA/Controller-State korrupt wird und ein vorbereitetes Overwrite/ROP in SecureROM-RAM landet; danach Shellcode + USB-Request-Handler — **INFERENZ** (aus Codestruktur + README-Bug-Claim; exakte Silicon-Bug-Physik im Blog, nicht im ZIP).  
5. **Verifikation:** Re-Identify; Serial muss `PWND:[` enthalten — **BESTÄTIGT**.

Clock: RP2350 **156 MHz** (Vielfaches von 12 MHz für PIO-USB) — **BESTÄTIGT**.

---

## 7. Hardware-Anforderungen

| Anforderung | Quelle | Label |
|-------------|--------|-------|
| RP2350-Board bevorzugt (RP2040 weniger stabil; A13/t8030 auf RP2040 unsupported) | README + Warnings in Code | BESTÄTIGT |
| Getestet: Waveshare RP2350 USB-A / Zero, Pimoroni TINY2350, Pico 2 | README | BESTÄTIGT |
| Lightning↔D+/D− (kurz); **kein USB-C-Kabel** laut README (Pinout) | README | BESTÄTIGT (für iPhone-Lightning-Setup) |
| Optional R13 entfernen (Waveshare USB-A Host) | README | BESTÄTIGT |
| Gerät muss **echtes SecureROM-DFU** `0x1227` sein; nicht „DFU by breaking LLB“ | README | BESTÄTIGT |
| Ablauf: DFU am Mac → unplug → an RP2350 | README | BESTÄTIGT |
| Pico SDK 2.2.0, ARM toolchain 15.2 — Timing-empfindlich | README | BESTÄTIGT |

**HomePod mini USB-C:** Im ZIP **nicht** spezifiziert — **UNBEKANNT**/Anpassung nötig (siehe §10).

---

## 8. Keyword-Suche

| Term | Treffer im ZIP-Quellcode | Label |
|------|-------------------------|-------|
| HomePod | **keine** | BESTÄTIGT |
| AudioAccessory | **keine** | BESTÄTIGT |
| A12 | README + Kommentare in `exploit.c` | BESTÄTIGT |
| S4 / S5 | README („A12, S4/S5 & A13“) | BESTÄTIGT |
| t8006 / `0x8006` | volle Config + Ressourcen + Offsets | BESTÄTIGT |
| t8020 / `0x8020` | volle Config | BESTÄTIGT |
| t8030 / `0x8030` | separater Exploit-Pfad | BESTÄTIGT |
| CPID 8006 | `t8006_config.cpid = 0x8006` | BESTÄTIGT |
| DFU | Identify PID `0x1227`, DFU requests, README | BESTÄTIGT |
| SecureROM | nicht als Wort; Bootrom-Exploit implizit | INFERENZ |
| checkm8 | nicht als String; funktional verwandt | INFERENZ |

---

## 9. Enthält der Code S5/HomePod-Besonderheiten?

### S5 / t8006

**Ja — SoC-Support ist implementiert.** — **BESTÄTIGT**

Gemeinsame Engine `t8020_t8006_exploit_run`, aber:

| Parameter | t8020 (A12) | t8006 (S5) |
|-----------|-------------|------------|
| CPID | `0x8020` | `0x8006` |
| Delay RP2350 | 10 µs | **20 µs** |
| `ov_start` | `0x19C02960C` | `0x1801D960C` |
| `shc_base` | `0x19C018000` | `0x1801C8000` |
| Gadget-Adressen | `0x19c028…` / `0x10000…` | `0x1801d8…` / andere ROM-Gadgets |
| Blobs | `*_t8020.h` | `*_t8006.h` |
| ASM-Offsets | `targets/t8020/` | `targets/t8006/` |

### HomePod-Produkt

**Nein** — keine ProductType-/BDID-/Board-Id-Gates. Jedes Gerät mit USB-Serial `CPID:8006` und DFU `0x1227` würde denselben t8006-Pfad nehmen — **BESTÄTIGT**.

---

## 10. Generisch vs. iPhone-zentriert

| Bereich | Einordnung | Label |
|---------|------------|-------|
| PIO-USB Host, Bus-Reset, EP0, Multicore | **generisch** USB-FS-Host | BESTÄTIGT |
| Identify VID/PID `0x1227` + CPID-Parse | **generisch Apple DFU** | BESTÄTIGT |
| `crazy_transfer` Race-Engine | **generisch** für unterstützte CPIDs | BESTÄTIGT |
| t8020/t8006/t8030 Payloads+Offsets | **SoC-spezifisch** (nicht Produkt) | BESTÄTIGT |
| README Lightning-Kabel / iPhone-DFU-Wiki-Link | **iPhone-/Lightning-Dokumentation** | BESTÄTIGT |
| `usbliter8ctl` boot raw iBoot | **iPhone/iBoot-Workflow**; HomePod-iBoot-Images separat | INFERENZ |
| HomePod USB-C / CD3217 / Ace | **nicht vorhanden** | BESTÄTIGT |

---

## 11. Mögliche HomePod-Integrationspunkte (ohne Implementierung)

1. **Identify-Policy:** optional `PRODUCT`/`BDID`/`SRTG` aus Serial prüfen (`AudioAccessory5,1` / `b520ap`) — Hook in `device_identify_internal`.  
2. **Hardware-Profil:** neues `boards/*.cmake` + Doku für USB-C D+/D− (ohne CC-Verwechslung).  
3. **Delay-Kalibrierung:** `t8006_config.delay` (20 µs) empirisch für HomePod-Kabel/PHY.  
4. **Auto-Mode UX:** LED/Log-Texte „HomePod“.  
5. **Post-Pwn:** `usbliter8ctl` / Handler — HomePod-geeignete Payloads (audioOS/iBoot) statt iPhone-iBoot annehmen.  
6. **Gate gegen falsche Modi:** explizit ablehnen wenn PID≠`0x1227` (schon) und wenn nur `0x12B0`/`0x1281` — Logging klarstellen.  
7. **Architektur-Fork** (bereits im Research-Repo als `vendor/usbliter8_arch1`): austauschbares Host-Backend — orthogonal zum ZIP-Original.

---

## 12. Ablaufdiagramm (Auto-Mode)

```mermaid
sequenceDiagram
  participant M as RP2350 main/core0
  participant U as usb_task/core1
  participant A as Apple DFU 0x1227

  M->>M: clock 156MHz, sleep 2s
  M->>U: bus_init / wait_connect / reset+EP0
  U->>A: USB reset + EP0 open
  M->>U: exploit_run → identify
  U->>A: GET_DESCRIPTOR device+serial
  A-->>U: CPID:8006 … (kein PWND)
  M->>U: t8020_t8006_exploit_run
  loop ov_size/4 ACKs
    U->>A: SETUP+DATA0 race (IRQ off)
  end
  U->>U: sleep 5ms
  loop shc_size/4 ACKs
    U->>A: SETUP+DATA0 race
  end
  U->>U: sleep 486ms
  M->>U: reset+identify
  A-->>U: serial … PWND:[usbliter8]
  M->>M: LED success
```

---

## 13. Unterschiede iPhone ↔ HomePod (technisch)

| Aspekt | iPhone (A12/A13 typ.) | HomePod mini (S5/t8006) | Label |
|--------|----------------------|-------------------------|-------|
| CPID | 8020 / 8030 | **8006** — Pfad existiert | BESTÄTIGT |
| Connector | Lightning (README) | **USB-C** | BESTÄTIGT (Gerätewissen Research) |
| DFU Entry | bekannte Button/Cable-Prozedur | historisch selten `0x1227`; SecureROM-Pfad | BESTÄTIGT (Projekt) |
| usbliter8 Product-Code | keine Sonderbehandlung | ebenfalls keine | BESTÄTIGT |
| Post-Pwn Boot-Images | iPhone iBoot | HomePod/audioOS-Images | UNBEKANNT im ZIP |
| BDID / Board | diverse | HomePod `BDID 0x22` / B520 | BESTÄTIGT (Research, nicht ZIP) |

---

## 14. Offene Fragen

1. Sind `t8006`-ROM-Offsets exakt für HomePod-mini-SecureROM-Build (`iBoot-3988…` etc.) gültig oder nur für Watch/S5-Sibling kalibriert? **UNBEKANNT**  
2. Ändert USB-C-PHY/CD3217 Timing gegenüber Lightning so stark, dass 20 µs unzureichend ist? **HYPOTHESE**  
3. Welche CPFM/Fusing-Limits verhindern Demote/Boot auf Retail-HomePod nach PWND? **UNBEKANNT**  
4. Reicht „PWND in Serial“ als Erfolg auch am HomePod für sinnvolle Continuation? **INFERENZ** (gleicher Handler-Mechanismus)  
5. Ist aktueller Live-DFU (`0x1227`, ECID `<REDACTED_DEVICE_ID>…`) mit RP2350-Host reproduzierbar anschließbar ohne Mac? **UNBEKANNT** (nicht getestet in diesem Auftrag)

---

## 15. Einschätzung: Chance auf HomePod mini (S5/t8006)

### Kurzantwort

**Prinzipiell mittel–hoch für den SoC-Exploit selbst, aber nur *nach* stabilem SecureROM-DFU `0x1227` und korrektem USB-FS-Host-Anschluss.**  
Die Softwareseite „fehlt t8006“ ist **kein** Blocker — der Blocker ist Entry + Elektrik + Timing + Post-Pwn-Nutzbarkeit.

### Begründung

| Faktor | Bewertung | Label |
|--------|-----------|-------|
| CPID `0x8006` im Code | vorhanden inkl. Payloads | BESTÄTIGT → **positiv** |
| Produkt HomePod hardcodiert nötig? | nein | BESTÄTIGT |
| Braucht `0x1227` | ja, hart | BESTÄTIGT → **Haupthürde historisch** |
| Live-DFU am Referenzgerät 2026-08-05 | `MODE: DFU`, PID `0x1227`, CPID `0x8006` | BESTÄTIGT (Session) → **Entry inzwischen möglich** |
| USB-C statt Lightning | ZIP unvorbereitet | BESTÄTIGT → **Hardware-Hürde** |
| Timing t8006 20 µs | für „irgend ein“ t8006; HomePod unkalibriert | HYPOTHESE |
| Retail fuse / Demote Nutzen | unklar | UNBEKANNT |

**Grobe Chance (subjektiv, als HYPOTHESE):**

- **Exploit-ACK / `PWND:`-Serial erreichen:** ~40–70 %, *falls* DFU stabil am RP2350-Host hängt und Timing passt.  
- **Praktisch nützliche Fortsetzung (Demote/custom boot wie iPhone):** deutlich niedriger, bis HomePod-spezifische Post-Pwn-Kette geklärt ist.

### Zu überwindende Hürden (priorisiert)

1. **Reproduzierbarer DFU `0x1227`** am Ziel-HomePod (nicht nur einmalig).  
2. **USB-C D+/D− Host-Wiring** zum RP2350 (Power/CC getrennt denken; kein zufälliges USB-C-Kabel laut README-Warnung).  
3. **Timing-Kalibrierung** `t8006_config.delay` + Boot-`sleep_ms(2000)`.  
4. **Verify** `PWND:[` in Serial nach Race.  
5. **Post-Pwn-Strategie** für audioOS/HomePod (nicht blind iPhone-iBoot).  
6. Rechtliche/ethische Laborgrenzen — außerhalb dieses Technikberichts.

---

## Anhang A — t8006-Config (Auszug)

```
cpid=0x8006
delay=20 (RP2350) / 10 (RP2040)
ov_start=0x1801D960C  ov_size=0xB04
shc_base=0x1801C8000  shc_start=0x1801C83EC  shc_size=0x400
```

**BESTÄTIGT** `exploit.c` `t8006_config`.

## Anhang B — Relation zu bestehender Research-Doku

Frühere Projektberichte (`docs/USBLITER8_REQUIREMENTS.md`, `USBLITER8_HOMEPOD_BRIDGE.md`) stimmen mit dieser ZIP-Analyse überein: **t8006 ja, HomePod-Produkt nein, Gate = `0x1227`**. Dieser Bericht basiert auf dem ZIP-Extrakt `artifacts/usbliter8_research_001/src/` und ersetzt nicht Live-Exploit-Tests.

---

*Ende USBLITER8-RESEARCH-001 — nur artefakt-/quellcodegestützt.*
