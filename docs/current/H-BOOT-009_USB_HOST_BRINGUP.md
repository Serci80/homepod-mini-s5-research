# H-BOOT-009 — USB Host Bring-Up

**Datum:** 2026-07-20  
**Board:** Waveshare RP2350-PiZero  
**Policy:** Observation only — kein HomePod, kein Pad, kein Exploit, kein DFU

---

## Ziel

PIO-USB Host starten, serielle Konsole prüfen, **einfaches USB-Gerät** (Maus / Tastatur / Stick) erkennen. HomePod erst danach.

---

## Flash

```bash
source research_tool/env.sh
./research_tool/scripts/build_uf2.sh
./research_tool/scripts/flash_uf2.sh
```

Manuell: BOOT halten → UF2 nach `/Volumes/RPI-RP2/` kopieren.

Native USB-C = Power + CDC. **PIO-USB-Port** = Host.

---

## Erwartete Konsole (115200)

```
--------------------------------
HomePod Research Tool
Firmware V1
RP2350 online
PIO-USB initialized
USB Host ready
Waiting for device...
--------------------------------
```

Taste `b` = Banner erneut. `j` = JSON-Log. `d` = Text-Dump.

Capture:

```bash
python3 research_tool/scripts/capture_serial.py /dev/cu.usbmodem*
```

---

## Phase-4 Test (nicht HomePod)

1. Maus / Tastatur / Stick an **PIO-USB**  
2. Erwartung: Attach + VID / PID / USB Class / Configuration / Interface  
3. Logger-Zeilen mit Zeitstempel  

Erst wenn stabil → HomePod an PIO-USB, nur beobachten.

---

## Pins (`config/config.h`)

| Define | Default |
|--------|---------|
| `USB_DP_PIN` | 6 |
| `USB_DM_PIN` | 7 |
| `SERIAL_BAUDRATE` | 115200 |

---

## DoD

| Check | Status |
|-------|--------|
| Firmware/Banner/Host-Code | ✔ Software bereit |
| UF2 Build | ✔ nach `build_uf2.sh` |
| Flash + CDC + Host-HW-Test | ⏳ Board am Mac nötig |
| Stick/Maus/Tastatur erkannt | ⏳ |
| Grundlage H-BOOT-010 | nach stabilem Phase-4 |

---

## Nicht in H-BOOT-009

usbliter8 · Pads · GPIO am HomePod · DFU · Exploits · HomePod-Manipulation
