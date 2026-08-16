# HomePod mini — Platinen-Kartierung (nur öffentliche Quellen)

**Datum:** 2026-07-11  
**Gerät:** HomePod mini · `AudioAccessory5,1` · `B520AP` · CPID `0x8006` · Modell **A2374**  
**Methode:** Teardown-Fotos, IC-Guides, Recycler-PDF, Foren — **keine** elektrischen Verbindungen, **kein** Öffnen am Projektgerät  
**Bezug MRE:** `docs/MRE_DFU_INFRASTRUCTURE_ANALYSIS.md` (SWDName → MRE → **externes** Fixture, nicht PCB-Silkscreen)

**Vertrauensstufen:** **[OK]** mehrfach belegt · **[~]** plausibel · **[?]** offen · **[−]** ausgeschlossen (öffentlich)

---

## 1. Auftrag und Grenzen

| Erlaubt | Nicht erlaubt |
|---------|---------------|
| Vorhandene Boardfotos / Teardowns auswerten | Löten, Pogo-Kontakt, Messung |
| Öffentliche Platinenbezeichnungen (`820-…`, IC-Markings) | Gerät öffnen (außer später explizit freigegeben) |
| Service-Pads vs. Produktions-Testpunkte **hypothesen** markieren | Gorilla/Kong/… als PCB-Text erwarten |
| Spuren SWD / UART / Reset / Boot-Strap **kartieren** | Annahme: Gen1-HomePod-Debugport gilt für mini |

---

## 2. Quellenindex

| Quelle | Inhalt | URL |
|--------|--------|-----|
| **iFixit Teardown** | Board Top/Bottom, S5-SiP-Tochterplatine, X-Ray | [HomePod Mini Teardown](https://www.ifixit.com/News/49645/homepod-mini-round-full-of-sound-and-now-torn-down) |
| **iFixit IC Guide** | Side 1/2 Chip-Liste | [IC Identification](https://www.ifixit.com/Guide/HomePod+Mini+IC+Identification/141641) |
| **MacRumors ouimetnick** | HD-Fotos, 12-pol. Strom-FFC, Demontage | [Teardown-Thread](https://forums.macrumors.com/threads/homepod-mini-teardown.2269359/) |
| **9to5Mac** | Demontage-Ablauf, reparaturfeindlich | [Artikel](https://9to5mac.com/2020/11/18/homepod-mini-teardown-reveals-nearly-impossible-repairs-and-non-removable-power-cord/) |
| **Apple Recycler Guide** | Gehäuse-Schichten, „Main logic board“ | [PDF A2374](https://www.apple.com/recycling/recycler-guides/pdf/products/homepod/HomePod_Mini_Recycler_Guide_English.pdf) |
| **TechInsights** | S5, 1 GB LPDDR, 32 GB NAND (SiP-Paket) | [Blog](https://www.techinsights.com/blog/teardown/apple-homepod-mini-teardown) |
| **The Apple Wiki — SWD** | **Externe** Probe-Codenames (Gorilla, Kong, …) | [Serial Wire Debug](https://theapplewiki.com/wiki/Serial_Wire_Debug) |
| **The Apple Wiki — T8006** | APL1W82, gemeinsamer SiP mit Watch S5 | [T8006](https://theapplewiki.com/wiki/T8006) |
| **homepwn (Elcomsoft/tihmstar)** | **Nur Gen1-HomePod** Bottom-Pogo | [GitHub](https://github.com/Elcomsoft/homepwn) |
| **Repair-Dump (RU)** | Hinweis `820-xxxxx`, CD3217 am Plattenrand | [remont-aud](http://www.test.remont-aud.net/dump/audio/apple_homepod_mini_shassi_main_board_820_xxxxx/73-1-0-136596) |

**Im Repo:** keine eigenen Boardfotos unter `hardware/` (nur `usbliter8`-Referenz).

---

## 3. Wichtigste Vorab-Einordnung

### 3.1 Gen1 HomePod ≠ HomePod mini

| Merkmal | HomePod (1. Gen) | HomePod mini |
|---------|------------------|--------------|
| Bottom-Debug-Pogo | **Dokumentiert** (homepwn: USB+UART 1,8 V) | **[−]** kein öffentlich dokumentiertes Pogo-Array |
| Zugang | Gummifuß/Fußring, Hitze, Kleber | Gummiring + Torx, **kein** gleicher Port-Pinout |
| UART-Pads (community) | TX, RX, CTRL, D±, GND | **[?]** nicht in Community-Pinout |
| Consumer-USB | Über Debug-Adapter | **USB-C Netzteil** (extern) |

**Schluss:** Alle homepwn-Pinouts gelten **nicht** 1:1 für `AudioAccessory5,1`.

### 3.2 Gorilla / Kong / Kanzi / HIDBridge

Laut [The Apple Wiki — Serial Wire Debug](https://theapplewiki.com/wiki/Serial_Wire_Debug) sind das **externe Apple-Service-Probe-Typen** (Kabel/Fixture-Namen in MobileDevice-Strings), **keine** erwarteten Silkscreen-Labels auf der HomePod-mini-Platine.

| Name | Typ (öffentlich) | Bezug mini-PCB |
|------|------------------|----------------|
| GorillaSWD | 30-Pin-Probe | **[−]** kein PCB-Label |
| KongSWD / KanziSWD | Lightning-Probe | **[−]** mini hat kein Lightning |
| ChimpSWD | USB-C-Probe | **[~]** thematisch USB-C, aber **Fixture**, nicht TI CD3217-Pads |
| HIDBridgeSWD | HID-SWD-Brücke | **[−]** extern |
| ParrotSWD | Wireless (Watch S7+) | **[−]** Watch-spezifisch |

---

## 4. Gehäuse → Logic Board (Topologie)

```
[ USB-C Netzteil (extern) ]
         │
         ▼
[ Netzkabel 12-pol FFC ] ──► Main Logic Board
         │
         ├── Side A (nach außen / LED-Seite): 19× RGB, Ambient-Light, LP5030
         │
         └── Side B (nach innen / S5-Seite): S5-SiP-Tochterplatine (BGA),
             4× integrierte Elkos, Audio/RF/USB-ICs
```

| Schicht | Öffentlich beschrieben | Debug-Relevanz |
|---------|-------------------------|----------------|
| Gummifuß unten | Kleber + 3× T6 + 1× T10 | **[−]** keine Elektro-Pads (nur Schrauben) |
| 8× Gummi-Schraubkappen | Oben + unten, T6 | **[−]** reine Mechanik, **kein** SWD |
| Touch-Flex oben | Digitizer + Mikrofon-Flex | Produktions-Flex, kein dokumentierter Debug-Header |
| Mid-Ring | Passivradiatoren, L-Heatspreader | **[?]** keine öffentlichen Testpad-Karten |
| Main Logic Board | ~kreisförmig, „820-xxxxx“ **[~]** | Siehe §5 |
| S5-SiP Daughterboard | APL1W82 + RAM (Hynix), BGA zur Main | SWD/UART **innerhalb** SiP/BGA — nicht pad-bar ohne Rework |

---

## 5. Spur-für-Spur-Kartierung

### 5.1 SWDIO / SWCLK

| Aspekt | Befund | Stufe |
|--------|--------|-------|
| Exposed SWD-Pads auf Main-Board-Fotos | In iFixit/MacRumors **nicht** benannt oder markiert | **[?]** |
| S5/T8006 SiP | Gleicher Die wie Watch S5; SWD typisch **SiP-intern** oder Factory-only | **[~]** |
| Watch S5 | Strap-Slot-Diagnostic-Port (iBUS/AWRT 6-pin) — **anderes Gehäuse** | **[OK]** Watch-only |
| HomePod mini | **Kein** analoger versteckter Slot-Port in Teardowns | **[−]** |
| MRE `CopySerialDeviceSWDName` | Erwartet **Fixture-Name**, nicht Pad-Label | **[OK]** statisch |

**Einordnung:** Öffentlich **keine** identifizierbaren SWDIO/SWCLK-Testpads am HomePod mini. SWD-Zugang — falls überhaupt — wäre vermutlich **Factory-Fixture** (Dock-Channel / nicht veröffentlichte Service-Platine), nicht Consumer-Teardown-Niveau.

### 5.2 UART TX / RX

| Kandidat | Beschreibung | UART? | Stufe |
|----------|--------------|-------|-------|
| **USB-C Pfad (extern)** | Netzteil → Gerät; Host sieht Mux `0x12B0` / Recovery `0x1281` | Protokoll-USB/Lockdown, **kein** dokumentiertes Ro-UART am Gehäuse-USB-C | **[OK]** |
| **TI CD3217B12** | USB-C-Controller auf Main (Side B, iFixit) | USB-PD/Data — **nicht** gleich SoC-UART | **[OK]** IC-Rolle |
| **Gen1-HomePod TX/RX** | Bottom-Pogo, **1,8 V** | Gilt **nicht** für mini | **[−]** |
| Kleine unbeschriftete Pads auf Fotos | In MacRumors-HD teils sichtbar, **ohne** Pinout | **[?]** — erst nach High-Res-Zuordnung / Service-Schema |

**MobileDevice-Hinweis:** `PSDProbeCopyBSDSerialPathForUART`, `uart-hpm-rids` → Factory-UART-HPM-Pfad, nicht veröffentlichte Pad-Liste.

### 5.3 Reset

| Kandidat | Befund | Stufe |
|----------|--------|-------|
| Sichtbarer Reset-Taster | In Teardowns **nicht** beschrieben | **[−]** |
| Reset über USB/Lockdown | `EnterRecovery`, Restore — **logisch**, nicht Pad | **[OK]** Host-Pfad |
| PMIC / S5-Reset | Apple 338S00553-A0 neben SiP — Reset vermutlich intern | **[~]** |

### 5.4 Boot-Strap

| Aspekt | Befund | Stufe |
|--------|--------|-------|
| Beschriftete Strap-Pads | Öffentlich **nicht** dokumentiert | **[?]** |
| DFU-Einstieg Consumer | USB-Recovery `0x1281`, kein Hardware-Strap in Guides | **[OK]** |
| `ApInRomDFU` (IPSW) | DFU-Payload für `b520` vorhanden — **Firmware**, kein Strap-Beweis | **[OK]** |

### 5.5 Testpads (allgemein)

| Typ | Beispiele (öffentlich) | Service vs. Produktion |
|-----|----------------------|-------------------------|
| **Mechanische Abdeckungen** | 8× Gummi über Torx | **[−]** Produktion/Montage, **keine** Elektro-Pads |
| **Elko-Stummel (4×)** | Side B, integriert in PCB | Audio/Power — **kein** Debug **[OK]** |
| **Speaker-Terminal-Ringe** | Schraubanschluss Woofer | Audio-Produktion **[OK]** |
| **Kleine goldene/kupferne Flächen** | Auf MacRumors-Fotos teils sichtbar | **[?]** — ohne Schema: unklar ob ICT/Flying-Probe vs. Service |
| **Unbestückte 0201/0402-Stellen** | typisch ICT | Produktion **[~]** |
| **Rand-IC „leicht abzubrechen“** | Repair-Dump: CD3217 (USB-PD) am **Plattenrand** | Service-Rework-Risiko, **kein** SWD-Nachweis **[~]** |

**Regel für spätere Priorisierung (noch nicht messen):**

1. **Service-Kandidat:** gruppierte, symmetrische Pad-Reihen nahe USB-C-Controller, SoC-Tochterplatine oder FFC — **wenn** in Service-Leak/820-Schema benannt.
2. **Produktion wahrscheinlich:** verstreute Einzelpads, Via-Farmen, unbestückte NP0/C0G-Nähe RF.
3. **Irrelevant:** Schraubkappen, Elko-Pads, Lautsprecher-Schrauben.

### 5.6 Dock- / Debug-Connector

| Connector | Lage (Teardown) | Funktion (öffentlich) | Debug? |
|-----------|-----------------|----------------------|--------|
| **12-pol FFC Strom** | Logic Board Rückseite, schwer lösbar | Netzkabel vom USB-C-Adapter | **[~]** Power+ evtl. Daten — **Pinout nicht öffentlich** |
| **Touch/Digitizer FFC** | Oben | Kapazitiv | **[−]** |
| **Mikrofon-Flex** | Seitenwand | MEMS | **[−]** |
| **Sensor-Flex unten** | TI HDC2010 Feuchte/Temperatur | Umwelt **[OK]** iFixit |
| **Gen1 Bottom-Pogo** | — | existiert **nicht** auf mini | **[−]** |

**12-pol FFC** ist der **einzige** dokumentierte interne Mehrpol-Connector mit potenzieller Signalführung — aber Community nennt ihn **Stromversorgung**, kein bestätigtes UART/SWD-Pinout.

### 5.7 T8006 / S5-nahe Testpunkte

| Element | Platzierung (iFixit) | Testpunkt-Nähe |
|---------|---------------------|----------------|
| **APL1W82 (S5/T8006)** | SiP auf **Tochter-PCB**, BGA zur Main | Pads **nicht** am SiP-Rand zugänglich (Resin/BGA) **[OK]** |
| **338S00553-A0 PMIC** | Direkt neben SiP | **[?]** evtl. Power-ICT-Pads, nicht SWD |
| **Winbond W25Q80 8 Mb NOR** | Side B | SPI-Flash — Factory/ICT **[~]**, kein User-SWD |
| **SK Hynix LPDDR (im SiP)** | im Package | **[−]** nicht pad-bar |

**Watch-Vergleich (nur Architektur):** T8006 in Watch S5 hat **externen** 6-pol Diagnostic-Port im Gehäuse — beim HomePod mini **fehlt** das mechanische Äquivalent in allen öffentlichen Teardowns.

### 5.8 Gorilla / Kong / Kanzi / HIDBridge auf der Platine

**Ergebnis: [−] nicht zu erwarten.**  
Diese Strings sind **Host-seitige Fixture-IDs** (MobileDevice + The Apple Wiki). Auf veröffentlichten HomePod-mini-Boardfotos erscheinen sie **nicht** als Silkscreen.

---

## 6. Bestückungsseiten (IC-Karte → Debug-Nähe)

### Side B — „S5-Seite“ (nach innen)

| IC | Rolle | Debug-Spur |
|----|-------|------------|
| Apple APL1W82 | SoC T8006 | SWD/UART intern **[~]** |
| Apple 338S00553-A0 | PMIC | Power/Debug **[?]** |
| TI CD3217B12 | USB-C | USB-PD **[OK]** — Consumer-Pfad |
| Winbond W25Q80 | 8 Mb NOR | SPI ICT **[~]** |
| AD SSM3582A | Class-D Amp | Audio **[−]** |
| Nordic nRF52833 | Thread/BLE | RF **[−]** |
| USI 339M00117 | WiFi/BT | RF **[−]** |

### Side A — LED-Seite (nach oben)

| IC | Rolle | Debug-Spur |
|----|-------|------------|
| TI LP5030 (×2) | RGB | **[−]** |
| AMS Ambient Light | Sensor | **[−]** |
| TI TPS55340 / TPS62130 | Power | **[~]** |

---

## 7. Abgleich Software ↔ Platine

| Software-Spur | Platinen-Äquivalent (öffentlich) |
|---------------|----------------------------------|
| USB Recovery `0x1281` | USB-C + CD3217 + S5 BootROM **[OK]** — **ohne** extra Pads |
| `MREPutIntoDFU` + SWDName | Externes Fixture, nicht Bottom-Pogo mini **[OK]** |
| `IOUserDockChannelSerial*` (MobileDevice) | Vermutlich **Factory-Dock**, nicht im Teardown **[?]** |
| IPSW DFU `iBSS.b520` | Payload vorhanden; Hardware-Einstieg unveröffentlicht **[OK]** |

---

## 8. Was öffentlich fehlt

| Lücke | Auswirkung |
|-------|------------|
| Vollständiges `820-0xxx` Schema | Keine TP-Bezeichner SWDIO/SWCLK/UART |
| 12-pol FFC Pinout | Unklar ob reine Versorgung |
| High-Res mit Pad-Silkscreen | MacRumors/iFixit reichen für **Hypothesen**, nicht für Pinout |
| Apple-internal Fixture-Dock für mini | **[?]** — analog Gen1/homepwn **nicht** belegt |
| Gorilla/Kong auf PCB | **[−]** |

---

## 9. Nächste Schritte (weiterhin ohne elektrischen Kontakt)

1. **Referenzfotos archivieren** — iFixit Full-Image + MacRumors Attachments lokal spiegeln (URLs in §2), Side A/B markieren.
2. **820-Nummer** vom eigenen Board lesen — **erst** wenn Öffnen freigegeben; mit Repair-Leaks abgleichen.
3. **Pad-Kandidaten nummerieren** — auf Side B Foto: Regionen USB-C-IC, SiP-Tochter, FFC, RF-Kante (reine Bildannotation).
4. **Gen1 homepwn explizit ausschließen** — in Hardware-Docs verlinken, Verwechslungsgefahr minimieren.
5. **Watch-S5-Diagnostic-Port** nur als **SiP-Architektur-Referenz**, nicht als mini-Pinout übernehmen.
6. **Erst nach Schema/Leak oder Apple-Service-Dokument:** Service-Pads vs. ICT trennen — **dann** ggf. kontaktierfreie Continuity (Multimeter) diskutieren.

---

## 10. Kurzfazit

| Spur | Öffentlicher Stand |
|------|-------------------|
| SWDIO / SWCLK | **[?]** keine benannten Pads; SiP/BGA |
| UART TX/RX | **[?]** kein mini-Pinout; Gen1-Pinout **[−]** |
| Reset / Boot-Strap | **[?]** / Host-Recovery **[OK]** |
| Testpads | Kleine Flächen sichtbar, **unbenannt** |
| Dock/Debug-Connector | **12-pol FFC** **[~]** einziger interner Mehrpol |
| T8006/S5-nah | SiP-Tochterplatine — **kein** pad-level Zugang |
| Gorilla/Kong/… | **[−]** externe Fixtures, **keine** PCB-Labels |

**Für Luna/MRE:** Der statisch belegte PutIntoDFU-Pfad erwartet ein **externes Apple-SWD-Fixture** (Host-String), nicht dokumentierte Bottom-Pads am HomePod mini. Consumer-Zugang bleibt **USB-C** (Normal/Recovery); Hardware-DFU-Pads sind mit öffentlichen Mitteln **noch nicht kartiert**.

---

## 11. Verweise im Repo

| Dokument | Inhalt |
|----------|--------|
| `docs/MRE_DFU_INFRASTRUCTURE_ANALYSIS.md` | SWDName → MRE → Fixture |
| `docs/phase4_luna_hardware_research.md` | Track 4 Deliverables |
| `docs/t8006_verification.md` | CPID/Board live |
| `docs/dfu_research_homepod.md` | DFU/Recovery ohne Hardware-Pads |
| `hardware/usbliter8/` | USB-Exploit-Referenz (nicht aktiv) |
