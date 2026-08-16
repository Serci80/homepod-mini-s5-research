# LUNA-HW-004 – S5 Peripheral Boundary Analysis

S5 = **Black Box**. Keine Analyse seiner internen Funktion.
Quellen: Teardown/IC-ID + IC-Datenblätter (Bus/Voltage). Keine PCB-Netzliste gemessen → „direkt / Pull-up / Sharing“ wo unbekannt als **unbekannt (PCB-Trace)** markiert.

Isolations-Grundsatz: S5 sitzt auf BGA-Tochterplatine, verlötet aufs Mainboard (iFixit). Elektrische Isolation bedeutet: S5-Balls/Netze trennen oder High-Z, **ohne** Shared-Rails/PMIC-Handshake zu zerstören — Aufwand = **hoch**, Risiko = **mittel–hoch**.

---

## 1) SSM3582A (Audio-Amp)

| # | Frage | Antwort |
|---|---|---|
| 1 | IC | Analog Devices **SSM3582A** |
| 2 | Bus | **I²S/TDM** (BCLK, FSYNC/LRCLK, SDATA) + **I²C** (SCL/SDA) + ggf. Enable/Mute-GPIO |
| 3 | Standard? | Ja (I²S/I²C) |
| 4 | Direkt S5↔IC? | **sehr wahrscheinlich** Audio-Seriell + Control vom Applikationsprozessor; Trace nicht freivertifiziert |
| 5 | Pull-ups / Sharing? | I²C braucht Pull-ups (typ. vorhanden). Sharing mit anderen I²C-Slaves **möglich/unbekannt** |
| 6 | S5 isolierbar? | **TEILWEISE**: I²S/I²C-Linien trennen ja; PVDD/AVDD/DVDD oft über Apple-PMIC — Isolation ohne Rail-Plan riskant |
| 7 | Pi5 / ESP32-S3 ersetzt Leitung? | **Pi5: JA** (I²S+I²C). **ESP32-S3: JA** (I²S+I²C) |
| 8 | Spannungen | PVDD **4.5–16 V**; Digital-IO laut DS bis ~5.5 V tolerant / DVDD intern niedriger — Level an gemessene IO-Rail anpassen |
| 9 | Init | I²C Soft-Power/Unmute, Format/Sample-Rate, Pop-free Sequence; I²S Clocks vom Master |
| 10 | OSS | [ssm3582a_alsa](https://github.com/rnewbie/ssm3582a_alsa); AD Eval/Baremetal; Register-I²C |

**Leitung ersetzen?** → **JA** (nach elektrischer Trennung + eigenen Rails)

---

## 2) LP5030 ×2 (LED)

| # | Frage | Antwort |
|---|---|---|
| 1 | IC | **2× TI LP5030** (+ **TPS55340** Boost für VLED) |
| 2 | Bus | **I²C** (+ EN-GPIO möglich) |
| 3 | Standard? | Ja (I²C) |
| 4 | Direkt? | **wahrscheinlich** S5→I²C→LP5030; unverifiziert |
| 5 | Pull-ups / Sharing? | I²C Pull-ups ja. **Beide LP5030** oft auf **gleichem Bus** (andere ADDR-Straps) — Sharing untereinander **ja**; weitere Slaves unbekannt |
| 6 | S5 isolierbar? | **TEILWEISE**: Bus abklemmen ok; VCC (2.7–5.5) + **VLED** (Boost) müssen weiter leben |
| 7 | Pi5 / ESP32? | **Beide: JA** (I²C Master) |
| 8 | Spannungen | VCC 2.7–5.5 V; SDA/SCL 1.8/3.3/5-kompatibel; OUTx/VLED bis ~5.5/6 V Klasse |
| 9 | Init | Chip enable, Bank/Channel Brightness+Color, Reset-Reg; Kanal→LED-Mapping reverse |
| 10 | OSS | Mainline **`leds-lp50xx`** (`ti,lp5030`) |

**Leitung ersetzen?** → **JA**

---

## 3) HDC2010 (Temp/Feuchte)

| # | Frage | Antwort |
|---|---|---|
| 1 | IC | **TI HDC2010YPA** (Sensor-Flex) |
| 2 | Bus | **I²C** |
| 3 | Standard? | Ja |
| 4 | Direkt? | Flex→Board→vermutlich S5-I²C; Weglänge länger, trotzdem Host=S5 |
| 5 | Pull-ups / Sharing? | Pull-ups ja; Sharing mit anderen I²C-Devices **möglich** |
| 6 | S5 isolierbar? | **JA** auf Signalebene relativ unkritisch (Low-Power-Sensor), sofern 1.8–3.6 V bleibt |
| 7 | Pi5 / ESP32? | **Beide: JA** |
| 8 | Spannungen | **1.62–3.6 V** |
| 9 | Init | Measurement config / trigger (AMM); ADDR 0x40/0x41 |
| 10 | OSS | Mainline **`hdc2010`** (IIO) |

**Leitung ersetzen?** → **JA**

---

## 4) Mikrofon-Array (4× Goertek MEMS)

| # | Frage | Antwort |
|---|---|---|
| 1 | IC | 4× Goertek MEMS (Exact-PN offen) |
| 2 | Bus | **PDM** (CLK + DAT, oft shared CLK / L-R select) — nicht I²S (soweit typisch für diese Klasse) |
| 3 | Standard? | PDM de-facto-Standard für digitale MEMS; physisches Pinning herstellerspezifisch |
| 4 | Direkt? | **sehr wahrscheinlich** S5 digital audio / PDM-Eingänge; 4. Mic auf Flex |
| 5 | Pull-ups / Sharing? | PDM meist push/CLK-shared, kein I²C-Pull-up; Data-Lines oft **pairweise** an einem CLK |
| 6 | S5 isolierbar? | **TEILWEISE**: CLK/DAT abklemmen ok; Mic-VDD (~1.8 V typ.) muss bleiben |
| 7 | Pi5 / ESP32? | **Pi5: NEIN** nativ für 4×PDM (Bridge nötig). **ESP32-S3: TEILWEISE** (1–2 PDM nativ; 4× Extra-HW) |
| 8 | Spannungen | typ. **~1.8 V** Mic-VDD |
| 9 | Init | CLK-Frequenz (Sleep/Active), L/R-Select; Decimation/Software |
| 10 | OSS | Einzel-PDM/I²S-MEMS-Beispiele; Mehrkanal braucht Mux/MCU |

**Leitung ersetzen?** → **Pi: NEIN (ohne Bridge)** · **ESP32-S3: TEILWEISE**

---

## 5) Touch-Controller

| # | Frage | Antwort |
|---|---|---|
| 1 | IC | **2× Analog Devices Capacitance-Controller** (Exact-PN öffentlich nicht gelabelt; CapTouch-Familie) |
| 2 | Bus | **I²C oder SPI** + **IRQ-GPIO** (familienüblich) |
| 3 | Standard? | Bus ja; Apple-Electrode-Layout proprietär |
| 4 | Direkt? | Panel-Flex→Controller→Host; Host sehr wahrscheinlich S5 |
| 5 | Pull-ups / Sharing? | I²C: Pull-ups; 2 Controller oft Shared-Bus + getrennte ADDR/CS |
| 6 | S5 isolierbar? | **TEILWEISE** nach PN/Pad-Map |
| 7 | Pi5 / ESP32? | **Beide: JA**, sobald Bus + Mapping klar |
| 8 | Spannungen | CapTouch typ. **2.6–3.6 V** Klasse |
| 9 | Init | CDC-Setup, Thresholds, Calibration RAM; Host-Software für Gesten |
| 10 | OSS | AD CapTouch App-Notes; Linux HID/input community je nach PN |

**Leitung ersetzen?** → **JA (bedingt) / TEILWEISE bis PN fest**

---

## 6) Ambient Light (AMS)

| # | Frage | Antwort |
|---|---|---|
| 1 | IC | **AMS ALS** (Exact-PN offen) |
| 2 | Bus | typisch **I²C** (unbestätigt bis PN) |
| 3 | Standard? | wenn I²C: ja |
| 4–6 | Direkt / Pull-ups / Isolation | **unbekannt** bis Probe |
| 7 | Pi5 / ESP32? | **vermutlich JA** bei I²C |
| 8–10 | V / Init / OSS | PN-abhängig; viele AMS-ALS haben IIO-Treiber |

**Leitung ersetzen?** → **TEILWEISE**

---

## Isolations-Fazit (Frage 6, gesamt)

| Aktion | Machbar? |
|---|---|
| S5 als Logik-Host von Peripherie-Bussen abklemmen | **JA im Prinzip** (Schnitt lines, neuer Master) |
| Rest-HW „einfach weiterlaufen lassen“ inkl. Apple-PMIC | **NEIN sicher** — Rails/Enable oft host-gekoppelt |
| Zerstörungsfreie Isolation | nur mit sorgfältigem Rail-Mapping / teils Rework; BGA-Tochterplatte erschwert |

---

## Endtabelle

| Hardware | Bus | Pi übernehmbar | ESP32-S3 übernehmbar | Aufwand |
|---|---|---|---|---|
| SSM3582A Amp | I²S + I²C | **JA** | **JA** | mittel (PVDD + Init) |
| LP5030 LED ×2 | I²C | **JA** | **JA** | niedrig–mittel (VLED + Mapping) |
| HDC2010 | I²C | **JA** | **JA** | niedrig |
| Mic ×4 | PDM | **NEIN*** | **TEILWEISE** | hoch (Bridge für 4ch) |
| Touch (AD CapSense ×2) | I²C/SPI + IRQ | **TEILWEISE→JA** | **TEILWEISE→JA** | mittel–hoch (PN/Map) |
| AMS ALS | I²C? | **TEILWEISE** | **TEILWEISE** | mittel (PN) |

\*Pi: Leitung ersetzbar nur **mit** PDM→I²S/TDM-Bridge oder Co-MCU — nackter Pi-GPIO-Ersatz: **NEIN**.

### Eine Zeile pro Kernfrage

> Kann Pi/ESP den S5 **auf dieser Leitung** ersetzen?

- Audio-I²S/I²C, LED-I²C, HDC-I²C: **JA**
- Mic-PDM×4: **ESP teilweise, Pi nein (ohne Bridge)**
- Touch/ALS: **ja prinzipiell, Map fehlt**
