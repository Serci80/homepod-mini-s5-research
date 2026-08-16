# H-BOOT-011 — RP2350 + HomePod Power Path Analysis

**Datum:** 2026-07-20  
**Typ:** Technische Analyse (keine Implementierung)  
**Labels:** **BELEGT** · **WAHRSCHEINLICH** · **HYPOTHESE**

Verwandt: `H-BOOT-007` (Splitter/Orange) · `LUNA-HW-008` (USB-C/Power) · `H-BOOT-009` (PIO-USB Host)

---

## Kurzfazit

| Frage | Antwort | Label |
|-------|---------|--------|
| Kann PIO-USB Host ein **extern versorgtes** USB-Gerät enumerieren? | Ja im USB-2.0-Prinzip (Self-Powered); bei USB-C zusätzlich gültige **CC-/Attach-Physik** nötig | **WAHRSCHEINLICH** |
| Ist **USB-C PD** für Daten zwingend? | **Nein** für D+/D- selbst; **CC** (und oft PD) ist für USB-C-Steckverbinder-/Rollen-Setup relevant | **BELEGT** (USB-Spec) / **WAHRSCHEINLICH** (HomePod-Praxis) |
| Externes PD + RP2350 nur Daten? | **Ja als Zielarchitektur**, aber **nicht** mit dem getesteten Splitter | **HYPOTHESE** (Ziel) · Splitter-Fail **BELEGT** |
| Warum Orange trotz Watt? | Orange ≠ „zu wenig Watt am Netzteil“, sondern **Host/Power-Policy / fehlerhafte CC-PD-Aushandlung** | **WAHRSCHEINLICH** (stark gestützt) |

**Empfehlung:** Kein passiver Charge/Data-Splitter. Stattdessen **kontrollierter PD-Sink + getrennter USB-2-Datenpfad** (siehe §7).

---

## 1. Kann der RP2350 (PIO-USB Host) ein extern versorgtes USB-Gerät enumerieren?

### USB-2.0 (klassisch, z. B. Stick/Maus am PIO-USB-Port)

| Aspekt | Inhalt |
|--------|--------|
| Was der Host braucht | Gültige **D+/D-** (J/K/SE0), Pull-downs am Host, SOF/Reset/Enumeration |
| Was das Gerät braucht | Strom **irgendwoher** (Bus-Powered = Host-VBUS; Self-Powered = eigene Versorgung) |
| VBUS vom Host | Für **bus-powered** Geräte zwingend; für **self-powered** Geräte oft trotzdem als „Port powered“-Signal erwartet |

**Fazit:** Ein self-powered Gerät **kann** enumeriert werden, solange D+/D-/GND korrekt sind und das Gerät nicht hart auf Host-VBUS als Enable angewiesen ist.  
Waveshare PIO-USB liefert typischerweise **Board-VBUS** an den Host-Port — für Phase-4-Tests (Stick/Maus) ist das der Normalfall.

### HomePod (USB-C, ein Port)

HomePod ist **USB-C-Sink** und spricht über denselben Stecker Power **und** Daten.  
PIO-USB am RP2350 ist **USB 1.1/2.0 FS über GPIO**, **kein** USB-C-PD-Controller.

Damit gilt:

- Enumeration auf **D+/D-** ist möglich, **wenn** der HomePod den Anschluss als gültigen USB-Attach sieht.
- Ohne korrekte **CC**-Terminierung (Rd/Rp) und oft ohne sinnvolle **VBUS-/PD-Situation** startet der HomePod nicht „wie am Mac/Netzteil“.

**Label:** Extern versorgt + nur Daten = **architektonisch machbar**, elektrisch **nicht trivial** → §3–§4.

---

## 2. Ist USB-C Power Delivery für die Datenkommunikation zwingend?

| Schicht | Rolle | Für USB-2-Daten nötig? |
|---------|--------|-------------------------|
| **D+ / D−** | USB 2.0 FS/HS Signale | **Ja** — das ist die Datenkommunikation |
| **GND** | Rückleiter | **Ja** |
| **VBUS** | Versorgung | Für Betrieb des HomePod **ja**; für „Datenbits fließen“ nicht die Protokollschicht |
| **CC1 / CC2** | Orientierung, Attach, Rolle (Source/Sink), Einstieg in PD | Für **USB-C-Steckverbinder** praktisch **ja** (sonst oft kein gültiger Attach) |
| **USB-PD (BMC auf CC)** | Aushandlung Spannung/Strom, optional Alternate Modes | **Nicht** für USB-2-Paketübertragung selbst |

**Kernaussage:**

> PD ist **kein** Bestandteil des USB-2-Datenprotokolls.  
> Am HomePod ist PD/CC aber Teil der **Port-Physik und Power-Politik**. Ein „nur D+/D−“-Kabel ohne CC funktioniert an USB-C **meist nicht** wie ein normales Kabel.

Am Mac gemessen (LUNA-HW-008, **BELEGT**): HomePod als Sink mit `UsbPowerSinkAllocation` **500 mA** bei Host-Attach — das ist Power-Policy, nicht „Daten brauchen PD-Messages“.

---

## 3. Externes USB-C-PD-Netzteil + RP2350 nur als Daten-Host?

### Zielbild

```
  PD-Netzteil (Source)          RP2350 (USB-2 Host auf D+/D−)
         │                              │
         │ VBUS + CC (PD)               │ D+ / D− / GND
         ▼                              ▼
              ┌─────────────────────────────┐
              │  USB-C Fixture / Injector   │
              └─────────────┬───────────────┘
                            │ ein USB-C zum HomePod
                            ▼
                         HomePod
```

### Bedingungen für Erfolg

1. HomePod bekommt **ausreichend und korrekt ausgehandelten** Strom (PD oder gültiger 5-V-Sink-Pfad).  
2. RP2350 sieht **D+/D−** und kann Host-Reset/Enum fahren.  
3. CC-Rollen **widersprechen sich nicht** (zwei Sources, kaputte Rd/Rp, Floating-CC).  
4. Gemeinsames **GND** zwischen Netzteil-Domäne, Injector und RP2350.

### Was der getestete Splitter zeigt (**BELEGT**, H-BOOT-007)

| Aufbau | Beobachtung |
|--------|-------------|
| Daten über Splitter | HomePod erkannt / bootet |
| Mit Splitter | **Orange blinkend** |
| Ohne Splitter, gleiches 30-W-Netzteil | **Normal** |

→ Gleicher Watt-Topf, anderes Port-Verhalten ⇒ Problem ist **nicht** „zu wenig Watt am PSU“, sondern **wie** Strom+Daten+CC zusammengeführt werden.

**Antwort auf Frage 3:** Ja, **als Architekturziel**. Mit dem vorhandenen Splitter: **Nein** (funktional ungeeignet). Mit geeigneter Hardware (§4): **WAHRSCHEINLICH ja**.

---

## 4. Welche Hardware wäre nötig?

### Geeignet (Forschung / Lab)

| Klasse | Was sie leistet | Eignung |
|--------|-----------------|---------|
| **USB-C PD Sink / „PD Trigger“ + Breakout** | Verhandelt PD am Netzteil, stellt **VBUS** bereit; D+/D− separat herausgeführt | **Hoch** — Basis für kontrollierten Inject |
| **USB-C Breakout (CC1/CC2/SBU/VBUS/D+/D−)** | Mess- und Verdrahtungsebene | **Hoch** (Messung + Prototyp) |
| **CC/PD-Controller-Board** (z. B. FUSB302-Klasse, STUSB, IP27xx) | Definiert Rd/Rp, optional PD-Sink; schaltet VBUS | **Hoch** wenn bewusst verdrahtet |
| **Professioneller PD-Injector / Charge-Through** (lab/phone-repair Fixture) | VBUS vom Charger, Daten vom Host, spezifikationsnäher | **Hoch**, wenn Spezifikation „transparent“ belegt |
| **USB-C PD Sniffer / Analyzer** (CC-BMC Trace) | Beweist, *was* ausgehandelt wird | **Hoch** für Diagnose, nicht für Betrieb |

### Ungeeignet / riskant

| Klasse | Warum |
|--------|--------|
| **Passiver USB-C „Charge + Data“ Y-Splitter** (Amazon/Ali) | CC/PD oft falsch; **BELEGT** Orange-Artefakt |
| **OTG-Adapter ohne PD-Konzept** | Rollen (Host/Device) und VBUS-Richtung unklar |
| **Zufälliger USB-Hub mit „PD passthrough“** | Oft Hub-Enum dazwischen; verändert Timing/Topology |
| **Zwei getrennte Stecker in einen Port** | Physisch unmöglich — immer Merge-Fixture nötig |

### Minimal sinnvolle Stückliste (Empfehlung)

1. Bekanntes **USB-C-PD-Netzteil** (bereits: ~30 W, Normalbetrieb ohne Splitter **BELEGT**)  
2. **USB-C Breakout** mit zugänglichen CC1/CC2, VBUS, D+, D−, GND  
3. Kleines **PD-Sink-Modul** (5 V oder 9/12/15 V → lokal auf HomePod-taugliche Schiene; HomePod erwartet typisch USB-C-Laden)  
4. **D+/D−/GND** zum Waveshare **PIO-USB** (kein PD am RP2350 nötig)  
5. Optional: **CC-Sniffer** für einen Nachweis-Lauf  

---

## 5. Warum verändert der getestete Splitter das Verhalten?

### Was ein billiger Splitter typischerweise tut

| Mechanismus | Wirkung |
|-------------|---------|
| **CC getrennt / verdoppelt / fest verdrahtet** | HomePod und/oder Netzteil sehen andere Rd/Rp → andere Rolle oder „komischer“ Attach |
| **PD nur auf dem Power-Ast** | Daten-Ast ohne gültiges CC → Host-Pfad wirkt wie schlechter/unterversorgter Host |
| **VBUS von zwei Seiten** | Konflikt, Dioden-ORing, Spannungsabsenkung, Reset-Loops |
| **Kein eMarker / falsche Kabelkanäle** | USB-C erwartet definierte CC-Widerstände; Passiv-Y erfüllt das oft nicht |

### Die vier Teilfragen

| Frage | Einschätzung | Label |
|-------|--------------|--------|
| Werden CC-Leitungen verändert? | **Sehr wahrscheinlich ja** — sonst wäre Verhalten = reines Netzteil | **WAHRSCHEINLICH** |
| Wird die USB-C-Rolle beeinflusst? | Ja im Effekt: HomePod bleibt Sink, aber „wer ist Source/Host“ wird inkonsistent | **WAHRSCHEINLICH** |
| Wird PD-Aushandlung verändert? | Ja — sonst identisches 30-W-Verhalten | **WAHRSCHEINLICH** (stark); CC/PD-Trace fehlt noch |
| Warum Orange trotz Leistung? | Orange = **Firmware-UI auf Host/Power-Zustand**, nicht Wattmeter am PSU. Am Mac: Sink **500 mA** + Host-Attach → Orange bekannt (`LUNA-HW-008`) | **WAHRSCHEINLICH** |

**Arbeitsmodell (HYPOTHESE, gut gestützt):**

```
Splitter → kaputte/mehrdeutige CC-PD-Welt
        → HomePod glaubt „USB-Host-Pfad / unzureichende negotiated power“
        → Orange-Blinken
        → gleichzeitig D+/D− können noch enumerieren (Daten „OK“)
```

Das erklärt „Daten gehen, UI/Power-Politik kaputt“ ohne Widerspruch zu „30 W Netzteil ist stark genug“.

---

## 6. Kann der RP2350 VBUS- oder Attach-Erkennung protokollieren?

| Signal | Mit aktuellem Waveshare PIO-USB | Aufwand |
|--------|----------------------------------|---------|
| **USB-2 Attach** (SE0→J/K, Reset, Enum) | **Ja** — TinyUSB/`tuh_mount_cb`, Logger+Timing (H-BOOT-008/009) | bereits vorgesehen |
| **Line-State / Timing seit Boot** | **Ja** | Firmware-Logger |
| **VBUS-Spannung am Host-Port** | Nur wenn VBUS auf **GPIO/ADC** geführt oder Breakout gemessen wird | Hardware + optional ADC-Log |
| **CC-Spannung / PD-Messages** | **Nein** nativ am PIO-USB | externer PD-Sniffer / Breakout+Controller |
| **„HomePod sieht genug Power“** | Indirekt (PID/Verhalten/Orange) — nicht als PD-Register | Beobachtung |

**Fazit:** Attach/Enum-Timing = Stärke des RP2350.  
**PD/CC-Wahrheit** = separates Messinstrument. Beides nicht vermischen.

---

## 7. Architekturvorschlag (Empfehlung)

### Empfohlene Lab-Architektur („Power / Data Separation“)

```
                    ┌──────────────────────┐
   30W USB-C PD ───►│ PD-Sink / Injector   │── VBUS+GND ──┐
   Netzteil         │ (+ optional Sniffer) │              │
                    └──────────┬───────────┘              │
                               │ CC owned by sink         │
                               │                          ▼
                    ┌──────────┴───────────┐         ┌─────────┐
   RP2350 PIO-USB ─►│ D+ D− GND only       ├────────►│ HomePod │
   (USB-2 Host)     │ (kein PD am RP2350)  │ USB-C   └─────────┘
                    └──────────────────────┘
                               │
   Mac ◄── Native USB-C CDC ───┘  (Konsole / Logs)
```

### Designregeln

1. **Eine** klare Power-Source-Politik (PD-Sink am Injector).  
2. RP2350 **nur** USB-2 Host auf D+/D− — kein Versuch, PD auf GPIO zu „faken“.  
3. Gemeinsames GND.  
4. Vor HomePod-Timing-Studien: Fixture mit **Maus/Stick** validieren, dann HomePod.  
5. Einen Lauf mit **CC/PD-Trace** dokumentieren (sonst bleibt Orange-Ursache indirekt).

### Explizit nicht empfohlen

- Weiterarbeiten mit dem **getesteten Splitter** für quantitative Boot-Timing-Forschung  
- „Irgend ein OTG-Kabel“ als Power+Data-Lösung  
- Power-Experimente am HomePod-Pad (out of scope; Observation-only)

### Entscheidungsbaum

```
Brauchst du nur Enum/VID/PID am Bus?
  ├─ Ja, und Orange ist egal → Splitter kann Daten zeigen, aber Timing/State sind vergiftet
  └─ Ja, und State soll „normal“ sein → PD-Injector/Breakout-Architektur (oben)

Ist das Ziel SecureROM/DFU?
  └─ Diese Power-Architektur allein erzeugt kein 0x1227 (H-BOOT-004) — nur saubere Observation
```

---

## Ableitung für die nächsten Milestones

| Milestone | Abhängigkeit von Power-Pfad |
|-----------|----------------------------|
| H-BOOT-009 Host-Bring-up (Stick/Maus) | Board-VBUS am PIO-USB reicht meist |
| HomePod Observation ohne Orange | **Blockiert** bis Fixture ≠ kaputter Splitter |
| H-BOOT-010+ Timing-Forschung | Erst nach stabilem Power+Data-Pfad |

---

## Offene Messungen (noch nicht belegt)

1. CC/PD-Trace: Splitter vs. Direkt-Netzteil vs. vorgeschlagene Fixture  
2. Ob HomePod bei **sauberem** VBUS-Inject + RP2350-D+/D− **ohne Orange** und mit `0x12B0` enumeriert  
3. Ob PIO-USB-Port des Waveshare bei fehlendem Geräte-VBUS trotzdem Enum von self-powered USB-C-Breakouts schafft  

---

## Definition of Done (dieses Dokument)

- [x] Fragen 1–7 beantwortet  
- [x] Labels gesetzt  
- [x] Hardware-Empfehlung ausgesprochen  
- [x] Keine Implementierung / keine Exploits / keine Pad-Ansteuerung  

**Nächster Schritt (Hardware, nicht Code):** PD-fähiges Breakout/Injector beschaffen oder spezifizieren; Splitter für quantitative Tests ausmustern.
