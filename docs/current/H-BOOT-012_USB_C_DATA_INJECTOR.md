# H-BOOT-012 — USB-C Data Injector Architecture

**Datum:** 2026-07-20  
**Typ:** Architektur / Hardwareempfehlung (nicht bauen, nicht bestellen)  
**Policy:** Observation only — kein Exploit, kein Pad-Drive  
**Vorläufer:** `H-BOOT-011_POWER_PATH_ANALYSIS.md`

Labels: **BELEGT** · **WAHRSCHEINLICH** · **HYPOTHESE**

---

## 0. Zielbild

Eine Fixture, die **einen** HomePod-USB-C-Port so bedient:

| Domäne | Wer | Was |
|--------|-----|-----|
| Power | Externes PD-Netzteil → Fixture | Korrektes Sink am Netzteil, Source-Präsentation zum HomePod |
| CC/PD | Fixture (nicht RP2350) | Rollen klar, kein Y-Splitter-Chaos |
| USB-2-Daten | **Nur** RP2350 PIO-USB | D+/D− Host |
| Masse | Gemeinsames GND | Pflicht |
| Hosts | Genau **ein** USB-Host | RP2350 — niemals Netzteil-Daten + Pico parallel |

```
 PD-Netzteil (Source)          RP2350 (USB-2 Host)
        │ CC+VBUS                      │ D+ D− GND
        │ (kein D+/D− nötig)           │ (kein VBUS zum HomePod)
        ▼                              ▼
   ┌────────────────────────────────────────────┐
   │         USB-C DATA INJECTOR FIXTURE         │
   │  Port-CHG: Sink+PD     Port-HP: Source-CC   │
   │  VBUS_rail ──────────────────────► VBUS_HP  │
   │  GND ════════════════════════════════ GND   │
   │                    D+/D− ◄────────── D+/D−  │
   └───────────────────────┬────────────────────┘
                           │ USB-C
                           ▼
                        HomePod
                           │
 Mac ◄── Native USB CDC ── RP2350 (Konsole)
```

---

## 1. Geeignete USB-C-PD-Sink-Controller

Sink-Controller sitzen **nur am Netzteil-Port** (Port-CHG). Sie holen VBUS; sie sprechen **nicht** mit dem HomePod als zweiter Host.

| Controller | Typ | MCU nötig? | Typische Nutzung | Eignung Injector |
|------------|-----|------------|------------------|------------------|
| **CH224K** | PD Sink / Decoy | Nein (Pin-Select) | Trigger-Module 5/9/12/15/20 V | **Empfohlen (günstig)** |
| **IP2721** | PD Sink / Decoy | Nein (SEL) | ZY12PDN-ähnliche Boards | **Empfohlen (günstig)** |
| **ZY12PDN** (Modul) | fertiges Trigger-Board | Nein | Hobby-PD-Trigger | **OK** als Modul |
| **FUSB302** | Type-C/PD PHY | Ja (I²C + Firmware) | Reclaimer Labs Breakout | Flexibel, teurer, mehr Aufwand |
| **STUSB4500** | PD Sink | Optional NVM/I²C | ST Eval | Lab-tauglich, nicht billigste |
| **TCPC + MCU** (z. B. HUSB238) | Sink | oft minimal | Adafruit/Seeed Module | Mittelweg |

**Empfehlung V1:** fertiges **CH224K- oder IP2721-Trigger-Modul**, fest auf ein bekanntes Profil (zuerst **5 V** zum sicheren Bring-up, dann Profil des bewährten ~30-W-Netzteils / Apple-ähnliches PDO — **messen**, nicht raten).

**Nicht** am Pico PD auf GPIO nachbauen.

---

## 2. USB-C-Breakout-Boards

| Board | Pins | CC onboard | Rolle | Nutzen |
|-------|------|------------|-------|--------|
| **Pololu USB 2.0 Type-C Breakout** | VBUS, D±, CC, SBU, GND | 5,11 kΩ Rd (Sink) — **entfernbar** | Port-CHG Basis oder Messpunkt | Sehr gut dokumentiert |
| **Adafruit USB-C Breakout (Downstream)** | VBUS, D±, CC, SBU | 5,1 kΩ Rd | Sink-ähnliche Defaults | Gut für Lab |
| **SparkFun USB-C Breakout** | VBUS, D±, CC | Rd für Sink | Hobby | OK |
| USB-C **Plug**-Breakout / Pigtail | — | — | Port-HP Richtung HomePod | Stecker in HomePod-Buchse |

**Wichtig:** Fertige Breakouts mit **festen Rd** sind am **HomePod-Port falsch**, wenn dort eine **Source**-Präsentation nötig ist. Rd-Widerstände am Port-HP **entfernen** und durch **Rp** ersetzen (siehe §3).

Am **Port-CHG** (zum Netzteil): Rd bzw. PD-Sink-IC — Breakout-Rd oft **ersetzen** durch Trigger-Modul-CC.

---

## 3. CC-Controller / CC-Terminierung

Zwei **getrennte** CC-Welten — das ist der Kern gegen Splitter-Fail (**BELEGT** H-BOOT-007).

### Port-CHG → PD-Netzteil

| Signal | Einstellung |
|--------|-------------|
| Rolle | **Sink (UFP)** |
| CC | PD-Sink-IC (CH224K/IP2721/…) **oder** Rd 5,1 kΩ nur für Default-5-V ohne PD |
| D+/D− | **offen / nicht verdrahtet** |

### Port-HP → HomePod

| Signal | Einstellung |
|--------|-------------|
| Rolle | **Source (DFP)** aus Sicht des HomePod |
| CC | **Rp** nach VBUS (Default USB Type-C Current): z. B. **56 kΩ** (Default USB), **22 kΩ** (1,5 A), **10 kΩ** (3 A) — je nach Lab-Policy |
| PD zum HomePod | Optional später (komplex); V1 oft **Type-C Current + VBUS** reicht zum Testen — Erfolg ohne Orange = Messgröße (**HYPOTHESE**) |
| D+/D− | Nur von RP2350 |

**Konfliktvermeidung:** CC1/CC2 von Port-CHG und Port-HP **niemals** durchverbinden.

---

## 4. VBUS-Sense

| Messpunkt | Zweck | Anbindung |
|-----------|--------|-----------|
| `VBUS_CHG` | Hat das Netzteil geliefert? | Teiler → RP2350 ADC **oder** externes USB-C-Powermeter |
| `VBUS_HP` | Was sieht der HomePod? | Teiler → ADC; Vergleich CHG vs HP |
| Schwellen | Log: „Power OK“ vor Enum | Firmware später (nicht Teil dieses Docs) |

**Empfehlung:** Inline-USB-C-Spannungs-/Strommesser am Netzteil **plus** optionaler ADC-Teiler (z. B. 100 kΩ/20 kΩ bei ≤20 V, Schutz-Zener) auf freiem RP2350-GPIO/ADC.

PIO-USB-**VBUS vom Waveshare nicht** mit `VBUS_HP` verbinden (siehe §5).

---

## 5. D+/D− Routing

| Regel | Begründung |
|-------|------------|
| Nur **ein** Paar D+/D−: RP2350 ↔ HomePod | Zwei Hosts = Spec-Verstoß / Bus-Kampf |
| Kurz, verdrillt, gemeinsame GND-Referenz | FS 12 Mbit/s, Störarmut |
| Series **27–33 Ω** optional nah am Host (wie USB-PHY) | Signalintegrität; PIO-USB hat teils schon Pad-Einstellung |
| **Kein** D+/D− zum PD-Netzteil | Netzteil ist nur Power-Source |
| Waveshare **PIO-USB-VBUS abklemmen** | Verhindert zweiten VBUS-Treiber / 5-V-Konflikt |

Praktisch: Kabel/Adapter Port-HP so wählen, dass nur D+/D−/GND vom Pico-Port kommen; VBUS-Ader offen oder entfernt.

---

## 6. Blockschaltplan

```
                    ┌─ USB-C PD NETZTEIL (Source) ─┐
                    │  VBUS  CC1/CC2  (D± unused)  │
                    └────────────┬─────────────────┘
                                 │
                    ┌────────────▼─────────────────┐
                    │ Port-CHG                      │
                    │ PD-SINK (CH224K / IP2721)      │
                    │ CC = Sink-Protokoll            │
                    │ D± = NC                        │
                    │ VBUS_out ──► VBUS_rail         │
                    └────────────┬─────────────────┘
                                 │
              ┌──────────────────┼──────────────────┐
              │                  │                  │
              ▼                  ▼                  ▼
         VBUS_sense         VBUS_rail            GND ★
         (ADC/Meter)             │
                                 │
                    ┌────────────▼─────────────────┐
                    │ Port-HP                       │
                    │ CC = Rp → VBUS (Source Adv.)  │
                    │ VBUS ← VBUS_rail              │
                    │ D+ ←──────────────────── D+   │
                    │ D− ←──────────────────── D−   │
                    │ GND ←─────────────────── GND★ │
                    └────────────┬─────────────────┘
                                 │ USB-C zum HomePod
                                 ▼
                              HomePod
                                 ▲
                    ┌────────────┴─────────────────┐
                    │ RP2350-PiZero                  │
                    │ PIO-USB: D+ D− GND only        │
                    │ VBUS_PIO = NC / offen           │
                    │ Native USB-C → Mac CDC          │
                    └───────────────────────────────┘

★ = Sternpunkt / gemeinsame Masse (CHG, HP, Pico)
```

**Zustandsreihenfolge (logisch):**

1. Netzteil steckt → PD-Sink negotiiert → `VBUS_rail` stabil  
2. HomePod steckt → sieht Source (Rp)+VBUS → bootet/verbraucherseitig OK  
3. RP2350 Host aktiv → Enum auf D+/D−  
4. Logger: Power-OK-Zeitstempel, dann Attach/VID/PID  

---

## 7. Stückliste (BOM) — Architektur, nicht Bestellauftrag

### Variante A — günstigste umsetzbare Lab-Fixture (**Empfehlung**)

| # | Teil | Menge | Rolle | Grobe Preislage |
|---|------|-------|-------|-----------------|
| 1 | USB-C PD Sink Modul (CH224K **oder** IP2721/ZY12PDN-Klasse) | 1 | Port-CHG PD | niedrig |
| 2 | USB-C Breakout mit zugänglichem CC (Pololu/Adafruit/SparkFun) | 1–2 | Port-CHG und/oder Mess | niedrig |
| 3 | USB-C **Plug**-Pigtail / Breakout Richtung HomePod | 1 | Port-HP | niedrig |
| 4 | Rp-Widerstände (56k / 22k / 10k, 1 %) | 2–4 | Source-CC zum HomePod | Cent |
| 5 | Draht, verdrilltes D±-Paar, Steckleisten | — | Routing | niedrig |
| 6 | Optional: Schottky / Ideal-Diode auf VBUS_rail | 1 | Rückspeiseschutz | niedrig |
| 7 | Optional: Spannungsteiler + Schutz für ADC | 1 | VBUS-Sense | Cent |
| 8 | Vorhanden: ~30-W USB-C-PD-Netzteil | 1 | Source | **BELEGT** nutzbar |
| 9 | Vorhanden: Waveshare RP2350-PiZero | 1 | USB-2-Host + CDC | vorhanden |
| 10 | Optional: USB-C Power Meter (inline) | 1 | Verify vor HomePod | mittel |

**Geschätzte Zusatzkosten Fixture allein:** oft im Bereich **~20–50 €**, je nach Bezugsquelle (Orientierung, keine Bestellung).

### Variante B — programmierbar (Lab später)

| Teil | Rolle |
|------|--------|
| FUSB302 Breakout + kleines MCU | Port-CHG PD flexibel |
| zweites Type-C/PD als Source zum HomePod | echte PD-Source-Seite |
| PD-Sniffer | CC-BMC Trace |

Teurer, mehr Software — erst sinnvoll, wenn Variante A Orange/Enum nicht klärt.

### Explizit **nicht** auf die BOM

| Teil | Grund |
|------|--------|
| Passiver Charge+Data-Y-Splitter | **BELEGT** ungeeignet |
| Zweiter USB-Host (Hub „zur Sicherheit“) | Host-Konflikt / Timing vergiftet |
| usbliter8 / Pad-Hardware | out of scope |

---

## 8. Günstigste umsetzbare Lösung — Entscheidung

### Gewählt: **Variante A — „PD-Decoy + getrennte CC + D± vom Pico“**

| Kriterium | Bewertung |
|-----------|-----------|
| Löst Splitter-Problem (getrennte CC) | Ja |
| RP2350 nur D+/D− | Ja |
| Ein Host | Ja |
| Gemeinsames GND | Ja (Sternpunkt) |
| Kosten / Komplexität | Minimal sinnvoll |
| PD zum HomePod voll spezifikationsrein | Nein (V1: Type-C Rp + VBUS) — ggf. später Variante B |

### Bring-up-Sequenz (wenn später gebaut — hier nur Plan)

1. Nur Port-CHG + Meter: gewünschtes VBUS-Profil verifizieren  
2. Port-HP ohne Pico: HomePod nur Power → LED normal? (**Messkriterium**)  
3. D± vom Pico dazuschalten (VBUS_PIO offen): Enum? Orange?  
4. Erst dann Timing-Forschung  

### Restrisiken (**HYPOTHESE**)

- HomePod verlangt ggf. **PD-Source-Messages**, nicht nur Rp+VBUS → dann Variante B  
- Falsches VBUS-Profil (zu hoch/niedrig) → Schadenrisiko → immer erst Meter, erst 5 V-Lab, Gehäuse/Specs beachten  
- Lange D±-Leitungen → Enum instabil → kürzen  

---

## DoD dieses Dokuments

- [x] PD-Sink-Controller bewertet  
- [x] Breakouts / CC / VBUS-Sense / D± Routing beschrieben  
- [x] Blockdiagramm  
- [x] BOM + günstigste Lösung benannt  
- [x] Nicht gebaut, nicht bestellt  

**Nächster Schritt (Mensch):** BOM-Variante A freigeben oder ablehnen; bei Freigabe erst Meter-Setup, dann HomePod-Power-only, dann Daten.
