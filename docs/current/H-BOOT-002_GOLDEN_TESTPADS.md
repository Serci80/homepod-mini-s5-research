# H-BOOT-002 — Goldene Testpads HomePod mini (S5 / B520)

**Datum:** 2026-07-18  
**Gerät:** AudioAccessory5,1 · Board `B520AP` · SoC S5 (`t8006` / CPID `0x8006`) · Modell A2374 · FCC `BCG-A2374`  
**Anlass:** DMM-Kontakt an goldenen Pads unter laufendem USB-BootedOS → Finder-Doppelanzeige; PID blieb `0x12B0`; USB/Mux weiterhin 1× Gerät.

**Labels:** **BELEGT** · **WAHRSCHEINLICH** · **HYPOTHESE**

---

## 0. Kurzfazit

| Aussage | Label |
|---------|--------|
| HomePod **Gen1** (A1639) hat einen öffentlich reverse-engineerten Bottom-Debug-Port (USB + 1,8 V UART) | **BELEGT** |
| Dieselbe Pinout-/Adapter-Literatur gilt **nicht** für HomePod **mini** (A2374) | **BELEGT** (andere Mechanik: USB-C-Kabel + CD3217; Projekt-Conclusio) |
| Öffentlich existiert **kein** verifiziertes SWD-/FORCE-DFU-Pinout für B520/mini | **BELEGT** (Stand Recherche) |
| Kernel/IPSW kennen Astris-GPIO, `allow_swd_updates`, Factory-Restore-Pfade, Fillmore-DFU — das belegt Software-Hooks, **nicht** Pad-Lage | **BELEGT** |
| Host-Force in SecureROM-DFU läuft über MRE + SWD-Fixture-Namen | **BELEGT** (MobileDevice/MRE-Analyse) |
| DMM-Kontakt hat einen **neuen Boot-/SecureROM-Zustand** ausgelöst | **kein Beleg**; PID/`ioreg`/Mux widersprechen |
| DMM-Kontakt kann USB/Netz-Discovery oder kurzen Bus-Glitch auslösen → Finder/AMP-Doppelanzeige | **WAHRSCHEINLICH** |
| Versehentliches Verbinden kritischer Netze (Reset/SWD/USB-Diff) kann Reset oder USB-Reinit auslösen | **WAHRSCHEINLICH** (Elektrotechnik + Gen1-Warnungen); am mini ohne Pinout **nicht pad-spezifisch belegt** |

---

## 1. Quellenlage: Was ist bekannt / unbekannt?

### 1.1 HomePod mini — öffentliche Hardware-Quellen

| Quelle | Inhalt zu Testpads | Label |
|--------|-------------------|--------|
| iFixit Teardown + IC-Guide | Logic Board Fotos; S5-SiP + PMIC auf Subboard; **CD3217B12** USB-C; Winbond NOR; nRF52833; keine Pad-Beschriftung | **BELEGT** |
| TechInsights / EDN / MacRumors-Fotos | Board-Layout, Komponenten; keine SWD-Karte | **BELEGT** |
| FCC `BCG-A2374` Internal Photos | Innenfotos der Zertifizierung; Schematics/Block Diagram **confidential metadata only** | **BELEGT** (Existenz); Pinout daraus **nicht** öffentlich abgeleitet |
| Repair-Community (z. B. Bahamut A2374) | USB-C-Stecker-Pinfunktionen; kommerzielle „Punktkarte“/Boardview für Power-Repair erwähnt | **WAHRSCHEINLICH** nützlich für VBUS/GND/CC; SWD **nicht** in öffentlichen Abstracts belegt |
| OpenBoardData / ZXW / öffentliche Boardview-Repos | Kein frei zugängliches, peer-verifiziertes B520-SWD-Pinout gefunden | **BELEGT** (Negativfund) |
| Projekt `OPEN_QUESTIONS` / `securerom_dfu_find` | „SWD/Testpunkt-Lage am mini … Pinout unbekannt“ | **BELEGT** |

### 1.2 HomePod Gen1 — **nicht** mit mini verwechseln

| Fakt | Label |
|------|--------|
| Unter Gummifuß: versteckter ~14-Pin-Kontakt; iFixit: „probably … pogo pins during assembly“ | **BELEGT** (iFixit/MacRumors) |
| Community-Pinout (Pod upside-down): `NC TX RX CTRL D+ D- GND` / zweite Reihe weitgehend NC + GND | **BELEGT** (homepwn / homepwn-simple) |
| UART **nur 1,8 V**; 3,3/5 V → Schadenrisiko | **BELEGT** (Community-Warnung) |
| Adapter-Warnung: falsche Pads unter Spannung → Hardware-Schaden | **BELEGT** |
| Gilt für AudioAccessory**1,x**, nicht als Pinout für AudioAccessory**5,1** | **BELEGT** (Projekt-Conclusio) |

### 1.3 SoC-Familie (Watch S5) — Analogie, keine Übertragung

| Fakt | Label |
|------|--------|
| Apple Watch bis Series 6/SE: physischer Diagnostic Port + AWRT | **BELEGT** (Apple Wiki) |
| Astris + Gorilla/Kong/Kanzi/… SWD-Kabel; volle SoC-Debug nur CPFM 00/01 (oder Demote) | **BELEGT** |
| mini nutzt S5, aber **anderes Gehäuse/Board** → Watch-Pinout ≠ mini-Pads | **WAHRSCHEINLICH** (formaler Analogieschluss); direkte Pad-Gleichheit **HYPOTHESE ohne Beleg** |

---

## 2. Platinenübersicht (funktionale Domänen)

```
                    [Touch / LED Top]
                           │ Flex
                    ┌──────▼──────┐
                    │  Main PCB   │  ← goldene Testpads (Lage: unkartiert öffentlich)
                    │  B520AP     │
                    │             │
                    │  ┌───────┐  │
                    │  │ S5 SiP│  │  APL1W82 + DRAM
                    │  │+PMIC  │  │  Subboard BGA
                    │  └───────┘  │
                    │             │
                    │ CD3217 USB-C│──► Kabel USB-C (Consumer-Host)
                    │ WiFi / UWB  │
                    │ nRF52833    │  Thread/BT companion (Fillmore-Pfad)
                    │ Audio Amp   │
                    │ NOR Flash   │
                    └─────────────┘
```

**BELEGT**-Komponenten (iFixit IC-ID): S5 `APL1W82`, PMIC `338S00553`, `CD3217B12`, `W25Q80`, `nRF52833`, `SSM3582`, `LP5030`, `HDC2010`, usw.

**Goldene Pads:** Auf Teardown-Fotos sichtbar als blanke Kupfer-/Goldflächen — typisch Fertigungs-/Messpunkte. **Öffentliche Funktionszuordnung Pad-für-Pad: fehlt.**

---

## 3. Pad-Klassen: typische Verwendung (Apple allgemein vs. mini)

| Signal / Klasse | Typische Rolle in Apple-Fertigung | HomePod mini Stand | Label |
|-----------------|-----------------------------------|--------------------|--------|
| **USB D+ / D−** | Daten zum Host / Fixture | Existieren am USB-C-Pfad (CD3217); Gen1 zusätzlich Bottom-Pads | mini USB-C: **BELEGT**; mini goldene Pads = USB?: **HYPOTHESE** ohne Continuity-Map |
| **CC1 / CC2** | USB-C CC / PD | Am Type-C-Stecker / CD3217-Pfad | **WAHRSCHEINLICH** (Reparatur-Pinlisten); Pad-IDs öffentlich unklar |
| **VBUS** | 5 V (bzw. PD) Versorgung | Kabel + Board-Power-Tree | **BELEGT** als Netz; welches goldene Pad: **unbekannt** |
| **GND** | Bezug | Mehrere GND-Flächen | **BELEGT** (allgemein) |
| **RESET** | SoC/PMIC-Reset | Kein öffentliches Pad-Label | **unbekannt** |
| **FORCE DFU / Boot straps** | SecureROM-Entry / Strap | Host-seitig nur über MRE+SWD dokumentiert; Consumer-USB negativ | Force-Pfad Host: **BELEGT**; Pad: **unbekannt** |
| **UART** | Serielle Konsole (oft 1,8 V) | Gen1: **BELEGT**; mini: **kein** öffentliches Pinout | mini: **unbekannt** |
| **SWD / JTAG** | Astris, SecureROM-Dump, Halt/Reset | Software + Kabelnamen **BELEGT**; physische Pads mini **unbekannt**; Retail-Fusing schränkt Debug ein | siehe §5–6 |
| **I2C / SPI** | Sensoren, NOR, Companion, PMIC | Busse existieren (**BELEGT** Chips); welche Pads: **unbekannt** |
| **PMIC-Test** | Rails, Enable, Sense | Power-Repair-Boardviews (kommerziell) | **WAHRSCHEINLICH** |
| **Boot Configuration** | Strap-GPIOs beim Reset | SecureROM-Entscheidung dokumentiert als Klasse; konkrete Pins: **unbekannt** | |

---

## 4. Können einzelne Pads Reset / USB-Reinit / SecureROM beeinflussen?

| Wirkung | Bedingungen | Label |
|---------|-------------|--------|
| **Nur passiver Testpunkt** (hochohmig abgegriffen) | Viele Pads sind Messpunkte ohne „Mode“-Semantik | **WAHRSCHEINLICH** für Großteil der Power/Signal-TPs |
| **USB neu initialisieren** | Kurzschluss/Glitch auf D+/D−/CC/VBUS oder starke Belastung durch Continuity-Modus | **WAHRSCHEINLICH**; erklärt Re-Attach ohne PID-Wechsel |
| **SoC-/System-Reset** | Kontakt auf nRESET / PMIC-Reset / Strap während Betrieb | **WAHRSCHEINLICH** allgemein; **welches** mini-Pad: **unbekannt** |
| **SecureROM / `0x1227`** | Braucht dokumentierte Force-Bedingung (MRE+SWD-Sequenz) bzw. undokumentierte Straps; allein DMM-Spannungsmessung reicht typischerweise nicht | Nach Beobachtung (PID `0x12B0`): **kein Beleg** für ROM-Entry; absichtliches Force ohne Fixture: **HYPOTHESE**, hier nicht eingetreten |
| **S5 beeinflussen (Live-Debug)** | Echtes SWD braucht Takt/Daten-Protokoll + Fuse-Lage (CPFM); Probe-Spitze ≠ Astris | **WAHRSCHEINLICH** dass DMM **kein** SWD-Session startet |
| **Fillmore/nRF „enter DFU“** | Kernel-UserClient-Pfad; ≠ SoC-ROM-DFU | **BELEGT** als String; Auslösung durch Pad-Kontakt: **HYPOTHESE** ohne Beleg |

---

## 5. Factory / Engineering / Fixture (Begriffssuche)

| Begriff | Fund | Label |
|---------|------|--------|
| **Apple Fixture / Pogo** | Gen1: Fertigungs-Pogo unter Fuß (iFixit-Spekulation + Community-Nutzung) | Spekulation iFixit: **WAHRSCHEINLICH**; USB/UART-Funktion Gen1: **BELEGT** |
| **Factory Boot / Factory Mode** | MobileDevice/Restore: `FactoryDiskImage`, `factory_postflight`, `SE,FactoryMode`, Factory-Logs | **BELEGT** (Host-Strings); Pad-Trigger: **nicht belegt** |
| **Engineering / Diag** | Watch Diagnostic Port; Astris für EVT/DVT | **BELEGT** für Plattformfamilie; mini-spezifische Diag-Pads: **unbekannt** |
| **AudioAccessory Factory** | Restore-Pipeline kennt AudioAccessory; keine Pad-Karte | **BELEGT** Software; Hardware-Map fehlt |
| **Golden Pad / Test Point** | Allgemeine Fertigungspraxis; Apple-Patente zu Testpunkten | siehe §6 |

---

## 6. Patente (Fixture / Testpunkte)

| Patent / Thema | Aussage | Bezug mini |
|----------------|---------|------------|
| US **8,362,793** / App. **20130127488** (Apple): Circuit boards with **removable test point portions**; configurable platforms with **probe arrays** für Side-Mounted Test Points | Fertigungstest über Pogo/Probe-Arrays; Boards können Testpunkt-Abschnitte abtrennen | **BELEGT** als Apple-Fertigungsmuster; **kein** A2374-Pinout |
| Weitere Apple-Test-/Fixture-Patente (allgemein) | Beschreiben Mechanik/Elektrik von Prüfständen, nicht Produkt-Netzliste | **WAHRSCHEINLICH** relevant als Klasse |

→ Patente belegen **dass** Apple Testpads + Fixtures nutzt; sie **ersetzen** keine Boardview.

---

## 7. Firmware / IPSW / Kernel (23L471-Extrakte im Projekt)

### 7.1 SecureROM

| Punkt | Stand | Label |
|-------|-------|--------|
| SecureROM-Binary nicht vorliegend (Retail) | Keine String-Suche möglich | **BELEGT** |
| Entry zu `0x1227` nur mit zusätzlicher Bedingung (nicht Soft-USB) | Soft/Restore/Coldboot-Watches: 0× | **BELEGT** |

### 7.2 iBSS / iBEC / iBoot (Extrakte)

| Fund | Label |
|------|--------|
| DFU-/Recovery-USB-Namen, `recovery-boot-args`, Personalization `ApInRomDFU` | **BELEGT** |
| Explizite Strings „fixture pad“, „FORCE_DFU_PAD“, UART-Pinout | In vorliegenden Extrakten **nicht** gefunden | **BELEGT** (Negativ in diesen Artefakten) |

### 7.3 Kernelcache (decompressed strings)

| String / Subsystem | Bedeutung | Label |
|--------------------|-----------|--------|
| `AppleAstrisGpioProbe`, `allow_swd_updates`, Boot-Arg-Hinweis | Live-OS GPIO/SWD-Updates nur mit Boot-Arg; SecureRoot-Checks | **BELEGT** |
| `function-aod_swdio` | DeviceTree-/Funktionssymbol für SWDIO-Pfad | **BELEGT** (Existenz im Image) |
| `force-usb-test-mode` | USB-Testmodus-Flag (Kernel) | **BELEGT** als Symbol; Auslöser über Pad: **unbekannt** |
| `AppleFillmoreUserClient: issuing enter DFU` | **nRF/Fillmore**-DFU, nicht S5-SecureROM | **BELEGT** |
| `AppleHPM*` | USB-C/HPM-Pfad | **BELEGT** |

### 7.4 MobileDevice / Factory (Host)

| Fund | Label |
|------|--------|
| Factory-Restore, Factory-Logs, FactoryDiskImage, … | **BELEGT** |
| `MREPutIntoDFU(swdName)` / GorillaSWD, KongSWD, … | **BELEGT** (Host-Pfad) |

---

## 8. Produktion: Laden Apple Firmware über diese Pads?

| Aktivität | Einschätzung | Label |
|-----------|--------------|--------|
| Funktions-/ICT-Test, Power-Rails, I2C-Sensoren über TPs | Standard Fertigung; Patente + Pad-Existenz | **WAHRSCHEINLICH** |
| Software-Provisionierung über USB (Kabel oder Gen1-Pogo-USB) | Gen1: **BELEGT**; mini über USB-C: **WAHRSCHEINLICH** |
| SecureROM steuern / Astris-Halt | Nur mit SWD-Fixture + geeigneter Fuse-Lage | **BELEGT** als Klasse; Retail-Unit: Debug typisch gesperrt (**WAHRSCHEINLICH**) |
| Kalibrierung (Audio, Sensoren, RF) | Üblich in Smart-Speaker-Fertigung | **WAHRSCHEINLICH**; welches Pad: **unbekannt** |
| Diagnose-OS / Factory-Images | Host-Strings existieren | **BELEGT** Software; physischer Entry über goldene Pads: **HYPOTHESE** |

---

## 9. Beobachtung „DMM → Finder doppelt“ — Kausalkette

### 9.1 Was **belegt** ist

1. Vor/nach: USB `0x12B0`, **ein** `IOUSBHostDevice`, **ein** usbmux-Eintrag.  
2. Finder zeigte zwei Einträge (Operator).  
3. Doppelanzeige ist mit USB+Wi‑Fi-Aggregation in AMPDevices **vereinbar** (`FINDER_DOUBLE_HOMEPOD.md`).  
4. Kein Wechsel zu `0x1227` / `0x1281` / `0x12AC`.

### 9.2 Was daraus folgt

| These | Label |
|-------|--------|
| Neuer Bootzustand / SecureROM-Debug wegen Pads | **verworfen** gegenüber USB-Evidenz |
| Pad-Kontakt hat **irgendetwas** am System/Host ausgelöst (Glitch, Attach-Event, Discovery-Refresh) | **HYPOTHESE** (zeitliche Korrelation); Mechanismus offen |
| USB-Differenzleitung oder CC kurzzeitig gestört → Host-Reenumeration ohne PID-Wechsel → AMP neu → zweite Sidebar-Zeile (ggf. + WLAN-Ref) | **WAHRSCHEINLICH** |
| Continuity-/Dioden-Modus injiziert Strom und erzeugt Glitches | **WAHRSCHEINLICH** wenn dieser Modus genutzt wurde; bei reiner Hochohm-Spannungsmessung weniger wahrscheinlich (**HYPOTHESE**) |
| Zufälliges Aufwachen der Wi‑Fi-Discovery-Zeile (zeitlich nur scheinbar kausal) | **HYPOTHESE** |

**Korrelation ≠ SecureROM-Entry.** Für Bootforschung: Ereignis ist **UI/Transport-Störung**, solange PID BootedOS bleibt.

---

## 10. Inventar: bekannte vs. unbekannte Pads

### Bekannt (öffentlich / projektintern)

| Item | Status |
|------|--------|
| Gen1 Bottom-Port Pinout | **BELEGT** — anderes Produkt |
| mini USB-C als Consumer-Host-Interface | **BELEGT** |
| CD3217 als Port-Controller | **BELEGT** |
| Existenz goldener Testpads auf mini-PCB (Teardown-Fotos) | **BELEGT** |
| Host-SWD-Fixture-Namen für PutIntoDFU | **BELEGT** |
| Kernel Astris/Fillmore/`force-usb-test-mode` | **BELEGT** |

### Unbekannt (kritisch für H-BOOT-002)

| Item | Status |
|------|--------|
| Vollständige Pad-Karte B520 (Silkscreen/Netznamen) | **unbekannt** |
| Welche Pads = SWDIO / SWDCLK / nRESET | **unbekannt** |
| Welche Pads = UART TX/RX (und Spannungslevel) | **unbekannt** |
| Ob Retail-Fusing physisches SWD nutzlos macht | **WAHRSCHEINLICH** ja (Apple-Plattform); am konkreten Unit **nicht gemessen** |
| Welches Pad der Operator mit dem DMM berührt hat | **unbekannt** (ohne Foto/Log) |

---

## 11. Mögliche Experimente — **nur beobachtend / passiv**

Keine absichtlichen Shorts, kein Einspeisen von 3,3/5 V auf unbekannte Pads, kein Continuity zwischen Signalen unter Spannung, kein SWD-Bitbang „zum Ausprobieren“.

| # | Experiment | Ziel | Risiko |
|---|------------|------|--------|
| E1 | Foto-Inventar aller goldenen Pads (beide Boardseiten), nummerieren | Kartierung | gering |
| E2 | Gerät **aus** / entladen: DMM-Widerstand Pad→GND und Pad→bekannten USB-C-Pins (nur wenn Kabel ab) | USB/GND-Kandidaten | gering–mittel (ESD) |
| E3 | Gerät an, **nur** Spannungsmodus hochohmig: Pad→GND-Tabelle | Spannungsklassen (1,8 / 3,3 / 5 V) | gering, wenn kein Kurzschluss der Spitzen |
| E4 | Während E3: `log stream` USB/AMP + `ioreg`/Mux-Watch | Korrelation Glitch↔Host | gering |
| E5 | A/B Finder: WLAN aus vs. USB-Glitch-Simulation (Kabel wackeln) **ohne** Pads | Doppelanzeige vs. Pad-These | gering |
| E6 | Boardview nur aus **vertrauenswürdiger** Repair-Quelle lesen (ohne Live-Manipulation) | Netznamen | — |

**Nicht** empfohlen: Force-DFU-Versuche, Spannung auf mutmaßliches SWD, Pads überbrücken.

---

## 12. Beweiskette (kompakt)

```
Gen1 Debug-Port USB/UART ──────────── BELEGT (homepwn)
        ≠
mini A2374 goldene Pads ───────────── Pinout öffentlich FEHLT (BELEGT Negativ)
        │
        ├─ S5 + CD3217 + Astris-Strings ── BELEGT (HW + Kernel)
        ├─ MRE+SWD Force-DFU Host ──────── BELEGT
        └─ DMM → Finder×2, PID 0x12B0 ─── BELEGT Beobachtung
                 │
                 └─► SecureROM-Zustandswechsel?  NEIN (kein Beleg)
                     USB/AMP-Glitch?              WAHRSCHEINLICH
```

---

## 13. Antwort auf die Leitfrage

**Hat der Kontakt mit den Testpads einen internen Zustand, Reset oder Debug-Pfad ausgelöst?**

- **SecureROM- / DFU- / neuer USB-Bootmodus:** **kein Beleg** (widerspricht `0x12B0` + 1× USB/Mux).  
- **Kurzzeitiger Reset mit sofortigem Normalboot:** möglich, aber **nicht belegt** (bräuchte Bus-Drop/`none`-Samples).  
- **USB-Handshake/Reattach oder Discovery-Refresh ohne Mode-Wechsel:** **WAHRSCHEINLICH**.  
- **Echter Astris-/Factory-Debugmodus:** **HYPOTHESE ohne Beleg**; DMM ist kein SWD-Host.

**Bootforschung-Relevanz:** Die goldenen Pads bleiben der **richtige langfristige HW-Inventar-Track** für SWD/Straps — aber **dieses DMM-Ereignis** liefert keinen Gain für SecureROM-Entry; es ist konsistent mit einem UI/Transport-Effekt.

---

## 14. Operator-Update 2026-07-18 — Pad-Scan unter BootedOS

| Aussage | Label |
|---------|--------|
| Alle inneren goldenen Pads durchprobiert (Operator) | **BEOBACHTUNG** (Operator) |
| USB-Zustand blieb durchgängig **4784 dez = `0x12B0` BootedOS** | **BELEGT** (Operator-Messung; konsistent mit Live-PID) |
| Kein Wechsel zu `0x1281` / `0x12AC` / `0x1227` durch Pad-Kontakt | **BELEGT** als Negativ unter diesen Bedingungen |
| Frühere LED-Farbänderung an einem Pad | bleibt **BEOBACHTUNG**; ändert den USB-Bootzustand nicht | **WAHRSCHEINLICH** entkoppelt von PID |

**Schluss:** Innere Testpads ändern unter laufendem BootedOS den **USB-Zustand nicht**. Das stützt: beobachtete PID-Wechsel sind **softwaregesteuert** (Recovery/Restore), nicht durch bloßes Pad-Berühren erreichbar. SecureROM-DFU/`0x1227` weiterhin **nicht** durch Pad-Scan belegt.

---

## 15. Referenzen (Auswahl)

- Projekt: `xref_dfu1_entry/securerom/CONCLUSION.md`, `20260716_211336_securerom_dfu_find/CONCLUSION.md`, `docs/FINDER_DOUBLE_HOMEPOD.md`, `docs/OPEN_QUESTIONS.md`  
- iFixit HomePod mini Teardown + IC Identification  
- FCC ID `BCG-A2374` Internal Photographs  
- tihmstar/homepwn, UnbendableStraw/homepwn-simple (**Gen1**)  
- Apple Wiki: Astris, Serial Wire Debug, Apple Watch Diagnostic Port  
- Apple US8362793 / US20130127488 (Test point platforms)  
- Kernel strings 23L471: `AppleAstrisGpioProbe`, `force-usb-test-mode`, Fillmore DFU  
