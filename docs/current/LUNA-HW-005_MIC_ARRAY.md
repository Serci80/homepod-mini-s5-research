# LUNA-HW-005 – Originales 4-Mic-Array → Raspberry Pi 5

S5 = nicht verwenden. Keine USB-Host-Analyse des HomePods.

## 1) Mikrofone – Identifikation

| Feld | Stand |
|---|---|
| Hersteller | **Goertek** (TechInsights + iFixit) |
| Exact Apple-PN | **nicht öffentlich** (OEM custom) |
| Interface | digitale MEMS, Klasse **PDM** |
| VDD | typ. **1.6–3.6 V**, oft auf **1.8 V**-Rail betrieben (Goertek-PDM-Familie; **am Pad messen**) |
| PDM-CLK | Sleep ~0–150 kHz; Standardbetrieb typ. **1.2–3.5 MHz** (Referenz Goertek SD18*-Serie) |
| Datenformat | **1-bit PDM**, Rising→1-Dichte bei steigendem Schalldruck |
| L/R | **SEL/L/R-Pin** fest an GND oder VDD → Rising- vs Falling-Edge auf **gemeinsamer DAT** |

Nächster Hardwareschritt (1× Multimeter/Logic): pro Mic VDD, CLK, DAT, SEL messen.

## 2) Leitungsstruktur (bekannte Logik + offene Messung)

| Frage | Antwort |
|---|---|
| Anzahl Mics | 4 (3 PCB-Perimeter + 1 Sensor-Flex) |
| CLK-Leitungen | **vermutlich 1 shared CLK** (Array-üblich) |
| DAT-Leitungen | **vermutlich 2 DAT** à 2 Mics (L/R), **nicht** 4 getrennte |
| Paarweise? | **ja, Standard-PDM-Muster** — bestätigen per Kontinuität SEL/DAT |
| Buffer/Levelshifter | öffentlich **nicht** dokumentiert → annehmen: direkte CMOS-PDM zu Host |
| Leitungen zum S5 | PDM CLK/DAT(/SEL straps) enden am SoC-Host — S5 hier nur als bisheriger Master |

PCB-Probe Pflicht vor Layout: Conti SEL→VDD/GND, gemeinsame CLK-Netze, DAT-Paare.

## 3) Bridge-Vergleich

| Lösung | Mics | Sync 4ch | Linux | Treiber | Aufwand | Preis | Latenz | Beamform/AEC |
|---|---|---|---|---|---|---|---|---|
| **ESP32-S3 PDM RX** | bis 8 (4 DAT×L/R); **4 easy** | **gemeinsamer CLK = JA** | via **USB-UAC** oder I²S | ESP-IDF PDM-Beispiel | **niedrig** | **~5–15 €** | niedrig–mittel | **gut** (gleicher CLK) |
| **TI PCMD3180** | 8 (4 stark) | JA | ALSA **tlv320adcx140** | Mainline | **mittel–hoch** (Pi-TDM hackig) | IC ~5–10 € + Board | niedrig | **sehr gut** |
| **ADAU7002 ×2** | 2+2 | nur mit shared CLK | `adi,adau7002` | Mainline | mittel (2 Chips, Sync) | gering | niedrig | mittel |
| **RP2040/2350 PIO** | 4 machbar | JA | custom USB/I²S | community/PIO | mittel | ~5 € | abhängig Firmware | gut |
| **XMOS USB-Audio** | 4+ | JA (USB) | UAC plug&play | XMOS/USB-Audio | höher (Design/Liz) | höher | niedrig | **sehr gut** |

## 4) Konkrete Architektur (empfohlen)

```
HomePod Mic×4 (Geometrie unangetastet)
  · 1× PDM_CLK (Master = ESP32-S3)
  · 2× PDM_DAT (je L+R via SEL)
  · VDD_MIC 1.8 V (LDO), gemeinsame Stern-GND
        ↓
ESP32-S3  (PDM→PCM HW, 4ch sync)
        ↓  USB Audio Class 2 (oder I²S falls nahe)
Raspberry Pi 5
        ↓
PipeWire (capture 4ch) → WebRTC/speexdsp AEC → Wakeword/STT
```

Warum nicht PCMD3180 als Default: Pi-I²S ist historisch **2ch-lastig**; 4ch-TDM braucht Overlay/Kampf. ESP32-S3 nimmt PDM nativ und liefert dem Pi **sauberes USB-Multichannel**.

Alternative Profi-Pfad: **PCMD3180 TDM-Master** → USB-I²S-Bridge oder CM5 mit verifiziertem TDM-Overlay.

## 5) Elektrik

| Thema | Vorgabe |
|---|---|
| Mic-VCC | gemessen; Startziel **1.8 V** low-noise LDO, je Mic 100 nF nah |
| Logik | PDM = Mic-VDD-Pegel; ESP IO auf **1.8 V** betreiben **oder** Level-Shift CLK/DAT |
| SEL | fest verdrahtet L/R, **kein** GPIO nötig |
| Pull | DAT oft Open-Drain-artig je Edge; oft schwacher Pull am Host — Scope prüfen; keine wilden I²C-Pull-ups |
| CLK | saubere Rechteck 1.5–3.0 MHz typ.; kurze gleichlange Traces zu allen 4 |
| Masse | Stern zur Bridge; Mesh nicht kreuzen mit Amp-PVDD |
| Schirm | Flex/Kabel geschirmt oder Twisted CLK/GND; weg von SSM3582 Class-D |
| Entkopplung | Mic VDD, Bridge AVDD/DVDD separat; Ferrit optional |

## 6) Endurteil

| | Antwort |
|---|---|
| **A** Sync alle 4 original? | **JA** — mit shared PDM_CLK + Bridge/Frontend (ESP32-S3 oder PCMD3180) |
| **B** Beste Bridge? | **ESP32-S3 als PDM-Frontend → USB-UAC → Pi 5** (praxis). Chipseitig elegant: **PCMD3180** |
| **C** Sinnvoll wirtschaftlich? | **JA** für DIY/Research (~20–50 € Teile). XMOS nur wenn Fertigprodukt/USB-native ohne Firmware-Arbeit |
| **D** Geometrie erhalten? | **JA** — Mics/Porting/Gehäuse bleiben; nur elektrische Ablösung vom S5 |
| **E** Einkaufsliste | ESP32-S3-DevKit · 1.8 V LDO · Pegelwandler 1.8↔3.3 falls nötig · Feinlitzendraht/Pogo · Stützen/Halter · Pi 5 · (Alt: PCMD3180-EVM + TDM-Plan) |

### Umsetzungs-Reihenfolge
1. Pads: VDD/CLK/DAT/SEL je Mic mappen  
2. S5-PDM abklemmen / High-Z  
3. ESP32-S3 CLK+2×DAT verdrahten, 4ch aufnehmen  
4. UAC → Pi5 → PipeWire 4ch → AEC/Wakeword
