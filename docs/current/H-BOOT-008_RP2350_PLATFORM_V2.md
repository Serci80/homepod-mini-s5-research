# H-BOOT-008 — RP2350 Research Platform V2 (Build Milestone)

**Datum:** 2026-07-20  
**Board-Target:** Waveshare RP2350-PiZero (SDK-Board `pico2` / RP2350)  
**Policy:** Observation only — kein Exploit, kein Pad-Drive, kein DFU-Force

---

## Definition of Done (Build)

| Check | Status |
|-------|--------|
| Toolchain eingerichtet | ✔ Arm GNU 14.2 in `vendor/pico-toolchain/` |
| Pico SDK 2.1.1 | ✔ `vendor/pico-sdk` (+ TinyUSB submodule) |
| Pico-PIO-USB | ✔ `vendor/Pico-PIO-USB` |
| CMake + Ninja + arm-none-eabi-gcc | ✔ |
| **UF2 Build** | ✔ `research_tool/firmware/build/research_tool.uf2` |

Flash:

```bash
# BOOT halten, UF2 auf RPI-RP2 kopieren
cp research_tool/firmware/build/research_tool.uf2 /Volumes/RPI-RP2/
```

Oder: `./research_tool/scripts/build_uf2.sh`

---

## Architektur V2

```
research_tool/firmware/
  config/config.h      # USB_DP_PIN, USB_DM_PIN, LED_PIN, BAUDRATE, …
  core/main.c
  console/
  timing/
  logger/              # Text + JSON dump (Taste 'j')
  state_machine/       # UNKNOWN→…→READY→DISCONNECTED
  host/                # PIO-USB TinyUSB host
  usb/                 # CDC descriptors (Mac console)
  apple/               # eigene Schicht, nicht hart in SM
```

---

## Verkabelung

| Port | Rolle |
|------|--------|
| Native USB-C | Power + CDC Konsole zum Mac |
| **PIO-USB** | USB Host → Stick/Maus/Tastatur (**zuerst**), später HomePod |

`USB_DP_PIN` default **6** in `config/config.h` — gegen Waveshare-Schematic verifizieren.

---

## Serielle Bedienung

Nach Flash: `/dev/cu.usbmodem*` öffnen (115200).

- Banner „Ready“ erwarten  
- USB-Gerät an **PIO-USB**  
- `j` → JSON-Bootlog (als `logs/boot_NNNN.json` speichern)  
- `d` → Text-Dump  

Host-Capture:

```bash
python3 research_tool/scripts/capture_serial.py /dev/cu.usbmodem1101
```

---

## Phasen-Status

| Phase | Inhalt | Repo |
|-------|--------|------|
| 1 Toolchain | reproduzierbar | ✔ |
| 2 Struktur | Module | ✔ |
| 3 Minimal banner | in Firmware | ✔ |
| 4 USB Host | Code bereit — **Hardware-Test** Stick/Maus/Tastatur ausstehend | ⏳ |
| 5 Apple-Layer | `apple/` | ✔ (nach Phase-4-Stabilität nutzen) |
| 6 Logger+JSON | ✔ |
| 7 Bus State Machine | ✔ (generisch) |
| 8 config.h Pins | ✔ |

---

## Explizit nicht in V2

usbliter8 · Exploits · Pad-GPIO · FORCE_DFU · SWD · HomePod-Reset

---

## Hinweis Homebrew-GCC

`brew` `arm-none-eabi-gcc` ohne vollständiges newlib → `nosys.specs` fehlt.  
Deshalb: **vendored Arm GNU Toolchain** unter `vendor/pico-toolchain/`.
