# H-BOOT-013 — USB-C Architecture Validation (H-BOOT-012)

**Datum:** 2026-07-20  
**Typ:** Technische Validierung (nicht bauen, nicht bestellen, nicht simulieren)  
**Gegenstand:** `H-BOOT-012_USB_C_DATA_INJECTOR.md`  
**Labels:** **BELEGT** · **WAHRSCHEINLICH** · **UNGEKLÄRT**

---

## Kurzfazit

Die H-BOOT-012-Architektur ist **als Lab-Prinzip spezifikationsnah und durch kommerzielle/Open-Designs gestützt**, aber **kein USB-IF-zertifiziertes Produkt** und in der V1-Form (PD-Decoy + lokales Rp zum HomePod) **nicht die einzige** etablierte Variante.

| Urteil | Bedeutung für H-BOOT-012 |
|--------|---------------------------|
| Kernidee „Power und USB-2-Daten trennen“ | **BELEGT** (Produkte + Spec-Rollenmodell) |
| Zwei getrennte CC-Welten (CHG ≠ HP) | **BELEGT** als korrekte Vermeidung des Splitter-Fails |
| Port-HP = Source (Rp) + Host (D±) | **WAHRSCHEINLICH** normgerecht als klassisches DFP/Source |
| PD-Decoy → neu Source zum HomePod (statt CC-Passthrough) | **WAHRSCHEINLICH** machbar; Optimalität für HomePod **UNGEKLÄRT** |
| HomePod ohne Orange / voller Betrieb | **UNGEKLÄRT** (gerätsspezifisch, nicht spez-beweisbar) |

---

## 1. Ist die USB-C-Rollenverteilung normgerecht?

### Spec-Rahmen (Referenzen)

USB Type-C und USB PD unterscheiden:

| Achse | Rollen | Bedeutung |
|-------|--------|-----------|
| Power | **Source / Sink / DRP** | Wer liefert/nimmt VBUS |
| Data | **DFP / UFP / DRD** | Host- vs. Device-Topologie |
| Kabel | CC, optional VCONN / eMarker | Attach, Orientierung, Kabel-ID |

Quellen (öffentliche Overviews, konsistent mit Spec-Intention):

- USB.org *USB Type-C System Overview* — Power- und Data-Rollen; Swaps über PD  
- ST **TA0357** — „data and power roles can be independently and dynamically swapped using USB PD“  
- TI *Engineer’s Guide / Primer* — Default: Source↔DFP, Sink↔UFP; **Sonderfälle** ausdrücklich: **Sourcing Device**, **Sinking Host**

### Abbildung auf H-BOOT-012

| Port | Geplante Rolle | Norm-Einordnung | Label |
|------|---------------|-----------------|--------|
| Port-CHG ↔ PD-Netzteil | Fixture = **Sink** (+ PD-Decoy), Netzteil = **Source** | Standard Provider/Consumer | **BELEGT** |
| Port-HP ↔ HomePod | Fixture = **Source** (Rp + VBUS), HomePod = **Sink** | Standard Power-Richtung für versorgtes Gerät | **BELEGT** (Power) |
| Port-HP Daten | Fixture/RP2350 = **USB Host (DFP)**, HomePod = **Device (UFP)** | Entspricht Default Source+DFP | **WAHRSCHEINLICH** |
| Gesamte Fixture | Zwei USB-C-Links + Bridge | Kein einzelnes USB-C-Kabel/Port-Produkt; Lab-Zwischenstück | **BELEGT** (so gemeint) / Zertifizierung **UNGEKLÄRT**/nicht Ziel |

**Default-Kopplung Source=DFP / Sink=UFP** spricht **für** Port-HP (Stromquelle + Host), nicht dagegen.

**Fazit §1:** Die Rollenverteilung ist **im Wesentlichen normgerecht**. Die Fixture ist ein **zweistufiges Lab-Gerät**, kein spezifizierter Consumer-Kabeltyp.

---

## 2. Kann der RP2350 nur D+/D− übernehmen, Strom über PD-Decoy?

### USB-2.0-Ebene

Self-powered Devices: Host muss das Gerät nicht speisen; Enumeration läuft über D+/D−/GND.  
→ Prinzip „Host nur Daten, Power woanders“: **BELEGT** (USB 2.0-Modell).

### USB-C-Ebene

Am Stecker zum HomePod müssen trotzdem gelten:

1. Gültiger **CC-Attach** (Source Rp trifft Sink Rd im HomePod)  
2. **VBUS** vom Source-Pfad (hier: aus Decoy-Rail)  
3. **Ein** Host auf D+/D−  

Der RP2350 muss **kein** VBUS treiben. Er darf D+/D−/GND stellen, während die Fixture VBUS+CC stellt.

→ **WAHRSCHEINLICH ja** (elektrisch konsistent); HomePod-Firmware-Akzeptanz: **UNGEKLÄRT**.

### Was die Spec nicht verlangt

Die Spec verlangt **nicht**, dass dieselbe Silikon-Instanz VBUS und USB-Host stellt — nur, dass Port-Partner-Rollen und Signalwege stimmig sind.

---

## 3. Konflikte: Attach, CC, VBUS, Enumeration

| Thema | Risiko in H-BOOT-012 | Bewertung | Label |
|-------|----------------------|-----------|--------|
| **CC-Konflikt (zwei Sources/Sinks auf einer CC)** | Architektur trennt Port-CHG und Port-HP CC | Vermeidet den bekannten Splitter-Fail | **BELEGT** (Designabsicht korrekt) |
| **USB-C Attach-State-Machine** | Source soll VBUS typisch **nach** Sink-Detect enablen. Immer-live `VBUS_rail` vor Stecken kann Spec-Sequenz verletzen | Timing/Policy-Risiko | **WAHRSCHEINLICH** |
| **VBUS-Doppeltreiber** | Pico-PIO-VBUS + Rail gleichzeitig | Architektur verbietet es — **Pflicht** | Konflikt bei Missachtung **BELEGT** möglich |
| **Falsches VBUS-Profil** | Decoy 9/15/20 V vs. HomePod-Erwartung | Geräteschaden / Orange / kein Boot | **WAHRSCHEINLICH** |
| **USB-2 Enumeration** | D± nur Pico; FS-Länge/Impedanz | Unabhängig von PD, wenn Physikalik OK | **WAHRSCHEINLICH** |
| **Power-Policy vs. Daten** | HomePod kann trotz Enum Orange zeigen (Host/Power-UI) | Aus H-BOOT-007/LUNA-HW-008 bekannt | **WAHRSCHEINLICH** |
| **Orientierung / eine CC-Leitung** | Plug verdreht, nur eine CC verdrahtet | Attach aus / intermittierend | **WAHRSCHEINLICH** |
| **PD auf Port-HP fehlt (nur Rp)** | Kein Explicit Contract zum HomePod | Manche Sinks brauchen PD für „voll“ | Für HomePod **UNGEKLÄRT** |

**Kein prinzipieller Spec-Widerspruch** der Form „Host und Fremd-VBUS schließen sich aus“ — im Gegenteil existieren spezifizierte Sonderrollen und Produkte dafür.

---

## 4. Risiken (konsolidiert)

| Risiko | Schwere | Mitigation (Architektur, nicht Bau) |
|--------|---------|-------------------------------------|
| VBUS-Spannung falsch | Hoch | Erst Meter; Bring-up bei 5 V; Profil des bekannten Netzteils messen |
| VBUS immer an ohne CC-Detect | Mittel | Ideal: VBUS-Switch gated by CC-Attach |
| Rp-only reicht HomePod nicht | Mittel–Hoch | Alternative: CC-Passthrough-PD (siehe §6) |
| Pico-VBUS nicht offen | Hoch | Explizit NC |
| Lange D± | Mittel | Kurz, verdrillt, gemeinsames GND |
| Keine USB-IF-Compliance der Fixture | Niedrig (Lab) | Nur Observation, kein Produktclaim |
| Orange trotz „genug Watt“ | Mittel | Erwartbar bis Power-Politik stimmt (H-BOOT-011) |

---

## 5. Spezifikation / Referenz — Support vs. Spannung

### Unterstützt H-BOOT-012

| Referenz | Aussage | Label |
|----------|---------|--------|
| USB Type-C CC **Rp (Source) / Rd (Sink)** | Port-HP Source-Werbung; Port-CHG Sink | **BELEGT** |
| USB PD / Type-C Overviews (USB.org, ST TA0357) | Power- und Data-Rollen **getrennt** / swappbar | **BELEGT** |
| TI Primer: **Sinking Host**, **Sourcing Device** | Power- und Data-Rolle müssen nicht dem Default-Klischee folgen | **BELEGT** |
| USB 2.0 Self-Powered | Host speist Gerät nicht zwingend | **BELEGT** |
| Pololu USB-C Breakout Docs | Rd entfernen → Source / eigenes CC | **BELEGT** |

### Spannungen / Einschränkungen

| Punkt | Inhalt | Label |
|-------|--------|--------|
| Default Attach | Source startet als DFP, Sink als UFP — passt zu Port-HP, erklärt aber nicht automatisch HomePod-UI | **BELEGT** (Default) |
| VBUS-Enable-Policy | Spec-nahe Sources schalten VBUS nach Detect — DIY-Decoy oft „immer an“ | **WAHRSCHEINLICH** Abweichung |
| PD Explicit Contract zum Sink | V1 ohne PD zum HomePod kann unter Spec-„voll“ liegen | **WAHRSCHEINLICH** |
| USB-IF Produktklasse „Data Injector“ | Nicht als zertifizierter Standard-Kabeltyp beanspruchbar | **BELEGT** |

---

## 6. Bekannte Designs mit vergleichbarem Prinzip

| Design | Prinzip | Nähe zu H-BOOT-012 | Label |
|--------|---------|-------------------|--------|
| **Exode USB Power/Data Injector** (Tindie) | Externes PD-Laden + separater Datenhost (CarPlay/AA) | Hoch — Power injizieren, Daten vom Host | **BELEGT** (Produkt existiert) |
| **Essence Engineering USB-C PD Power Splitter** | PD-CC **durchverbunden** Charger↔Device; D± vom Host | Verwandt, aber **CC-Passthrough** statt Decoy+Rp | **BELEGT** |
| **Acroname USB-C-Switch Split Mode** | VBUS / CC / HS-Daten getrennt routbar | Lab-Äquivalent, teurer | **BELEGT** |
| **ChromeOS Servo v4 (Type-C)** | Charge-through Hub: Charger + Host-Daten zum DUT | Institutionelles Debug-Äquivalent | **BELEGT** |
| Passiveive Amazon Charge+Data-Y | CC/PD oft falsch | Gegenbeispiel (H-BOOT-007) | **BELEGT** ungeeignet |

### Wichtige Design-Divergenz

```
H-BOOT-012 V1:     Charger --PD--> [Decoy Sink] --VBUS+Rp--> HomePod
                                      Host D± --------------↗

Essence-ähnlich:   Charger --CC+VBUS PD passthrough--> HomePod
                   Host    --D± only-----------------↗
```

Beide trennen **Datenhost** von **Ladestrom**.  
CC-Passthrough lässt den HomePod **direkt** mit dem Netzteil PD sprechen (oft robuster für „offizielles Laden“).  
Decoy+Rp ist einfacher/billiger, aber der HomePod sieht die Fixture als Source — **nicht** das Apple-Netzteil.

→ Für HomePod könnte Passthrough **überlegen** sein: **WAHRSCHEINLICH**. Ob nötig: **UNGEKLÄRT**.

---

## 7. Validierungsmatrix (Architekturpunkte)

| # | Architekturpunkt | Urteil |
|---|------------------|--------|
| A1 | Port-CHG = PD-Sink gegenüber Netzteil | **BELEGT** |
| A2 | Port-HP = Power-Source gegenüber HomePod | **BELEGT** |
| A3 | Port-HP = USB Host (DFP) auf D± | **WAHRSCHEINLICH** |
| A4 | Power- und Data-Rollen dürfen entkoppelt werden | **BELEGT** (Spec + TI-Sonderrollen) |
| A5 | RP2350 nur D+/D−/GND, kein VBUS zum HomePod | **WAHRSCHEINLICH** (Prinzip **BELEGT**, Umsetzung Lab) |
| A6 | Getrennte CC-Welten CHG ≠ HP | **BELEGT** (gegen Splitter-Fail) |
| A7 | Gemeinsames GND Pflicht | **BELEGT** |
| A8 | Genau ein USB-Host | **BELEGT** |
| A9 | PD-Decoy + lokales Rp ausreichend für HomePod | **UNGEKLÄRT** |
| A10 | CC-Passthrough-Alternative | **BELEGT** als bekanntes Muster; Vorteil HomePod **WAHRSCHEINLICH** |
| A11 | Kein Konflikt Host↔Fremdversorgung im Prinzip | **BELEGT** (Produkte + Spec) |
| A12 | Attach/VBUS-Timing DIY voll Spec-konform | **WAHRSCHEINLICH** / oft **UNGEKLÄRT** ohne gated VBUS |
| A13 | USB-2-Enum unabhängig von PD | **WAHRSCHEINLICH** |
| A14 | Orange-frei bei korrekter Fixture | **UNGEKLÄRT** (Zielmessung) |
| A15 | Architektur USB-IF-zertifizierbar als Kabel | **BELEGT** nein / nicht Ziel |

---

## 8. Gesamturteil zu H-BOOT-012

| Aussage | Label |
|---------|--------|
| Architektur ist **technisch legitim** und spezifikationsnah | **WAHRSCHEINLICH** → stark gestützt (**BELEGT**-Anteile dominant) |
| Architektur ist die **einzige** richtige Lösung | **BELEGT** nein — CC-Passthrough ist etablierte Alternative |
| Architektur löst den **bekannten Splitter-Fehler** strukturell | **BELEGT** (getrennte CC) |
| Architektur garantiert HomePod-Normalbetrieb | **UNGEKLÄRT** |

**Empfehlung für spätere Hardware-Freigabe (kein Bestellen hier):**

1. Primärprinzip beibehalten: **ein Host, Power separat, CC nicht Y-verdrahten**.  
2. Zwei Kandidaten parallel denken:  
   - **012-A:** Decoy + Rp (billig)  
   - **012-B:** Essence-ähnlich CC+VBUS-Passthrough + D± vom Pico (**WAHRSCHEINLICH** näher am „Netzteil lädt wie immer“)  
3. Erfolgskriterien vor Bau festlegen: Power-only-LED normal; dann Enum; Orange-frei; VID/PID.

---

## DoD

- [x] Fragen 1–6 beantwortet  
- [x] Spec-/Produkt-Referenzen genannt  
- [x] BELEGT / WAHRSCHEINLICH / UNGEKLÄRT je Architekturpunkt  
- [x] Nicht gebaut, nicht bestellt, nicht simuliert  

Verwandt: `H-BOOT-011` · `H-BOOT-012` · `H-BOOT-007`
