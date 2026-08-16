# PIZERO_USB_HOST_WIRING_001

**Datum:** 2026-08-06  
**Auftrag:** Nur Hardwareanalyse — Waveshare RP2350-PiZero PIO-USB ↔ HomePod mini (USB-C)  
**Nicht Teil dieses Auftrags:** Software, Firmware, Exploits, Flashen

**Quellen (Schematic):**

| Quelle | Pfad / URL |
|--------|------------|
| Offiziell Waveshare | https://files.waveshare.com/wiki/RP2350-PiZero/RP2350-PiZero.pdf |
| Projektkopie | `docs/ref_RP2350-PiZero.pdf` |
| Raster | `artifacts/board_id_check/ref_RP2350-PiZero_schematic.png` |
| Familienvergleich (klarere Netzliste) | https://files.waveshare.com/wiki/RP2040-PiZero/RP2040-PiZero-Schematic.pdf |
| Produkt/Wiki | https://www.waveshare.com/wiki/RP2350-PiZero |

Labels: **FAKT** = Schaltplan/Netzliste · **INFERENZ** = abgeleitet aus Spec + Plan

---

## 0. Eindeutige Aussage

# EXTERNE USB-C-CC-BESCHALTUNG ZWINGEND

Ein HomePod mini (USB-C) kann **nicht** allein durch Einstecken in die PIO-USB-Buchse des RP2350-PiZero als korrektes USB-C-Host-Gerät erkannt/versorgt werden.

Die PIO-USB-Buchse ist ein **nackter USB-2-Datenanschluss (D+/D− auf GPIO) plus gemeinsame VBUS-Schiene**, mit CC-Terminierung als **UFP/Device (Rd)** — **nicht** als USB-C-Source/Host (Rp/PD).

---

## 1. Board-USB-Übersicht (FAKT)

| Buchse | Schematic-Ref | Funktion |
|--------|---------------|----------|
| **Native USB-C** | `J2` (Block „USB“) | Silicon-USB `USB_DP`/`USB_DM` → Mac (CDC/UF2) |
| **PIO-USB-C** | `J4` (Block „PIO-USB“) | Soft-USB über **GPIO6/GPIO7** |

Beide sind physisch USB-C-Receptacles. Nur die **Native**-Buchse ist der RP2350-USB-Controller. Die **PIO**-Buchse ist der Host-Pfad für Stick/Maus/HomePod-Daten — aber **ohne** korrekte Host-CC-Rolle.

---

## 2. Signalweg PIO-USB (vollständig)

### 2.1 Tabelle (FAKT, soweit im Plan belegt)

| Signal | USB-C-Pin (Receptacle) | Verbindung auf PiZero | Ziel |
|--------|------------------------|------------------------|------|
| **VBUS** | A4/A9/B4/B9 | Net `VBUS` (gemeinsam mit Native-USB / Lade-Pfad) | Board-5V-Schiene; **kein** GPIO-Enable, **kein** Load-Switch |
| **GND** | A1/A12/B1/B12 + Shell | System-GND | gemeinsam |
| **D+** | A6/B6 (DP) | Serie **27 Ω** (`R25`/`R26`-Paar am PIO-Datenpfad) → Net `D_P` / `D1_P` | **GP6** |
| **D−** | A7/B7 (DN) | Serie **27 Ω** → Net `D_N` / `D1_N` | **GP7** |
| **CC1** | A5 | mit **5,1 kΩ Rd nach GND** (Familien-Design; RP2350: 5,1k-Gruppe `R5`/`R11`/`R31`/`R32`) | **kein** MCU-GPIO, **kein** Rp nach VBUS |
| **CC2** | B5 | ebenfalls **Rd 5,1 kΩ** (zweite CC-Leitung der Buchse) | wie CC1 |
| **SBU1/SBU2** | A8/B8 | nicht für USB-2-Host genutzt | — |

**GP6 / GP7 (FAKT):** Im Block neben PIO-USB/`D1_P`/`D1_N` und im RP2040-PiZero-Netzliste (`NLD10P`↔`GPIO6`, `NLD10N`↔`GPIO7`). Projekt-Firmware: `USB_DP_PIN=6` → D+=GP6, D−=GP7.

### 2.2 VBUS-Pfad (FAKT)

```
Native USB VBUS ─┐
                 ├──► Net VBUS ──► Diode(n) ──► VSYS ──► 3V3-Buck (TMI3112H)
PIO-USB VBUS ────┘         │
                           ├──► ETA6096 (Akku)
                           └──► zurück zu beiden USB-C-VBUS-Pins (gemeinsame Schiene)
```

- Kein `VBUS_EN`, kein MOSFET, kein AP228xx/TPS2051 am PIO-Port (**FAKT**, früher bestätigt).
- Software kann PIO-VBUS **nicht** schalten (**FAKT**).

### 2.3 Wer „erzeugt Host-Erkennung“? (FAKT + INFERENZ)

| Ebene | Was der PiZero tut | USB-C-Host-Bedarf (HomePod als Sink) |
|-------|--------------------|--------------------------------------|
| **CC** | **Rd** (UFP/Device) an CC1/CC2 | **Rp** (DFP/Source) oder PD-Source |
| **VBUS** | Schiene kann 5 V führen, wenn Board versorgt ist | Source soll VBUS nach Attach stellen |
| **D+/D−** | PIO kann FS-Host bitbangen | nötig, aber erst nach gültigem Attach |
| **PD** | keiner am PIO-Port | HomePod oft PD-/Power-sensitiv |

**INFERENZ:** Mit Rd↔Rd (PiZero↔HomePod) findet **kein** spezifikationsgerechter USB-C-Source-Attach statt. Der HomePod „sieht“ keinen Host/Source — typisch Orange/kein sinnvoller USB-Datenstart (vgl. H-BOOT-007 Splitter-Artefakt).

---

## 3. Antworten auf die Prüffragen

| Frage | Antwort | Label |
|-------|---------|--------|
| Sind CC1/CC2 mit der PIO-USB-C-Buchse verbunden? | **Ja** (Pins A5/B5 der Buchse sind verdrahtet) | **FAKT** (Footprint + Familien-Netzliste) |
| Pull-up / Pull-down? | **Pull-down Rd ≈ 5,1 kΩ** nach GND — **kein** Rp nach VBUS | **FAKT** (RP2040-Netzliste klar; RP2350 vier×5,1k analog) |
| Wer erzeugt Host-Erkennung? | **Niemand Spez-konform.** Rd markiert **Device**. PIO erzeugt nur USB-2-FS auf D± | **FAKT**/**INFERENZ** |
| Kann PiZero den HomePod **ohne** Zusatzhardware als USB-C-Host erkennen lassen? | **Nein** | **INFERENZ** (hart aus CC-Rolle + fehlendem Source/PD) |
| Ist die zweite USB-C nur „nackter PIO-Datenanschluss“? | **Im Wesentlichen ja:** D±→GPIO, VBUS=Boardschiene, CC=Rd-UFP — **kein** fertiger USB-C-Host-Port | **FAKT** |

---

## 4. Externe Beschaltung (zwingend für HomePod)

Mindestens (Lab-V1, konsistent mit `H-BOOT-012`):

1. **Getrennte Power/CC-Welt zum HomePod (Source):**  
   - VBUS zum HomePod von **PD-Netzteil / Decoy-Sink am Charger-Port**, nicht unkontrolliert parallel mit PiZero-VBUS kämpfen.  
   - CC1/CC2 zum HomePod: **Rp** nach VBUS (z. B. 56 kΩ Default USB / 22 kΩ 1,5 A / 10 kΩ 3 A) **oder** PD-Source-Controller.  
2. **Daten nur vom PiZero:** D+, D−, GND vom PIO-USB (GP6/GP7).  
3. **PiZero-PIO-VBUS zum HomePod offen/NC** (kein zweiter 5‑V-Treiber).  
4. Optional: USB-C-Breakout(s), damit CC/VBUS/D± getrennt verdrahtbar sind.

**Nicht ausreichend:** nur USB-C↔USB-C-Kabel PiZero-PIO ↔ HomePod.

---

## 5. Schaltbild — Soll-Architektur

```
                    ┌──────────────────────────┐
                    │  Mac (Host)              │
                    └────────────┬─────────────┘
                                 │ USB-C
                                 │ VBUS, GND, D±, CC (Rd am PiZero Native = UFP)
                                 ▼
                    ┌──────────────────────────┐
                    │  RP2350-PiZero           │
                    │  Native USB-C (J2)      │  ← CDC / UF2 / Power board
                    │  USB_DP / USB_DM        │
                    │                         │
                    │  PIO-USB-C (J4)         │
                    │  GP6 = D+  GP7 = D−     │
                    │  VBUS = Board-Schiene   │──── NC zum HomePod (nicht verbinden)
                    │  CC1/CC2 = Rd (UFP)     │──── nicht als HomePod-CC nutzen
                    └────────────┬────────────┘
                                 │ nur D+, D−, GND
                                 │ (kurz, gemeinsame Masse)
                                 ▼
┌────────────────────────────────────────────────────────────┐
│                 EXTERNE FIXTURE (zwingend)                 │
│                                                            │
│  Port-CHG (zum PD-Netzteil):                               │
│    Netzteile-Source → Sink/Decoy (CH224K/IP2721/…)         │
│    → VBUS_rail + GND                                       │
│                                                            │
│  Port-HP (zum HomePod):                                    │
│    VBUS_rail ──► HomePod VBUS                              │
│    GND ══════════ HomePod GND                              │
│    CC1/CC2: Rp→VBUS (Source) oder PD-Source-IC             │
│    D+ ◄────────── PiZero GP6                               │
│    D− ◄────────── PiZero GP7                               │
└────────────────────────────┬───────────────────────────────┘
                             │ USB-C
                             ▼
                      ┌──────────────┐
                      │ HomePod mini │
                      └──────────────┘
```

### Mac ↔ RP2350 (Native)

| Leitung | Richtung |
|---------|----------|
| VBUS | Mac → Board (typisch) |
| GND | gemeinsam |
| D+/D− | Native USB PHY |
| CC | PiZero **Rd** (Device) — korrekt für Mac-Host |

### RP2350 PIO ↔ HomePod (nur über Fixture)

| Leitung | Wohin |
|---------|--------|
| D+ | PiZero PIO D+ (GP6) ↔ HomePod D+ |
| D− | PiZero PIO D− (GP7) ↔ HomePod D− |
| GND | gemeinsam PiZero ↔ Fixture ↔ HomePod |
| VBUS | **Fixture/Netzteil → HomePod**; PiZero-PIO-VBUS **offen** |
| CC1/CC2 | **Fixture Rp/PD → HomePod**; PiZero-CC **nicht** durchschleifen |

---

## 6. USB-C-Breakout — Pin-Zuordnung (Lab)

Wenn Breakouts verwendet werden:

### Breakout A — „Port-HP“ (Stecker/Kabel zum HomePod)

| Breakout-Pad | Verdrahtung |
|--------------|-------------|
| **VBUS** | von `VBUS_rail` (Netzteil/Decoy-Ausgang) |
| **GND** | gemeinsames GND |
| **D+** | von PiZero PIO **D+ / GP6** (Kabel/Adapter: VBUS-Ader zum PiZero **nicht** mitführen oder auftrennen) |
| **D−** | von PiZero PIO **D− / GP7** |
| **CC1** | **Rp** nach VBUS (oder PD-Source); **kein** Rd vom PiZero |
| **CC2** | gleiches Schema (oder ungenutzt je nach Orientierung/Policy) |

Fertige Breakouts mit **festen 5,1 kΩ Rd** am HomePod-Port: Rd **entfernen**, durch **Rp** ersetzen (**FAKT**-Warnung aus H-BOOT-012).

### Breakout B — „Port-CHG“ (zum PD-Netzteil)

| Breakout-Pad | Verdrahtung |
|--------------|-------------|
| **VBUS** | Netzteile-VBUS → Decoy/Sink-Eingang → `VBUS_rail` |
| **GND** | gemeinsam |
| **D+/D−** | **offen** (kein zweiter Host) |
| **CC1/CC2** | am **Sink/Decoy-IC**, nicht am HomePod-Rp |

### PiZero PIO-Buchse selbst

| Signal | Aktion für HomePod-Host-Versuch |
|--------|----------------------------------|
| D+/D−/GND | nutzen (GP6/GP7) |
| VBUS | **nicht** zum HomePod durchverbinden |
| CC1/CC2 | **nicht** als Source verwenden (sind Rd) |

Praktisch oft: kurzes Kabel/Pigtail nur D±+GND aus der PIO-Buchse (VBUS/CC physisch freilegen oder Adapter ohne VBUS/CC), Rest über Breakout.

---

## 7. Charakter der zweiten USB-C-Buchse (Fazit)

| Aussage | Label |
|---------|--------|
| Mechanisch USB-C-Receptacle | **FAKT** |
| USB-2-Daten = PIO auf **GP6/GP7** | **FAKT** |
| VBUS = Board-Schiene, immer mitverbunden, kein Enable | **FAKT** |
| CC = **Rd (Device/UFP)**, nicht Host-Rp | **FAKT** (Familie) / **INFERENZ** analog RP2350 |
| Vorgesehen als „fertiger USB-C-Host für Sink-Geräte wie HomePod“ | **Nein** — Marketing „host or slave“ bezieht sich auf **USB-2-Rolle per PIO**, nicht auf spez-konforme USB-C-Source | **INFERENZ** |
| Geeignet ohne Extra-HW für USB-Stick über Adapter, der CC-Themen umgeht | **WAHRSCHEINLICH** möglich (nicht Gegenstand dieses HomePod-Urteils) | **INFERENZ** |

---

## 8. Kurzfazit

| | |
|--|--|
| **Urteil** | **EXTERNE USB-C-CC-BESCHALTUNG ZWINGEND** |
| **Nicht** | `KANN OHNE EXTERNE HARDWARE` |
| **Grund** | PIO-USB liefert D±+gemeinsames VBUS, CC als **Rd-Device**; HomePod braucht **Source-CC (Rp/PD) + kontrolliertes VBUS** |
| **PiZero-Rolle** | nur USB-2-FS-Host auf GP6/GP7 + Mac an Native-USB |
| **Referenz** | Official Schematic RP2350-PiZero; Familien-Netzliste RP2040-PiZero; H-BOOT-011/012 |

---

## 9. Referenzen (Fotos / Pläne)

- Waveshare Schematic PDF: `RP2350-PiZero.pdf` (Titelblock „RP2350-PiZero“, Blocks USB / PIO-USB / POWER).  
- Projekt: `docs/ref_RP2350-PiZero.pdf`, PNG `artifacts/board_id_check/ref_RP2350-PiZero_schematic.png`.  
- Wiki-Produktfoto/-Maße: `RP2350-PiZero-1.jpg`, `RP2350-PiZero-details-size.jpg` (Silkscreen „RP2350-PiZero“).  
- Verwandte Projektanalyse: `docs/H-BOOT-011_POWER_PATH_ANALYSIS.md`, `docs/H-BOOT-012_USB_C_DATA_INJECTOR.md`.
