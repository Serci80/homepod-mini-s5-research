# USBLITER8_BUILD_FIX_001

> **UNGEEIGNET für die physische Waveshare RP2350-PiZero.**  
> Dieser Build (`PICO_BOARD=waveshare_rp2350_zero`, PIO DP=GP12, `LED_NEOPIXEL`) passt nicht zur Hardware (RP2350B / 16MB / PIO-USB GP6–7 / kein WS2812).  
> Kanonischer Build: `docs/USBLITER8_PIZERO_BUILD_002.md` → `build_rp2350_pizero/usbliter8.uf2`.  
> Der hier dokumentierte LED-Link-Fix (`colored_status_led_*`) bleibt für echte Zero/USB-A-Boards gültig.


**Datum:** 2026-08-06  
**Repo:** `/Users/<USER>/Desktop/usbliter8`  
**Board-Build:** `PICO_BOARD=waveshare_rp2350_zero`  
**UF2:** `/Users/<USER>/Desktop/usbliter8/build_rp2350_zero/usbliter8.uf2`  
**Nicht getan:** Flashen, Exploit-Lauf, Systeminstallation

Label: **FAKT** = gemessen/gelesen · **INFERENZ** = abgeleitet

---

## 1. Ursache

| Frage | Antwort | Label |
|-------|---------|-------|
| Warum WS2812-Pfad? | `boards/waveshare_rp2350_zero.cmake` inkludiert `waveshare_rp2350_base.cmake`, das `LED_NEOPIXEL=1` setzt → `led.c` kompiliert `#if LED_NEOPIXEL` | **FAKT** |
| Warum fehlte `set_ws2812`? | `led.c` deklarierte `extern void set_ws2812` und rief sie auf. Im Pico-SDK (`status_led.c`) ist `set_ws2812` **`static`** und nicht exportiert. Öffentliche API ist `colored_status_led_set_on_with_color` / `colored_status_led_set_state`. | **FAKT** |
| Fehlende CMake-Quelle? | Nein — kein fehlendes `.c` im Projekt; der Symbolfehler kommt vom illegalen Zugriff auf eine SDK-interne Funktion. | **FAKT** |
| Falscher LED-Modus für Zero? | Nein für SDK-Board `waveshare_rp2350_zero`: Header definiert `PICO_DEFAULT_WS2812_PIN 16`. NeoPixel-Pfad ist der passende. | **FAKT** |

**Nicht** Dummy-Stub: Korrektur nutzt die vorgesehene `pico_status_led`-API.

### Namenshinweis Hardware

| Name | SDK-Header | WS2812 |
|------|------------|--------|
| `waveshare_rp2350_zero` (dieser Build) | `waveshare_rp2350_zero.h` | GPIO **16** | **FAKT** |
| `waveshare_rp2350_pizero` | `waveshare_rp2350_pizero.h` | **kein** `PICO_DEFAULT_WS2812_PIN` | **FAKT** |

Auftrag forderte Build exakt mit `waveshare_rp2350_zero`. Wenn die physische Platine die **PiZero-Form** ohne NeoPixel ist, wäre ein anderes `PICO_BOARD` / LED-Disable nötig — **INFERENZ** / Risiko unten.

---

## 2. Geänderte Dateien

| Datei | Änderung |
|-------|----------|
| `led.c` | NeoPixel-Zweig: `extern set_ws2812` entfernt; `colored_status_led_set_on_with_color` / `set_state(false)`; Farben als `PICO_COLORED_STATUS_LED_COLOR_FROM_RGB` (RRGGBB) |
| `boards/waveshare_rp2350_base.cmake` | `LED_RED_GREEN_SWAPPED=1` entfernt (nur für alten Direktaufruf von `set_ws2812` sinnvoll); Kommentar zu Pins/LED |

**Unverändert:** `exploit.c`, `bus.c`, `usb.c`, `pio_usb/`, `CMakeLists.txt` (keine USB-/Exploit-Änderung).

---

## 3. Exakte Änderung (Kern)

Vorher (`led.c`):

```c
extern void set_ws2812(uint32_t value);
void led_switch_color(uint32_t color) {
    set_ws2812(color);
}
```

Nachher:

```c
void led_switch_color(uint32_t color) {
    if (color == DISABLED) {
        colored_status_led_set_state(false);
    } else {
        colored_status_led_set_on_with_color(color);
    }
}
```

---

## 4. Build-Befehl

```bash
cd /Users/<USER>/Desktop/usbliter8
rm -rf build_rp2350_zero
export PICO_SDK_PATH=/Users/<USER>/Desktop/usbliter8/pico-sdk
cmake -S . -B build_rp2350_zero \
  -DPICO_BOARD=waveshare_rp2350_zero \
  -DPICO_SDK_PATH="$PICO_SDK_PATH"
cmake --build build_rp2350_zero -j"$(sysctl -n hw.ncpu)"
```

Toolchain: Arm GNU Toolchain **15.2.Rel1** (`arm-none-eabi-gcc` aus PATH) — **FAKT**.

---

## 5. Build-Ergebnis

| Item | Wert |
|------|------|
| Status | **Erfolg** (Link OK, UF2 erzeugt) |
| UF2-Pfad | `/Users/<USER>/Desktop/usbliter8/build_rp2350_zero/usbliter8.uf2` |
| Größe | 110592 Bytes |
| SHA256 | `2ff0be96714799f9bf2a1d44040481728d959076aea3e0b1792e7806867098c9` |
| Board-Name (Define) | `Waveshare RP2350 Zero` |
| Defines | `LED_NEOPIXEL=1`, `PIO_USB_DP_PIN_DEFAULT=12`, `WITH_AUTO_MODE=1`, `PICO_RP2350=1` |

---

## 6. Pins

| Signal | Pin | Quelle | Label |
|--------|-----|--------|-------|
| USB D+ (PIO Host) | **GP12** | `PIO_USB_DP_PIN_DEFAULT=12` | **FAKT** |
| USB D− (PIO Host) | **GP13** | `DP_PIN_DEFAULT + 1` in PIO-USB-Default-Config | **FAKT** |
| WS2812 Status-LED | **GP16** | `PICO_DEFAULT_WS2812_PIN` in SDK `waveshare_rp2350_zero.h` | **FAKT** |

Bestätigung: **GP12 = D+, GP13 = D−** für diesen Build — **FAKT**.

---

## 7. Verbleibende Risiken

| Risiko | Label |
|--------|-------|
| PIO-USB und WS2812 teilen sich PIO-Ressourcen → mögliche Laufzeit-Konflikte (vorbestehend) | **INFERENZ** |
| Physisches „RP2350-PiZero“ ≠ SDK-`waveshare_rp2350_zero` → falsche LED-Pin/kein NeoPixel | **INFERENZ** |
| Timing/Reliability unverändert durch LED-API-Fix, aber ungetestet am Gerät (kein Flash) | **FAKT** (ungetestet) |
| Farbreihenfolge: R/G-Swap entfernt; LED-Farben können optisch leicht anders wirken als zuvor intendiert | **INFERENZ** |

---

## 8. FAKT vs. INFERENZ (Kurz)

- **FAKT:** Linkfehler durch `extern set_ws2812`; SDK-Funktion ist `static`; Fix über `colored_status_led_*`; Build erzeugt UF2 mit SHA oben; D+/D− = 12/13; Zero-Board hat WS2812@16.  
- **INFERENZ:** Ob die physische „PiZero“-Platine des Operators wirklich dem Zero-Boardprofil entspricht; PIO-Konfliktpotential; sichtbare LED-Farbabweichung nach Swap-Entfernung.

---

*Ende USBLITER8_BUILD_FIX_001 — kein Flash, kein Exploit.*
