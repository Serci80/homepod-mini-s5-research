# USBLITER8_PIZERO_BUILD_002

**Datum:** 2026-08-06  
**Repo:** `/Users/<USER>/Desktop/usbliter8`  
**Auftrag:** Boardprofil für physische Waveshare RP2350-PiZero + frischer UF2-Build  
**Nicht getan:** Flashen, Exploit-Lauf, USB-/PIO-/Exploit-Codeänderung

Label: **FAKT** = gemessen/gelesen · **INFERENZ** = abgeleitet

---

## 0. Kurzfazit

| Aussage | Label |
|---------|--------|
| Physisches Board = **RP2350-PiZero**, nicht RP2350-Zero | **FAKT** (PCB/Wiki/Schematic; siehe Board-ID-Check) |
| Neues Profil `boards/waveshare_rp2350_pizero.cmake` angelegt | **FAKT** |
| Frischer Build `PICO_BOARD=waveshare_rp2350_pizero` erfolgreich | **FAKT** |
| PIO-USB im UF2: **D+=GP6, D−=GP7** | **FAKT** (`PIO_USB_DP_PIN_DEFAULT=6`) |
| Keine `LED_*`-Defines; `waveshare_rp2350_base.cmake` nicht inkludiert | **FAKT** |
| Alter Zero-Build (`build_rp2350_zero`) für dieses Board **ungeeignet** | **FAKT** |

---

## 1. Neues Boardprofil

**Datei:** `/Users/<USER>/Desktop/usbliter8/boards/waveshare_rp2350_pizero.cmake`

```cmake
add_compile_definitions(
    BOARD_NAME="Waveshare RP2350-PiZero"
    PIO_USB_DP_PIN_DEFAULT=6
)
```

| Vorgabe | Umsetzung | Label |
|---------|-----------|--------|
| `BOARD_NAME="Waveshare RP2350-PiZero"` | gesetzt | **FAKT** |
| `PIO_USB_DP_PIN_DEFAULT=6` → GP6=D+, GP7=D− | gesetzt | **FAKT** |
| Kein `LED_NEOPIXEL` / `LED_SINGLE_COLOR` / `LED_RGB*` | nicht gesetzt | **FAKT** |
| `waveshare_rp2350_base.cmake` nicht inkludieren | nicht inkludiert | **FAKT** |
| USB/PIO/Exploit-Quellen unverändert | keine Änderungen an `bus.c`/`usb.c`/`exploit.c`/`pio_usb/`/`main.c`/`led.c` | **FAKT** |

`led.c` fällt ohne LED-Defines in den leeren `#else`-Stub (`led_init` / `led_set_state` no-op).

---

## 2. Build

```bash
cd /Users/<USER>/Desktop/usbliter8
rm -rf build_rp2350_pizero
export PICO_SDK_PATH=/Users/<USER>/Desktop/usbliter8/pico-sdk
cmake -S . -B build_rp2350_pizero \
  -DPICO_BOARD=waveshare_rp2350_pizero \
  -DPICO_SDK_PATH="$PICO_SDK_PATH" \
  -DPICOTOOL_FETCH_FROM_GIT_PATH=/Users/<USER>/Desktop/usbliter8/build_rp2350_zero/_deps
cmake --build build_rp2350_pizero -j8
```

CMake wählte SDK-Header:

`pico-sdk/src/boards/include/boards/waveshare_rp2350_pizero.h`

---

## 3. UF2-Artefakt

| Feld | Wert |
|------|------|
| **Pfad** | `/Users/<USER>/Desktop/usbliter8/build_rp2350_pizero/usbliter8.uf2` |
| **Größe** | `109568` Bytes |
| **SHA256** | `80303e1181f1235406432fd226254cc59f79a588b1137cc3080409e5236ac7b5` |
| **SDK-Board** | `waveshare_rp2350_pizero` |
| **D+** | GP6 |
| **D−** | GP7 |
| **Geflasht** | nein |

---

## 4. Bestätigte Build-Defines

Aus `build_rp2350_pizero/CMakeFiles/usbliter8.dir/DependInfo.cmake` / `CMakeCache.txt`:

| Define | Wert | Label |
|--------|------|--------|
| `PICO_BOARD` | `waveshare_rp2350_pizero` | **FAKT** |
| `BOARD_NAME` | `"Waveshare RP2350-PiZero"` | **FAKT** |
| `PIO_USB_DP_PIN_DEFAULT` | `6` | **FAKT** |
| `LED_NEOPIXEL` | **abwesend** | **FAKT** |
| `LED_SINGLE_COLOR` | **abwesend** | **FAKT** |
| `LED_RGB_PWM` | **abwesend** | **FAKT** |
| `waveshare_rp2350_base.cmake` in Makefile-Deps | **nein** (nur `waveshare_rp2350_pizero.cmake`) | **FAKT** |

SDK-Header (FAKT): `PICO_RP2350A=0` (RP2350B), Flash 16MB, kein `PICO_DEFAULT_WS2812_PIN`.

---

## 5. Alter Zero-Build — ungeeignet

| Artefakt | Status |
|----------|--------|
| `/Users/<USER>/Desktop/usbliter8/build_rp2350_zero/usbliter8.uf2` | **UNGEEIGNET** für die physische RP2350-PiZero |
| Bericht `USBLITER8_BUILD_FIX_001.md` | LED-Link-Fix bleibt gültig; Boardwahl war falsch für diese Hardware |

**Warum ungeeignet (FAKT):**

| Zero-Build | PiZero-Hardware |
|------------|-----------------|
| `PICO_BOARD=waveshare_rp2350_zero` (RP2350A, 4MB, WS2812@16) | RP2350B, 16MB, kein WS2812 |
| `PIO_USB_DP_PIN_DEFAULT=12` (GP12/13) | Onboard PIO-USB **GP6/7** |
| `LED_NEOPIXEL=1` via `waveshare_rp2350_base.cmake` | kein NeoPixel |

**Kanonischer Build für dieses Board:** `build_rp2350_pizero` (dieses Dokument).

---

## 6. Nächste Schritte (nicht Teil dieses Auftrags)

1. UF2 nur nach expliziter Freigabe flashen (BOOT → RPI-RP2).  
2. Gerät an **PIO-USB**-Port (nicht Native-USB-C) anschließen.  
3. Seriell prüfen: `built for Waveshare RP2350-PiZero, PIO USB @ GP6/7`.
