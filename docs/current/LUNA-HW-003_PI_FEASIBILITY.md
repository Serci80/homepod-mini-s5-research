# LUNA-HW-003 – Raspberry Pi Direct-Drive Feasibility

Quellen: iFixit IC ID 141641, iFixit/EDN/TechInsights Teardown, AD/TI-Datenblätter, Mainline Linux / GitHub.
Annahme: S5 ignoriert; Bauteile nach elektrischer Trennung an Pi 4/5 oder ESP32-S3.

## Lautsprecher / Amp — JA
- IC: Analog Devices **SSM3582A**
- Datenblatt: ja
- Bus: I²S/TDM (Audio) + I²C (Control)
- Pi: I²S+I²C möglich; PVDD ~4.5–16 V nötig (nicht Pi-3V3)
- Pins: BCLK, LRCLK, SDIN, SDA/SCL, ADDR, PVDD/IOVDD/GND, Speaker out
- Treiber: github.com/rnewbie/ssm3582a_alsa; ggf. simple-audio-card + i2cset

## Mikrofone — TEILWEISE (Pi-Array praktisch NEIN ohne Bridge)
- 4× Goertek MEMS, Klasse digital/**PDM**
- Pi 4/5: kein natives 4-Kanal-PDM → Bridge (PCMD3180 / ESP32-S3 / RP2040)
- ESP32-S3: 1–2 PDM OK; 4-Kanal weiterhin Zusatz sinnvoll

## LED — JA
- 2× TI **LP5030** + TPS55340 VLED-Boost + 19 RGB
- Bus: I²C
- Kernel: leds-lp50xx (`ti,lp5030`)

## Touch — TEILWEISE
- TechInsights: 2× Analog Devices Capacitance-Controller (Exact-PN in freiem iFixit-IC-Guide nicht gelabelt)
- Bus: I²C oder SPI + IRQ (CapTouch-Familie)
- Pi: prinzipiell JA nach PN/Pad-Map

## Sensoren
- **HDC2010** Temp/Feuchte I²C — JA (Kernel hdc2010/IIO)
- **AMS ALS** (PN offen) — TEILWEISE

## Stromversorgung
- Originalversorgung unmodifiziert: TEILWEISE/eher NEIN (Apple PMIC 338S00553 + CD3217, Sequencing an S5 gekoppelt)
- Praxis: Rails messen, dann PVDD/VLED/3V3/1V8 separat speisen

## Gesamturteil System: TEILWEISE
JA: Amp, LED, HDC2010 · TEILWEISE: Touch, ALS, Power · Mic×4: ohne Bridge NEIN auf Pi
