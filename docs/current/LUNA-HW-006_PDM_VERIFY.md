# LUNA-HW-006 – ESP32-S3 4-Kanal-PDM/USB Verifikation

Quellen **nur** offiziell:
- ESP-IDF I2S (ESP32-S3): https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/i2s.html
- ESP-IDF Example README `examples/peripherals/i2s/i2s_basic/i2s_pdm`
- esp-iot-solution `usb_device_uac` Docs + Component README + `usb_uac` Example README

Kein HomePod-Anschluss vor Labortest.

---

## 1) PDM-RX (ESP-IDF)

| Frage | Offizielle Antwort |
|---|---|
| Unabhängige PDM-DAT-Leitungen | ESP32-S3: **bis 4 DATA-Lines** (`din`…`din3`) |
| 2 DAT + 1 CLK gleichzeitig? | **JA** — Example-Schaltung: shared `CLK`, mehrere `DINx` |
| Rising/Falling → getrennte PCM? | **JA** — Stereo/L-R-Slots; „each data line … two PDM MICs (left and right slots)“; Buffer-Tabelle zeigt getrennte Samples; „right slot is received first“ |
| Sample-Sync aller 4? | **HW-Annahme stark**: ein CLK-Pin, ein I2S0-PDM-RX-Block. Explizite „phase lock across DINx“-Garantie im Text **nicht** wörtlich. → **Lab beweisen** |
| Samplerate / Bits | PDM→PCM: typ. **16–48 kHz**; DSR_8S → Fpdm = Fs×64; DSR_16S → Fs×128. PCM-Breite PDM-RX: **fest 16-bit** („PDM data width is fixed to 16-bit“). Raw-PDM-CLK typ. 1.024–6.144 MHz |

Kapazität für HomePod-Muster (2 DAT × L/R = 4 Mic): **von der Doku gedeckt**.

---

## 2) USB-Audio

| Frage | Offizielle Antwort |
|---|---|
| 4 Mic-Kanäle API? | Component README: **max. 4 microphone channels**, sampling rates konfigurierbar |
| Ship-Example 4ch? | `usb_uac` Example README: **„supports up to two channels of microphone input“** — **kein** fertiges 4ch-Host-Proof |
| Host-OS | macOS: Macro `UAC_SUPPORT_MACOS`; Hinweis: dann ggf. **nicht** Windows-kompatibel. Linux/Pi/macOS als „echtes 4ch-Mic“: **nicht** durch Ship-Example bewiesen |
| Full-Speed Budget | 4 × 48 kHz × 16-bit = **3.072 Mbit/s** Rohrate → unter USB-FS 12 Mbit/s **rechnerisch ok** (+ ISO-Overhead). 4 × 24-bit @48k ≈ 4.6 Mbit/s Roh — knapper, und **PDM-RX liefert sowieso 16-bit** |

---

## 3) Labortest (vor HomePod)

Hardware: 4 bekannte PDM-Breakouts (oder 2 DAT-Paare), **1 shared CLK**, SEL fest L/R.

Firmware-Pfad:
1. ESP-IDF `i2s_pdm` RX multi-DIN, PCM 16-bit @ 16/32/48 kHz  
2. Kanäle in int16 interleaved lesen (4ch)  
3. Parallel TinyUSB/`usb_device_uac` mit **MIC_CHANNELS=4** (menuconfig)  
4. Host: `arecord -D … -c 4 -f S16_LE -r 48000 test.wav` (Pi) bzw. BlackHole/`sox` (macOS)

Akzeptanzkriterien:
- Host sieht **4 Kanäle**
- Crosstalk: nur Mic1 antippen → Energie dominant auf Ch1  
- Sync: Impuls/Clap → Peak-Offset ≤ 1 Sample über ≥60 s  
- WAV: 4 getrennte Spuren, hörbar trennbar  

**FAIL** eines Kriteriums → HomePod **nicht** verdrahten; Alternative wählen.

---

## 4) Alternativen falls Lab fail / USB-4ch unbrauchbar

| | 4ch PDM sync | USB Audio | Linux/macOS | Preis | Aufwand |
|---|---|---|---|---|---|
| ESP32-S3 | Doku JA | Comp. max 4; Example nur 2 | quirks | niedrig | mittel |
| **PCMD3180** | JA (bis 8) | via Host-I²S/TDM, nicht nativ USB | ALSA-Treiber | mittel | mittel–hoch am Pi |
| **XMOS USB Audio** | JA | UAC native | gut | höher | hoch (Design) |
| RP2350 PIO | machbar | custom UAC | custom | niedrig | hoch |
| kleines FPGA | JA | UAC/I²S | custom | variabel | **sehr hoch** |

Fallback-Empfehlung bei USB-Fail: ESP32-S3 nur PDM→PCM über **I²S** an Codec/Streamer **oder** **PCMD3180→USB-Adapter/XMOS**.

---

## Endurteil

# ESP32-S3 = NUR MIT EINSCHRÄNKUNGEN

Begründung:
1. **PDM 4ch:** offiziell unterstützt (≤4 DAT × L/R, shared CLK) — Lab noch ausstehend.  
2. **USB 4ch:** Component erlaubt 4 Mic-Kanäle; **kein** Offiziell-Example beweist Host-Enumeration als 4ch-Mic.  
3. **Bits:** nur **16-bit** PCM aus PDM-RX, nicht 24-bit.  
4. **OS:** macOS-Makro vs Windows-Konflikt; Pi/Linux muss separat validiert werden.  
5. **Regel:** kein HomePod-Kabel vor bestandenem Lab.

Nächster Schritt: Labortest mit Billig-PDM-Mics, nicht HomePod.
