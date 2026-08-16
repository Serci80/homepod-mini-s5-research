# PICO_HISTORY_REPORT — Bestandsaufnahme Pico / RP2040 / RP2350 / PIO-USB

**Erstellt:** 2026-08-12  
**Scope:** Nur Analyse bestehenden Materials unter `/Users/<USER>/Desktop/usbliter8`  
**Nicht getan in diesem Auftrag:** Code ändern, kompilieren, flashen, Dateien löschen/verschieben  

**Label-Konvention in diesem Bericht**

| Label | Bedeutung |
|-------|-----------|
| **FAKT** | Direkt aus Datei, CMakeCache, Compiler-Flags, ELF-Disassembly oder dokumentiertem Messwert |
| **ANNAHME / HYPOTHESE** | Frühere Ableitung oder unbestätigte Lab-Erwartung |
| **OFFEN** | Nicht belegt oder widersprüchlich |

Verwandte Dokumentation außerhalb dieses Repos (nur referenziert, wo sie denselben Tree betrifft):  
`/Users/<USER>/Desktop/HomePod_Recovery_Research/docs/` (u. a. `HOST_ENUM_PROBE_001.md`, `PIZERO_USB_HOST_WIRING_001.md`, H-BOOT-*).

---

## 1. Boards: verwendet / als Build-Target konfiguriert

### 1.1 Projekt-Boardprofile (`usbliter8/boards/`)

| Datei | `BOARD_NAME` / Inhalt | `PIO_USB_DP_PIN_DEFAULT` | **FAKT** |
|-------|------------------------|---------------------------|----------|
| `pico.cmake` | `"Raspberry Pi Pico"` | `12` | vorhanden |
| `pico2.cmake` | `"Raspberry Pi Pico 2"` | `12` | vorhanden |
| `adafruit_feather_rp2040.cmake` | `"Adafruit Feather RP2040"` | `12` | vorhanden |
| `pimoroni_tiny2350.cmake` | `"Pimoroni TINY2350"` | `2` | vorhanden |
| `waveshare_rp2350_zero.cmake` | `"Waveshare RP2350 Zero"` + include base | via base → `12` | vorhanden |
| `waveshare_rp2350_usb_a.cmake` | `"Waveshare RP2350 USB-A"` + include base | via base → `12` | vorhanden |
| `waveshare_rp2350_base.cmake` | Kommentar: D+=GP12, D−=GP13; `LED_NEOPIXEL=1` | `12` | vorhanden |
| `waveshare_rp2350_pizero.cmake` | `"Waveshare RP2350-PiZero"`; Kommentar D+=GP6/D−=GP7 | `6` | vorhanden (untracked im Git-Status) |
| `unknown.cmake` | `"UNKNOWN"` | `12` | vorhanden |

**Nicht vorhanden in `usbliter8/boards/`:** `waveshare_rp2040_pizero.cmake` — **FAKT** (Verzeichnislisting).

### 1.2 Release-Script (`build_release.sh`)

Geplante Release-Boards (Kommentar zeigt RP2040 deaktiviert):

```
waveshare_rp2350_usb_a, waveshare_rp2350_zero, pimoroni_tiny2350, pico2
# adafruit_feather_rp2040, pico  — auskommentiert
```

### 1.3 Pico-SDK-Boardheader (lokal unter `pico-sdk/…/boards/`)

Unter anderem vorhanden (**FAKT** Listing):  
`waveshare_rp2040_pizero.h`, `waveshare_rp2350_pizero.h`, `waveshare_rp2350_zero.h`, `pico.h`, `pico2.h`, …

`waveshare_rp2040_pizero.h` definiert **kein** PIO-USB-Pin-Makro; setzt u. a. Default-I2C auf **SDA=6 / SCL=7**, UART TX/RX **0/1**, Flash 16 MB — **FAKT**.

### 1.4 Tatsächlich gebaute `PICO_BOARD`-Werte (CMakeCache)

| Build-Verzeichnis | `PICO_BOARD` | `PICO_PLATFORM` | Projekt |
|-------------------|--------------|-----------------|---------|
| `build/` | `waveshare_rp2350_zero` | `rp2350-arm-s` | `usbliter8` (kein Top-Level-UF2 gefunden) |
| `build_rp2350_zero/` | `waveshare_rp2350_zero` | `rp2350-arm-s` | `usbliter8` |
| `build_rp2350_pizero/` | `waveshare_rp2350_pizero` | `rp2350-arm-s` | `usbliter8` |
| `build_rp2350_pizero_diag/` | `waveshare_rp2350_pizero` | `rp2350-arm-s` | `usbliter8` + `USBLITER8_DIAG=1` |
| `build_rp2350_pizero_gpio_diag/` | `waveshare_rp2350_pizero` | `rp2350-arm-s` | `usbliter8` + `USBLITER8_GPIO_DIAG=1` |
| `build_host_enum_probe/` | `waveshare_rp2350_pizero` | `rp2350-arm-s` | `host_enum_probe` |
| `build_host_enum_rp2040/` | `pico` | `rp2040` | `host_enum_probe` |

**Kein** CMakeCache mit `PICO_BOARD=waveshare_rp2040_pizero` im Tree — **FAKT**.

---

## 2. Build-Verzeichnisse und Plattform

| Verzeichnis | Zweck (aus Cache/Artefakten) | UF2/ELF vorhanden? |
|-------------|------------------------------|--------------------|
| `build/` | Cache für `usbliter8` / Zero | Cache ja; **kein** `*.uf2`/`*.elf` Top-Level |
| `build_rp2350_zero/` | Full `usbliter8`, Zero-Profil | ja |
| `build_rp2350_pizero/` | Full `usbliter8`, PiZero-Profil | ja |
| `build_rp2350_pizero_diag/` | PiZero + CDC-Diagnose | ja (+ Root-Kopie) |
| `build_rp2350_pizero_gpio_diag/` | PiZero + GPIO-Heartbeat | ja (+ Root-Kopie) |
| `build_host_enum_probe/` | Minimal-Host-Enum RP2350-PiZero | ja |
| `build_host_enum_rp2040/` | Minimal-Host-Enum `PICO_BOARD=pico` | ja |
| `artifacts/` | laut `build_release.sh` Release-Ziel | Verzeichnis leer / ohne UF2s im aktuellen Stand |

SDK-Pfad in allen Caches: `PICO_SDK_PATH=/Users/<USER>/Desktop/usbliter8/pico-sdk` — **FAKT**.

---

## 3. Pico-SDK-Version / lokales SDK

| Feld | Wert | Quelle |
|------|------|--------|
| Pfad | `/Users/<USER>/Desktop/usbliter8/pico-sdk` | CMakeCache |
| Version-String | **2.3.0** | `pico_sdk_version.cmake` (`MAJOR=2 MINOR=3 REVISION=0`) |
| Git describe | `2.3.0` | `git describe` im SDK |
| Commit | `98a542c1a62fb549ffb5d66a3e5892b06276b670` | `git rev-parse HEAD` |
| Remote | `https://github.com/raspberrypi/pico-sdk.git` | `git remote` |

`pico-sdk/` ist im Root-Git-Status **untracked** (nicht als Submodule im Initial-Commit festgeschrieben) — **FAKT** (`git status`).

---

## 4. pio_usb / Pico-PIO-USB

| Feld | Wert | Quelle |
|------|------|--------|
| Pfad | `/Users/<USER>/Desktop/usbliter8/pio_usb/` | Tree |
| Arduino-Library-Metadaten | `name=Pico PIO USB`, **`version=0.7.2`**, author `sekigon-gonnoc`, URL `https://github.com/sekigon-gonnoc/Pico-PIO-USB` | `pio_usb/library.properties` |
| Einbindung | `add_subdirectory(pio_usb)` bzw. Host-Enum analog | Root-`CMakeLists.txt`, `host_enum_probe/CMakeLists.txt` |
| Default-Pin falls undefiniert | `#define PIO_USB_DP_PIN_DEFAULT 0` | `pio_usb/src/pio_usb_configuration.h` |
| Default-Pinout | `PIO_USB_PINOUT_DPDM` → **DM = DP+1** | dieselbe Datei |

Git-Historie: `pio_usb/` liegt im usbliter8-Initial-Commit (`afe8b5c`); kein separates Upstream-Submodul-Tracking im Root — **FAKT**. Ob der Tree bitgenau Upstream-Tag `0.7.2` ist, ist aus Metadaten allein **nicht** bewiesen (**OFFEN**).

---

## 5. USB-Host- / PIO-USB-Experimente (gebaut)

| Experiment | Target | Inhalt (laut Sources/CMake) | Exploit? |
|------------|--------|-----------------------------|----------|
| Full `usbliter8` | `main.c`+`usb.c`+`bus.c`+`exploit.c`+`led.c` | Multicore-PIO-Host, Auto-Mode, Exploit-Pfad | **ja** gelinkt |
| `usbliter8` DIAG | `USBLITER8_DIAG=1` | zusätzliche CDC-Diagnosezeilen | ja |
| `usbliter8` GPIO_DIAG | `USBLITER8_GPIO_DIAG=1` | GPIO-Heartbeat | ja |
| `host_enum_probe` | nur `main.c`+`bus.c` | CDC + passive Standard-Enumeration | **nein** (`exploit.c` nicht gelinkt) |

`usb.c`: Core1 führt `bus_init` / `bus_wait_for_connect` / EP0 / Execute aus; Core0 sendet FIFO-Kommandos — **FAKT**.

---

## 6. Was ist `host_enum_probe`? Was macht `main.c`?

**Zweck (Headerkommentar + CMake):** Separates Minimal-Firmware-Target: Native-USB-CDC (stdio) + PIO-USB-Host, **ohne** `exploit.c` / ohne Multicore-`usb.c`.

**Ablauf in `host_enum_probe/main.c` (FAKT, Code):**

1. Sysclk: RP2350 → 150 MHz; RP2040 → 120 MHz.  
2. `stdio_init_all()` (USB-CDC an, UART aus per CMake).  
3. Banner u. a.: `HOST_ENUM_PROBE_001`, hartcodiert **`RP2350B PIO USB HOST`**, `DP=GP%d DM=GP%d` aus `PIO_USB_DP_PIN_DEFAULT` / +1, `waiting for device...`.  
4. `bus_init(&g_bus, true)` → `skip_alarm_pool=true`.  
5. Endlosschleife: `tud_task()`, `pio_usb_host_frame()` ~1 ms, Heartbeat **`alive`** alle 2 s.  
6. Bei Attach: Bus-Reset, EP0, Standard-`GET_DESCRIPTOR` Device/Config, `SET_ADDRESS` — **keine** Vendor-/DFU-/Payload-Pfade im File.

**CMake-Besonderheit:** zusätzlich global  
`add_compile_definitions(PIO_USB_DP_PIN_DEFAULT=6)`  
nach dem Board-Include — **FAKT** (`host_enum_probe/CMakeLists.txt`).

**Version:** `pico_set_program_version(... "0.2")` — **FAKT**.

---

## 7. Vorhandene `.uf2` / `.elf` und Targets

| Artefakt | Größe | SHA256 | Board/Target (Cache) | Pin laut Build |
|----------|-------|--------|----------------------|----------------|
| `build_host_enum_probe/host_enum_probe.uf2` (+ `.elf`) | 98304 | `63087ff8…afde652` | `waveshare_rp2350_pizero` / host_enum | `PIO_USB_DP_PIN_DEFAULT=6` |
| `build_host_enum_rp2040/host_enum_probe.uf2` (+ `.elf`) | 117248 | `99991ccc…589cb48` | `pico` / host_enum | Flags: `=12` **und** `=6`; ELF: **DP=6, DM=7** (Disassembly) |
| `build_rp2350_pizero/usbliter8.uf2` (+ `.elf`) | 109568 | `80303e11…5236ac7b5` | `waveshare_rp2350_pizero` | `=6` |
| `build_rp2350_zero/usbliter8.uf2` (+ `.elf`) | 110592 | `2ff0be96…67098c9` | `waveshare_rp2350_zero` | `=12` |
| `build_rp2350_pizero_diag/usbliter8.uf2` | 114176 | `0e80bfda…ea6afe02` | PiZero + DIAG | `=6` |
| `usbliter8_pizero_diag.uf2` (Root) | 114176 | identisch zu diag-UF2 oben | Kopie | — |
| `build_rp2350_pizero_gpio_diag/usbliter8.uf2` | 110080 | `d3420eb0…14834bffe` | PiZero + GPIO_DIAG | `=6` |
| `usbliter8_pizero_gpio_diag.uf2` (Root) | 110080 | identisch | Kopie | — |

`build_rp2350_pizero_diag/usbliter8_pizero_diag.uf2` und `…_gpio_diag…` sind weitere Namen derselben Builds — **FAKT** (`cmp`).

---

## 8. GPIOs für PIO-USB D+ / D− (bisher im Projekt)

| Pinpaar | Wo definiert / gebaut | Bedeutung |
|---------|------------------------|-----------|
| **GP6 / GP7** | `waveshare_rp2350_pizero.cmake`; alle PiZero-`usbliter8`-Builds; `host_enum_probe` (+ Force-`=6`); ELF beider host_enum-Builds | D+=6, D−=7 bei `PINOUT_DPDM` |
| **GP12 / GP13** | `waveshare_rp2350_base.cmake`, `pico.cmake`, `pico2.cmake`, Zero/USB-A-Builds | D+=12, D−=13 |
| **GP2 / GP3** | `pimoroni_tiny2350.cmake` (`DEFAULT=2`) | D+/D− |
| **GP0 / GP1** | Fallback in `pio_usb_configuration.h` wenn Makro **nicht** gesetzt (`DEFAULT 0`) | Library-Default; **kein** Boardprofil setzt explizit `0` |

`main.c` (usbliter8) loggt: `PIO USB @ GP%d/%d` mit `PIO_USB_DP_PIN_DEFAULT` und `+1` — **FAKT**.

---

## 9. Keyword-Suche (Ergebnis)

| Suchbegriff | Trefferlage (Projektkern, ohne riesige `_deps`) |
|-------------|--------------------------------------------------|
| `PIO_USB_DP_PIN_DEFAULT` | Board-cmakes, `pio_usb_configuration.h`, Host-Enum-CMake, Build-`DependInfo`/`flags.make` |
| `GP0`/`GP1` | SDK `waveshare_rp2040_pizero.h`: UART TX/RX Defaults; Library-Default DP=0 |
| `GP6`/`GP7` | PiZero-Boardkommentar, Wiring-Docs (Research), Host-Enum-Banner; SDK-RP2040-PiZero: **I2C**-Defaults 6/7 |
| `GP12`/`GP13` | `waveshare_rp2350_base.cmake`, Zero-Builds |
| `waveshare_rp2040_pizero` | **nur** SDK-Header `…/waveshare_rp2040_pizero.h` — **kein** `boards/*.cmake`, **kein** Build-Cache |
| `waveshare_rp2350_pizero` | Board-cmake + mehrere Builds |
| `pico` / `pico2` | Board-cmakes; `build_host_enum_rp2040` nutzt `pico`; `build_release.sh` listet `pico2` |

---

## 10. Herkunft jeder `PIO_USB_DP_PIN_DEFAULT`-Definition und Compiler-Übergabe

### 10.1 Quelldefinitionen

| Quelle | Wert | Art |
|--------|------|-----|
| `pio_usb/src/pio_usb_configuration.h` | `0` falls `#ifndef` | Library-Fallback |
| `boards/waveshare_rp2350_pizero.cmake` | `6` | `add_compile_definitions` |
| `boards/waveshare_rp2350_base.cmake` | `12` | dito (Zero/USB-A) |
| `boards/pico.cmake` / `pico2.cmake` / `adafruit_…` / `unknown.cmake` | `12` | dito |
| `boards/pimoroni_tiny2350.cmake` | `2` | dito |
| `host_enum_probe/CMakeLists.txt` | `6` | **zusätzliches** globales `add_compile_definitions` |

### 10.2 Was die jeweiligen Builds tatsächlich bekamen

| Build | Compiler-Defines (flags.make / DependInfo) | Effektiver Wert im Binary |
|-------|--------------------------------------------|---------------------------|
| `build_host_enum_probe` | nur `PIO_USB_DP_PIN_DEFAULT=6` | **6/7** — Disassembly `movs r1,#6` / `r2,#7` |
| `build_host_enum_rp2040` | **beide:** `…=12` dann `…=6` | **6/7** — Disassembly gleich `movs r1,#6` / `r2,#7` (**FAKT**) |
| `build_rp2350_pizero*` | `=6` | Define `=6` (**FAKT** Flags); Banner nutzt `%d` |
| `build_rp2350_zero` / `build/` | `=12` | Define `=12` (**FAKT**) |

Hinweis: Bei `build_host_enum_rp2040` überschreibt das Host-Enum-CMake-Force-`=6` das Boardprofil-`pico` (`=12`) in der Praxis (ELF belegt 6/7). Doppel-Define ist ein **Build-Hygiene-Problem** — **FAKT** (Flags enthalten beide).

---

## 11. Waveshare **RP2040**-PiZero: physische PIO-USB-GPIOs

### Im usbliter8-Tree

| Aussage | Label |
|---------|--------|
| Es gibt **kein** `boards/waveshare_rp2040_pizero.cmake` | **FAKT** |
| SDK-Header `waveshare_rp2040_pizero.h` nennt **keine** PIO-USB D+/D−-Pins | **FAKT** |
| Derselbe Header setzt I2C-Default auf GPIO **6/7** | **FAKT** |
| Kein Build mit `PICO_BOARD=waveshare_rp2040_pizero` | **FAKT** |

### Dokumentiert (Schematic / Research, nicht usbliter8/boards)

`HomePod_Recovery_Research/docs/PIZERO_USB_HOST_WIRING_001.md` (und Kopie-Logik in USBLITER8-PiZero-Docs):

- Für die **RP2350-PiZero**-Platine: PIO-USB-C **J4** → Serie 27 Ω → **GP6=D+, GP7=D−** — als Schematic-**FAKT** dort geführt.  
- Explizit: Familienvergleich über **RP2040-PiZero-Schematic** (`NLD10P`↔GPIO6, `NLD10N`↔GPIO7) — **FAKT in jenem Doc**.  
- Das ist **kein** Compile-Define im usbliter8-RP2040-Boardprofil (fehlt).

**OFFEN:** Ob die physische Platine des Operators gerade RP2040- oder RP2350-PiZero ist, steht nicht in `usbliter8/docs/` als Live-Hardware-ID dieses Berichtszeitpunkts; frühere Docs behaupten RP2350-PiZero für den Lab-Board-ID-Check (`USBLITER8_PIZERO_BUILD_002.md`).

---

## 12. Dokumente unter `usbliter8/docs/`

Nur zwei Dateien:

| Doc | Inhalt (kurz) | Hardwaretest / Flash |
|-----|---------------|----------------------|
| `USBLITER8_BUILD_FIX_001.md` | LED-Link-Fix; Build `waveshare_rp2350_zero`; DP=GP12/13 | **Geflasht: nein** (explizit) |
| `USBLITER8_PIZERO_BUILD_002.md` | Neues PiZero-Profil DP=GP6/7; Build `build_rp2350_pizero` | **Geflasht: nein** (explizit); Zero-UF2 als ungeeignet markiert |

Keine erfolgreiche PIO-USB-Enumeration, kein HomePod-Attach-Log in diesen beiden Dateien — **FAKT**.

---

## 13. Frühere USB-Enumeration-Tests und Resultate

| Quelle | Was | Resultat |
|--------|-----|----------|
| `usbliter8/docs/*` | Builds dokumentiert | **kein** Live-Enum-Ergebnis |
| Full-`usbliter8` Code | Enum/Exploit-Pfad vorhanden | **nicht** als Lab-Log im Repo belegt |
| `host_enum_probe` | passives Enum implementiert | **kein** erfolgreiches Device-Descriptor-Log im usbliter8-Tree |
| `HomePod_Recovery_Research/docs/HOST_ENUM_PROBE_001.md` | Auftrag Minimal-Enum | HomePod-Test: **noch nicht**; erwartet Banner/`alive`; Fehlerbeispiel nur schematisch |
| `H-BOOT-009_USB_HOST_BRINGUP.md` (Research) | Stick/Maus Bring-up | DoD: Flash+CDC+Host-HW-Test **⏳**; Stick erkannt **⏳** |
| `RESEARCH_REPORT_FULL.md` | Phase-4 Stick/Maus | **Hardware-Test offen** |

**FAKT:** Im ausgewerteten Material gibt es **keinen** gespeicherten Log mit erfolgreichem `GET_DESCRIPTOR` / VID/PID vom HomePod oder Stick über PIO-USB aus diesem Firmware-Tree.

---

## 14. HomePod-Tests mit Pico/PIO-USB

| Aussage | Label | Beleg |
|---------|-------|-------|
| Verdrahtungsanalyse Pico↔HomePod (CC=Rd, gemeinsame VBUS, nur D±/GND sinnvoll) | dokumentiert | `PIZERO_USB_HOST_WIRING_001.md` (Research) |
| HomePod an PIO-USB live enumeriert | **nicht belegt** | HOST_ENUM / H-BOOT-009 / usbliter8 docs |
| usbliter8-Exploit gegen HomePod DFU | Research: DFU-PID `0x1227` am Gerät **nie beobachtet** → Exploit-Pfad blockiert | `USBLITER8_HOMEPOD_BRIDGE.md`, `USBLITER8_REQUIREMENTS.md` |
| `host_enum_probe` Scope: HomePod erst nach CDC-Stabilität | dokumentierte Absicht | `HOST_ENUM_PROBE_001.md` |

Was **tatsächlich** als Software-Vorbereitung existiert: Builds + Pinprofile + Wiring-Doc. Was **nicht** als Beobachtung vorliegt: erfolgreicher HomePod-Attach + Descriptor-Dump über PIO-USB.

---

## 15. Trennung: Fakten / Annahmen / offene Fragen

### Bestätigte Fakten

- Lokales Pico-SDK **2.3.0** unter `usbliter8/pico-sdk`.  
- Vendored `pio_usb` mit `library.properties` **0.7.2**.  
- Boardprofile und Builds wie in §§1–2/7.  
- PiZero-Firmware-Pfade nutzen **`PIO_USB_DP_PIN_DEFAULT=6`**.  
- Zero-Familie nutzt **`=12`**.  
- `host_enum_probe` ist exploit-frei und enum-only.  
- `build_host_enum_rp2040` ist RP2040/`pico`, aber Pin-Immediates im ELF sind **6/7**.  
- usbliter8 `docs/` dokumentieren für PiZero-/Zero-UF2s **kein Flash**.  
- Kein `waveshare_rp2040_pizero` Board-cmake / Build.

### Alte Annahmen / Hypothesen (in Docs als INFERENZ o. ä.)

- Direkter USB-C PiZero-PIO ↔ HomePod reicht wegen CC=Rd nicht (Wiring-Doc).  
- HomePod braucht externe Rp/PD/VBUS-Trennung.  
- CDC-Probleme von host_enum v0.1 durch Multicore/Alarm-Pool (HOST_ENUM-Doc: **INFERENZ**).  
- RP2040-Reliability-Warning in `usbliter8/main.c` („better switch to RP2350“) — Produktmeinung im Upstream-Code, kein Lab-Messwert hier.

### Offene Fragen

1. Welches **physische** Board hängt aktuell (RP2040-PiZero vs RP2350-PiZero vs Zero)?  
2. Wurde `host_enum_probe` v0.2 nach dem Rebuild mit stabilem `alive` verifiziert? (nicht in `usbliter8/docs/` protokolliert)  
3. Bitgenaue Identität von `pio_usb/` zu Upstream-Tag 0.7.2?  
4. Effektive Flash-Größe/Board-Header bei `build_host_enum_rp2040` (`pico` = typisch 2 MB Header) vs echte PiZero 16 MB — Kompatibilität **OFFEN**.  
5. Gibt es erfolgreiche Stick/Maus-Enums, die nur mündlich/außerhalb des Trees liegen?

---

## Übersichtstabelle

| Bereich | Bisheriger Stand | Beweis/Datei |
|---------|------------------|--------------|
| RP2040 | Boardprofile `pico`, `adafruit_feather_rp2040`; ein gebautes Target `build_host_enum_rp2040` (`PICO_BOARD=pico`); SDK-Header `waveshare_rp2040_pizero.h` ohne PIO-USB-Define; **kein** RP2040-PiZero-cmake | `boards/*.cmake`, `build_host_enum_rp2040/CMakeCache.txt`, SDK-Header |
| RP2350 | Mehrere Builds: Zero, PiZero, Diag, GPIO-Diag, host_enum_probe; Platform `rp2350-arm-s` | CMakeCaches unter `build_rp2350_*`, `build_host_enum_probe` |
| PIO-USB Pins | PiZero-Linie **GP6/7**; Zero/USB-A/Pico-Default-Profile **GP12/13**; Tiny2350 **GP2**; Library-Fallback **GP0** | Board-cmakes, `pio_usb_configuration.h`, flags.make, ELF-Disassembly |
| host_enum_probe | Separates v0.2 Target; CDC+Host single-core; passive Enum; UF2s für RP2350-PiZero und RP2040/`pico` | `host_enum_probe/*`, `build_host_enum_*` |
| HomePod-Test | Verdrahtung analysiert; **keine** belegte PIO-USB-Enumeration des HomePod im Tree | `PIZERO_USB_HOST_WIRING_001.md`, `HOST_ENUM_PROBE_001.md`, `usbliter8/docs/*` |

---

## EMPFOHLENER NÄCHSTER SCHRITT

*(Kein Code ändern — nur Auswahl aus dem Bestand.)*

**Ziel laut Auftrag:** HomePod am **Waveshare RP2040-PiZero** als USB-Gerät enumerieren.

### Beste vorhandene Software-Basis

1. **Quellcode:** `host_enum_probe/` (nicht Full-`usbliter8` mit `exploit.c`).  
   - Begründung: einzige bereits gebaute Firmware, die **nur** Standard-Enumeration + CDC-Logging macht und Vendor/DFU/Payload bewusst auslässt.

2. **Bereits vorhandenes RP2040-Binary:**  
   `/Users/<USER>/Desktop/usbliter8/build_host_enum_rp2040/host_enum_probe.uf2`  
   - Begründung: einziges vorhandenes `host_enum_probe`-UF2 für **`PICO_PLATFORM=rp2040`**.  
   - Pin-Immediates im ELF: **D+=GP6, D−=GP7** (Disassembly) — das stimmt mit der in der Schematic-Doku beschriebenen PiZero-PIO-USB-Lage (Familien-Netzliste GPIO6/7) überein.  
   - **Einschränkungen (FAKT):** `PICO_BOARD=pico` (nicht `waveshare_rp2040_pizero`); Banner-String enthält hartcodiert „RP2350B PIO USB HOST“; doppeltes `-DPIO_USB_DP_PIN_DEFAULT`; Flash-/Board-Header entsprechen dem generischen Pico-Profil.

3. **Nicht primär wählen:** `build_rp2350_*` / `build_host_enum_probe` — das sind **RP2350**-Images; ungeeignet, wenn die Platine wirklich RP2040 ist.  
4. **Nicht primär wählen:** Full-`usbliter8*.uf2` — enthält Auto-Exploit-Pfad; widerspricht dem reinen Enum-Ziel und setzt HomePod-DFU voraus, das in den Research-Docs für dieses Gerät nicht beobachtet wurde.

### Vor dem HomePod-Anschluss (aus bestehender Doku)

CDC-Stabilität am Native-USB prüfen (`alive`), dann nur **D+/D−/GND** laut Wiring-Doc; VBUS/CC extern — wie in `PIZERO_USB_HOST_WIRING_001.md` beschrieben. Das ist **Prozessempfehlung aus vorhandener Doku**, kein neuer Code.

### Falls die Platine doch RP2350-PiZero ist

Dann ist der passende Bestand:  
`/Users/<USER>/Desktop/usbliter8/build_host_enum_probe/host_enum_probe.uf2`  
(`PICO_BOARD=waveshare_rp2350_pizero`, Define und ELF Pin 6/7, Boardname korrekt).

---

*Ende PICO_HISTORY_REPORT — reine Bestandsanalyse.*
