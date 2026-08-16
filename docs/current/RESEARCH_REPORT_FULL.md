# HomePod mini — Vollständiger technischer Forschungsbericht

**Dokument-ID:** `RESEARCH_REPORT_FULL`  
**Stand:** 2026-07-22  
**Primärrepo:** `/Users/<USER>/Desktop/HomePod_Recovery_Research`  
**Zielgruppe:** Entwickler ohne Vorwissen (Übernahme des Projekts)

---

## Label-Legende (verbindlich)

| Symbol | Name | Bedeutung |
|--------|------|-----------|
| ✓ | **experimentell bestätigt / BELEGT** | Messung, Log, Disassembly oder reproduzierbare Observation im Projekt |
| ⚠ | **wahrscheinlich / WAHRSCHEINLICH** | stark gestützt, aber nicht final bewiesen |
| ? | **unbekannt / HYPOTHESE / UNGEKLÄRT** | offen; darf nicht als Fakt zitiert werden |

**Regel:** Keine Vermutung als Fakt. Spekulation nur unter `?` oder explizit als Hypothese.

---

# 1. Projektstatus

## 1.1 Ziel des Projekts

### Primärziele (aus Charta / Research Plan)

1. **USB-Bootzustände** des HomePod mini (`AudioAccessory5,1`) vollständig beschreiben und reproduzierbar messen. ✓  
2. Klären, ob und wie **SecureROM-DFU (`USB PID 0x1227`)** erreichbar ist. ✓ (Negativ auf Consumer-USB); Entry-Pfad ✓ als Analyse, HW fehlt.  
3. Eine **Observation-only Research Platform** (RP2350 / HRT) aufbauen, die VID/PID, Timing und Buszustände misst — **ohne** Exploits, Pad-Drive oder DFU-Force. ✓ (Auftrag + Code/UF2).  
4. Sekundär (älterer Strang): USB↔AirPlay/RTSP-Gate und IPSW/Device-Policy verstehen. ✓ weitgehend dokumentiert.

### Explizit **nicht** Ziel von HRT V1/V2

- usbliter8 / SecureROM-Exploit-Payload  
- GPIO an HomePod-Pads / FORCE_DFU / SWD aus der Firmware  
- Soft-DFU erzwingen ohne Factory-Hardware  

Quelle: `research_tool/POLICY.md`, `docs/SERCI_CHARTER.md`, `docs/RESEARCH_PLAN.md`.

### Leitfrage DFU (kanonisch)

> Welche HW-/Boot-/Power-/USB-Bedingung unterscheidet Recovery/BootedOS von echtem Apple-DFU `0x1227`?

Antwortstand: Consumer-USB-Hebel greifen **unterhalb** SecureROM → können `0x1281`/`0x12AC` erzeugen, **nicht** `0x1227`. ✓  
Force-Pfad Host-seitig: **MRE + SWD-Fixture**. ✓ (Software-Pfad); physische Pads am mini: ? (Pinout fehlt).

---

## 1.2 Bisher erreichte Meilensteine

| ID | Inhalt | Status |
|----|--------|--------|
| USB-Zustandsreferenz | PIDs `0x12B0` / `0x1281` / `0x12AC` kanonisch | ✓ `H-BOOT-004` |
| SecureROM-DFU Consumer | Soft + Restore + Coldboot-Watches: **0× `0x1227`** | ✓ `H-DFU-4`, G3 |
| EnterRecovery | Soft `AMDeviceEnterRecovery` → `0x1281` | ✓ |
| Soft-Exit Recovery | API RC=0, kein Wechsel zu BootedOS | ✓ Negativ |
| Finder Restore | Timeline `12B0→1281→12AC→12B0`; einziger belegter Rückweg Recovery→BootedOS | ✓ |
| Restore-Abort | → `0x1281`, Error 9; kein neuer PID | ✓ `H-BOOT-003` |
| MRE / PutIntoDFU | ohne `libMobileRestoreInternalExtensions`: **No-Op**, RC=0 | ✓ |
| Pads | Inventar; kein öffentliches SWD-Pinout; Pad-Scan PID bleibt `0x12B0` | ✓ / ? |
| IPSW 23L471 | Analyse-Stränge H-IPSW-1 + xrefs (tvairplayd, HostAttached, …) | ✓ |
| USB↔RTSP-Gate | Mac-USB ↔ AirPlay/RTSP-Verhalten dokumentiert | ✓ |
| RP2350 Bring-up | Board erkannt, UF2 BOOT, CDC | ✓ `H-BOOT-007` |
| HRT V2 | Modulare Firmware, UF2-Build | ✓ `H-BOOT-008` |
| Power/Injector | Analyse + Architektur + Spec-Validierung | ✓ `H-BOOT-011…013` |
| Live 2026-07-22 | HomePod am Mac `0x12B0`; kein Recovery/DFU | ✓ `logs/hboot013_cmd_*` |

---

## 1.3 Aktuelle Blocker

| Blocker | Braucht | Label |
|---------|---------|--------|
| Kein SecureROM-DFU `0x1227` | MRE/SWD/Factory-HW oder unbekannten Entry | ✓ Negativ Consumer; Entry ? |
| usbliter8 Live | Gerät bereits in `0x1227` + kalibrierter Host | **BLOCKED** |
| HRT Phase-4 | Flash UF2 + Stick/Maus an PIO-USB | ⏳ Hardware-Test offen |
| USB-C Injector | Bau/Freigabe nach Architektur 012/013 | Spez ✓; Hardware nicht gebaut |
| DDI AudioAccessory 26.5 | Personalized Developer Disk Image | FAIL / fehlt ✓ |
| Soft-Exit Recovery ohne Finder | unbekannte API/Bedingung | ✓ Negativ bisher |
| `idevice_id` / `idevicerestore` | `brew install libimobiledevice idevicerestore` | fehlen (2026-07-22) ✓ |
| Öffentliches B520 SWD-Pinout | Boardview / Service-Doc | fehlt ✓ |

**Nicht wiederholen** (kein Erkenntnisgewinn): Power-A/B-Repeat, Soft-DFU-Watch, Finder-Restore-DFU-Repeat, Soft-Hebel #8–#11, PutIntoDFU-Repeat ohne MRE.  
Quelle: `docs/KNOWLEDGE_INDEX.md`, `docs/MATRIX_CONTINUATION.md`.

---

# 2. Hardware

## 2.1 HomePod mini (Untersuchungsgerät)

| Feld | Wert | Label |
|------|------|--------|
| Marketing-Name | HomePod mini | ✓ |
| ProductType | `AudioAccessory5,1` | ✓ |
| Board / HardwareModel | `B520AP` / `b520ap` | ✓ |
| Modellnummer | A2374 | ✓ |
| FCC | `BCG-A2374` | ✓ |
| SoC | Apple S5 (SiP) | ✓ |
| Platform-String | `t8006` | ✓ |
| CPID | `0x8006` | ✓ |
| BDID | `0x22` (dezimal 34) | ✓ |
| IPSW ProductTypeID | `0x22008006` = `(BDID<<24)\|CPID` — **nicht** USB-PID | ✓ |
| OS | audioOS / HomePodOS **26.5** | ✓ |
| Build | **`23L471`** | ✓ |
| USB-C PD/Controller (Board) | **CD3217B12** (iFixit) | ✓ |
| Weitere ICs (Teardown) | APL1W82 (+DRAM im SiP), PMIC, Winbond NOR (z. B. W25Q80-Klasse), nRF52833 (Thread/BT companion), Audio-Amp | ✓ Inventar |
| CPFM (Recovery `irecovery`) | `0x03` (Production-Fuse-Wert beobachtet) | ✓ Wert; Semantik ⚠ |
| Display-Name (lokal) | „HomePod mini“ | ✓ `config/homepod_local.json` |

### Identität (dieses Gerät)

| Feld | Wert | Label |
|------|------|--------|
| UDID | `<REDACTED_DEVICE_ID>` | ✓ |
| USB Serial | `<REDACTED_DEVICE_ID>` | ✓ (ioreg 2026-07-22) |
| ECID | `<REDACTED_DEVICE_ID>` | ✓ (irecovery historisch) |
| SRNM | `<YOUR_SERIAL>` | ✓ |
| CoreDevice UUID | `<UUID>` | ✓ |

Quellen: `config/homepod_local.json`, `docs/IDENTITY_GRAPH.md`, `docs/H-BOOT-005_STATE_VERIFY.md`, `logs/hboot013_cmd_20260722_163946/`.

### Funktionale Platinen-Domänen (Inventar, kein Pinout)

```
[Touch / LED Top]
       │ Flex
┌──────▼──────┐
│  Main PCB   │  ← goldene Testpads (Lage öffentlich unkartiert) ?
│  B520AP     │
│  S5 SiP+PMIC│
│  CD3217 USB-C│──► Consumer USB-C
│  WiFi / UWB │
│  nRF52833   │
│  Audio Amp  │
│  NOR Flash  │
└─────────────┘
```

Quelle: `docs/H-BOOT-002_GOLDEN_TESTPADS.md`.

### Goldene Testpads

| Aussage | Label |
|---------|--------|
| Pads existieren physisch | ✓ |
| Öffentliches SWD/FORCE-DFU-Pinout für mini | fehlt ✓ (Negativ) |
| Gen1 Bottom-Debug-Pinout gilt **nicht** für mini | ✓ |
| Pad-Scan unter BootedOS: PID blieb `0x12B0` | ✓ |
| LED-Änderung an einem Pad | Beobachtung ✓; Zusammenhang Bootzustand ? |
| DMM→Finder-Doppelanzeige = SecureROM | **kein Beleg**; USB-Glitch ⚠ |

---

## 2.2 USB-C PD Trigger / Injector (geplant, nicht gebaut)

Stand Architektur: `H-BOOT-012` / Validierung `H-BOOT-013`.

| Komponente | Rolle | Status |
|------------|--------|--------|
| PD-Sink/Decoy (CH224K oder IP2721/ZY12PDN) | Port zum Netzteil = Sink | Spez ✓; nicht beschafft/gebaut |
| USB-C Breakout (Pololu/Adafruit/SparkFun) | CC/VBUS/D± zugänglich | Spez ✓ |
| Rp 56k / 22k / 10k | Source-Werbung zum HomePod (Variante A) | Spez ✓ |
| Alternative: CC-Passthrough | HomePod PD direkt mit Netzteil; Host nur D± | Spez ✓; Vorteil HomePod ⚠ |

**Getesteter passiver Splitter (älter):** Daten OK, HomePod **orange**; gleiches 30-W-NT ohne Splitter normal. ✓ → Splitter für Timing-Forschung **ungeeignet**.

---

## 2.3 Raspberry Pi Pico / RP2350

| Feld | Wert | Label |
|------|------|--------|
| Board | Waveshare **RP2350-PiZero** | ✓ |
| MCU | RP2350B (Dual ARM Cortex-M33 / Hazard3) | ✓ Board-Doku |
| Flash | 16 MB onboard (Board); SDK-Target oft `pico2` 4-MB-Image-Region | ✓ / Hinweis |
| Native USB-C | Power + TinyUSB **Device CDC** → Mac-Konsole | ✓ Design |
| PIO-USB-Port | TinyUSB **Host** (Pico-PIO-USB) | ✓ Design |
| Default Pins | `USB_DP_PIN=6`, `USB_DM_PIN=7` in `config/config.h` | ✓ Code |
| Sysclk | 120 MHz (Vielfaches von 12 MHz für PIO-USB) | ✓ |
| UF2 | `research_tool/firmware/build/research_tool.uf2` | ✓ Build |
| Seriell (historisch) | `/dev/cu.usbmodem1101` | ✓ H-BOOT-007 |
| Flash 2026-07-22 Session | Board nicht zwingend am Mac bei Command-Report | — |

Vendor: `vendor/pico-sdk` (2.1.1), `vendor/Pico-PIO-USB`, `vendor/pico-toolchain` (Arm GNU 14.2).

---

## 2.4 Widerstände / Passiveive

| Teil | Zweck | Label |
|------|--------|--------|
| Rd 5,1 kΩ | USB-C Sink-Terminierung (Breakout-Default) | ✓ Spec/Breakout-Docs |
| Rp 56k / 22k / 10k | Source Current Advertisement | ✓ Type-C Spec-Werte (öffentlich) |
| Series 27–33 Ω (optional) | D± Signalintegrität | ⚠ übliche Praxis |
| Spannungsteiler (optional) | VBUS-Sense → ADC | geplant ? |

---

## 2.5 Weitere Hardware / Software-Hosts

| Teil | Nutzung |
|------|---------|
| Mac (Apple Silicon, hier MacBook Air) | MobileDevice, Finder, irecovery, ioreg |
| ~30 W USB-C-PD-Netzteil | Power-only Normalbetrieb ✓; mit Splitter Orange ✓ |
| USB-Kabel / Adapter | diverse Tests; Splitter-Negativ ✓ |
| usbliter8 ARCH-1 (Code only) | `vendor/usbliter8_arch1/` — Live ohne `0x1227` **BLOCKED** |

---

# 3. Bootkette

## 3.1 Entscheidungsbaum (wer setzt welchen USB-Mode?)

```
Reset / Power-on
        │
        ▼
   SecureROM (ROM im SoC)
        │
        ├─[DFU-Entry-Bedingung erfüllt]──► USB 0x1227  "Apple Mobile Device (DFU Mode)"
        │                                       │
        │                                       └─ Host kann iBSS.b520 laden (ApInRomDFU)
        │
        └─[normaler Boot]──────────────► LLB / iBoot
                                              │
                                              ├─ Recovery-Befehl / Restore-Start ──► USB 0x1281
                                              ├─ Darwin (audioOS) ─────────────────► USB 0x12B0
                                              └─ Finder Restore (mid) ─────────────► USB 0x12AC
```

Quelle: `evidence/.../xref_dfu1_entry/securerom/CONCLUSION.md`.

| Stufe | Wer entscheidet | Am mini beobachtet? |
|-------|-----------------|---------------------|
| SecureROM → `0x1227` | ROM-Policy / Straps / externes Force (MRE+SWD) | ❌ nie ✓ |
| LLB | Low-Level Bootloader nach ROM | indirekt (IPSW); nicht als eigener USB-PID gemessen |
| iBoot → `0x1281` | Soft EnterRecovery / Restore-Start | ✔ ✓ |
| Darwin → `0x12B0` | Normalboot audioOS | ✔ ✓ |
| RestoreOS → `0x12AC` | Finder/`AMRestore*` Ramdisk-Phase | ✔ ✓ |

**Konsequenz ✓:** Alle getesteten Consumer-USB-Hebel greifen **unterhalb** SecureROM.

---

## 3.2 SecureROM

- Früheste Software im SoC nach Reset.  
- Kann USB als **DFU (`0x1227`)** exponieren, wenn Entry-Bedingung erfüllt.  
- Am HomePod mini: **nie** beobachtet trotz Soft/Restore/Coldboot/Hulk/PutIntoDFU-ohne-MRE. ✓  
- IPSW enthält `Firmware/dfu/iBSS|iBEC.b520` und Restore-Rules `ApInRomDFU=True` — das belegt das **Konzept** und Payloads **nach** Entry, nicht den Entry selbst. ✓

---

## 3.3 DFU (`0x1227`)

- Classic Apple SecureROM DFU Mode.  
- Voraussetzung für viele Checkm8-/usbliter8-artigen Host-Angriffe auf ältere Plattformen.  
- HomePod mini Consumer: **nicht erreicht**. ✓  
- Host-Force-API: `AMRestorableDevicePutIntoDFU` → braucht MRE + SWD-Namen (`CopySerialDeviceSWDName`). ✓  
- Ohne MRE: Stub return 0 = Success, **keine** Gerätewirkung (`confirmed_noop_without_MRE`). ✓

---

## 3.4 LLB

- Low-Level Bootloader zwischen SecureROM und iBoot (Apple-Bootchain-Modell).  
- Am mini **nicht** als eigener USB-Produktzustand gemessen.  
- Existenz/Rolle: ⚠ aus allgemeiner Apple-Bootchain + IPSW-Artefakten; kein separater PID-Beweis im Projekt.

---

## 3.5 iBoot / Recovery (`0x1281`)

- USB Product typisch: „Apple Mobile Device (Recovery Mode)“. ✓  
- Erreichbar durch Soft EnterRecovery und Restore-Start. ✓  
- `irecovery -q` → `MODE: Recovery`. ✓  
- usbmux/Lockdown typisch **nicht** verfügbar. ✓  
- Soft Exit (`SetAutoBoot`+Reboot u. a.): RC kann 0 sein, Zustand bleibt oft Recovery — **kein** belegter Software-Exit ohne Finder Update/Restore. ✓ Negativ  
- Finder Update/Restore: belegter Rückweg. ✓

---

## 3.6 RestoreOS (`0x12AC`)

- Zwischenphase während Finder-Wiederherstellung. ✓  
- Host: `AMPDevicesAgent` + MobileDevice `AMRestore*` / ASR / Ramrod. ✓  
- Gerät: iBEC + RestoreRamDisk → `restored_external` (⚠ aus IPSW+Host-Strings).  
- Abort → Error **9**, USB zurück zu `0x1281`. ✓  
- USB-`none`-Lücken während Übergängen gemessen (Größenordnung Sekunden). ✓ Timing in `H-BOOT-006`.

---

## 3.7 BootedOS (`0x12B0`)

- Normaler Darwin/audioOS-Betrieb. ✓  
- USB: Composite — Mux + 2× NCM (u. a.). ✓ `LUNA-HW-008`  
- Am Mac oft `UsbPowerSinkAllocation = 500` mA → Orange-Blinken möglich trotz „genug Watt“ am PSU. ✓ / ⚠ UI-Interpretation  
- CoreDevice oft `connected`, DDI für AudioAccessory fehlt → viele Dienste eingeschränkt. ✓  

---

# 4. USB-Analyse

**VID immer:** `0x05AC` (Apple). ✓

## 4.1 Kanonische Product IDs

| PID | Dezimal | Modus | experimentell bestätigt | SecureROM-DFU? |
|-----|---------|--------|-------------------------|----------------|
| **`0x12B0`** | 4784 | **BootedOS** — „HomePod“ | **JA** ✓ | nein |
| **`0x1281`** | 4737 | **iBoot Recovery** | **JA** ✓ | nein |
| **`0x12AC`** | 4780 | **RestoreOS** (Finder mid-Restore) | **JA** ✓ | nein |
| **`0x1227`** | 4647 | **SecureROM DFU** | **NEIN** (0 Treffer) ✓ Negativ | Ziel |

Quelle: `docs/H-BOOT-004_USB_STATE_REFERENCE.md`.

### Referenz-Restore-Timeline (G3 Watch)

`0x12B0` → `0x1281` → `0x12AC` (~5,4–6,2 min) → `0x12B0`  
Counts (Beispiel-Lauf): `16406× 0x12AC`, `375× 0x1281`, `24274× 0x12B0`, **`0× 0x1227`**. ✓

### Nicht verwechseln

| PID | Bedeutung |
|-----|-----------|
| `0xF014` | PortDFU/UARP-artig (Ace3-Ökosystem) — **≠** SoC-SecureROM-DFU; HomePod-IPSW ohne Ace3 ✓ |

### Begleitmerkmale

| Merkmal | `0x12B0` | `0x1281` | `0x12AC` |
|---------|----------|----------|----------|
| Finder | HomePod / Sync | Recovery, Restore möglich | Wiederherstellungs-UI |
| usbmux | ≥1 | typisch leer | Restore-Kanal |
| Lockdown | ja | nein | nicht normales Lockdown |
| CoreDevice | connected (oft no DDI) | unavailable | nicht BootedOS |
| irecovery MODE | n/a | Recovery | sessionabhängig |
| LED | an/Animation | oft aus | sessionabhängig |

Alle Zeilen: ✓ Phasen 1–3 / G3 / H-BOOT-003.

### Live-Snapshot 2026-07-22

- HomePod `idProduct=0x12B0`, Serial `<REDACTED_DEVICE_ID>`, Sink 500 mA. ✓  
- `irecovery -q`: Unable to connect (kein Recovery/DFU). ✓  

---

# 5. Bisherige Tests (chronologisch, verdichtet)

Hinweis: Viele Evidence-Runs unter `evidence/runs/YYYYMMDD_*`. Hier die für Übernahme relevanten Ketten.

## 5.1 Erfolgreiche / bestätigende Tests ✓

| Wann (ca.) | Test | Ergebnis |
|------------|------|----------|
| 2026-07-15 | Coldboot / Gate / Matrix (G0–G5-Strang) | Power-only vs Mac-USB AirPlay/RTSP-Phänomene; Recovery-Matrix |
| 2026-07-15 | G2 Recovery | EnterRecovery bestätigt |
| 2026-07-15–16 | G3 Finder Restore / Update | Timeline PIDs; 0× `0x1227` |
| 2026-07-16 | H-DFU-4 Soft DFU Watch | Soft EnterRecovery: kein `0x1227` |
| 2026-07-16 | H-IPSW-1 Full + xrefs | Device-Policy, tvairplayd, HostAttached, SecureROM-Baum |
| 2026-07-16 | SecureROM DFU Find | Force = MRE/SWD; Consumer unterhalb ROM |
| 2026-07-16 | PortDFU xref | `0xF014` ≠ `0x1227` |
| 2026-07-16 | usbliter8 zip/scan + t8006 gates | ARCH-1 Code; Desk-DFU blocked |
| 2026-07-18 | H-BOOT-003 Post-Restore-Abort | Abort → `0x1281` |
| 2026-07-18 | H-BOOT-004/005 | Kanonische USB-Referenz + State Verify |
| 2026-07-18 | H-BOOT-002 Pads | Negativ Pinout; PID-Stabilität |
| 2026-07-18 | Software Track / MRE Probe | PutIntoDFU No-Op; DDI mount FAIL |
| 2026-07-20 | H-BOOT-007 RP2350 | Board bring-up; Splitter Orange |
| 2026-07-20 | H-BOOT-008 | UF2 Build V2 |
| 2026-07-20 | H-BOOT-011…013 | Power-Pfad + Injector-Architektur + Validierung |
| 2026-07-22 | Command Report | BootedOS `0x12B0` am Mac |

## 5.2 Fehlgeschlagene / Negativ-Tests ✓

| Test | Erwartung | Ergebnis |
|------|-----------|----------|
| Soft → `0x1227` | DFU | nie |
| Finder Restore → `0x1227` | DFU | nie |
| PutIntoDFU ohne MRE | DFU | No-Op RC=0 |
| Soft Exit Recovery | BootedOS | kein Zustandswechsel belegt |
| EnableExtraDFUDevices | Probe | **SIGBUS** — nicht erneut |
| DDI auto-mount AudioAccessory 26.5 | Developer Tools | FAIL |
| Passiver USB-C Charge+Data-Splitter | transparent Power+Data | Orange / PD gestört |
| Pad-DMM → SecureROM | neuer PID | PID blieb `0x12B0` |

## 5.3 Beobachtungen (ohne überzogene Schlussfolgerung)

- Orange LED trotz BootedOS `0x12B0` möglich. ✓ Beobachtung; Ursache Power-Policy ⚠  
- Splitter: Daten enumerieren, Power-UI kaputt. ✓  
- Finder kann Recovery und Restore-UI zeigen. ✓  

## 5.4 Logs / Evidence-Pfade (Auswahl)

```
evidence/runs/20260716_175927_G3_restore_dfu/
evidence/runs/20260716_180016_dfu_pid_watch/
evidence/runs/20260716_175407_hdfu4_recovery_dfu_watch/
evidence/runs/20260716_182847_H_IPSW1_full/
evidence/runs/20260716_211336_securerom_dfu_find/
evidence/runs/20260718_131209_hboot003_post_restore_abort/
evidence/runs/20260718_122231_finder_double_homepod/
logs/hboot013_cmd_20260722_163946/
```

---

# 6. Software

## 6.1 MobileDevice.framework (Private)

| API / Thema | Ergebnis | Label |
|-------------|----------|--------|
| `AMDeviceEnterRecovery` | → Recovery `0x1281` | ✓ |
| Exit-/Reboot-Hilfen | oft RC=0 ohne BootedOS | ✓ Negativ Soft-Exit |
| `AMRestorableDevicePutIntoDFU` | ohne MRE No-Op | ✓ |
| `AMRecoveryModeDevice*` | Recovery-Session | ✓ genutzt |
| Restore-Pfad `AMRestore*` | Finder-Restore | ✓ |

Projektquellen: `source/enter_recovery_once.c`, `source/exit_recovery_once.c`, `tools/put_into_dfu_from_recovery.c`, `tools/internal_dfu_probe.c`.

## 6.2 ioreg / system_profiler

- Primäre PID-Quelle: `ioreg -p IOUSB -l -w0`. ✓  
- `system_profiler SPUSBDataType`: am 2026-07-22 hier 0 Bytes — Fallback ioreg. ✓ Beobachtung Umgebung  

## 6.3 irecovery (libirecovery)

- Installiert (`/opt/homebrew/bin/irecovery`). ✓  
- `-q` in Recovery: MODE, ECID, CPID, BDID, … ✓ historisch  
- 2026-07-22 BootedOS: Unable to connect. ✓  

## 6.4 idevicerestore / libimobiledevice

- 2026-07-22: **nicht installiert**. ✓  
- Empfohlen nachrüsten: `brew install libimobiledevice idevicerestore`.  

## 6.5 usbmuxd / Lockdown / Pairing

| Zustand | usbmux | Lockdown | Pairing |
|---------|--------|----------|---------|
| BootedOS | Gerät gelistet | GetValue u. a. möglich | typisch paired/available |
| Recovery | typisch leer | nein | n/a |
| RestoreOS | Restore-Kanal | nicht normales Lockdown | Host-Restore |

✓ aus H-BOOT-004/005 und Tooling-Docs.

## 6.6 Weitere Apple-/Host-Tools

| Tool | Nutzung |
|------|---------|
| Finder Aktualisieren/Wiederherstellen | einziger belegter Exit Recovery→BootedOS ✓ |
| AMPDevicesAgent `log show` | Restore/Recovery Host-SM ✓ |
| CoreDevice / `xcrun devicectl` | Device list / Tunnel ✓ |
| pymobiledevice3 9.36.0 (`.venv_mobile`) | usbmux, lockdown, syslog, mounter ✓ |
| Control Panel Scripts | `tools/homepod_control_panel.sh`, `START_PANEL.command` |
| Watch-Skripte | `dfu_pid_watch.sh`, `hunt_1227.sh`, G3/HDFU4 runners, … |

---

# 7. HRT (HomePod Research Tool)

**Pfad:** `research_tool/`  
**Policy:** Observation only (`POLICY.md`).

## 7.1 Geplante / vorhandene Funktionen

| Modul | Pfad | Funktion | Status |
|-------|------|----------|--------|
| core | `firmware/core/main.c` | Init CDC + Host + Banner | ✓ Code |
| console | `firmware/console/` | Serielle Ausgabe, Banner | ✓ |
| host | `firmware/host/` | PIO-USB TinyUSB Host, Attach/VID/PID/Class/Config/Interface | ✓ |
| logger | `firmware/logger/` | Zeitstempel-Events, JSON dump (`j`) | ✓ |
| timing | `firmware/timing/` | Zeitbasis ms | ✓ |
| state_machine | `firmware/state_machine/` | UNKNOWN→ATTACHED→…→DISCONNECTED (generisch) | ✓ |
| apple | `firmware/apple/` | PID→Name (BootedOS/Recovery/…) eigene Schicht | ✓ |
| usb | `firmware/usb/` | CDC Device Descriptors | ✓ |
| config | `firmware/config/config.h` | Pins, Baud, Clk | ✓ |
| Build | `scripts/build_uf2.sh` | UF2 erzeugen | ✓ |
| Flash | `scripts/flash_uf2.sh` | BOOT/UF2 | ✓ Script |
| Capture | `scripts/capture_serial.py` | Serial→`logs/boot_NNNN.json` | ✓ |

## 7.2 Noch fehlend / offen

| Punkt | Status |
|-------|--------|
| Hardware-Flash + CDC-Banner verifiziert (aktuelle Session) | ⏳ |
| Phase-4: Stick/Maus/Tastatur an PIO-USB stabil | ⏳ |
| HomePod an PIO-USB Observation | erst nach Phase-4 |
| USB-C Data Injector physisch | nicht gebaut |
| VBUS/CC-Sense am Pico | optional, nicht implementiert |
| H-BOOT-010 Timing-Doc | nur referenziert, kein Doc-File |
| usbliter8 / Pad / DFU in HRT | **verboten** in V1 |

## 7.3 Empfohlene Architektur (HRT + Power)

```
PD-Netzteil → [Injector: PD-Sink oder CC-Passthrough] → VBUS(+CC) → HomePod
RP2350 PIO-USB → nur D+/D−/GND → HomePod
Mac ← Native USB CDC ← RP2350
```

- Ein USB-Host nur RP2350. ✓ Anforderung  
- Getrennte CC-Welten (kein Y-Splitter). ✓  
- Variante A Decoy+Rp vs. Variante B CC-Passthrough: beide spezifikationsnah; HomePod-Akzeptanz ?.  
Quellen: `H-BOOT-012`, `H-BOOT-013`.

---

# 8. Forschung — alle offenen Hypothesen

Format: Aussage → Label.

### Boot / DFU

1. SecureROM-DFU `0x1227` ist am mini **nur** über Hardware-Force (SWD/MRE/Straps) erreichbar. → ⚠ (Host-Pfad ✓, HW-Beweis fehlt)  
2. Es gibt einen noch unbekannten Soft-USB-Befehl zu `0x1227`. → ? (Consumer-Tests negativ ✓)  
3. BootedOS kann Recovery auslösen (ohne Host EnterRecovery). → ? (bisher Host-getrieben ✓)  
4. BootedOS kann DFU auslösen. → ? / negativ unter getesteten Hebeln ✓  
5. Kurzer Pre-`0x12B0`-USB-Zustand existiert sub-frame. → ?  
6. CPFM/`IBFL`/Demote ändern Entry-Verhalten. → ?  

### Pads / SWD

7. Goldene Pads enthalten SWD/FORCE_DFU. → ? (Pinout fehlt ✓)  
8. Watch-S5-Diagnostic-Port-Pinout überträgt sich auf mini. → ? (Board anders; Analogie ⚠ verboten als Fakt)  
9. Pad-LED-Effekt steuert Bootzustand. → ? (PID unverändert ✓)  

### USB-C Power

10. Orange = Host/Power-Policy / fehlerhafte CC-PD, nicht fehlende PSU-Watt. → ⚠  
11. Externes PD + RP2350 nur D± kann HomePod ohne Orange versorgen. → ? (Ziel); Splitter nein ✓  
12. CC-Passthrough ist für HomePod robuster als Decoy+Rp. → ⚠  
13. HomePod braucht PD Explicit Contract (nicht nur Rp+VBUS). → ?  

### Protokolle / Software

14. Weitere undokumentierte Lockdown-Keys ändern Bootmodus. → ? (PutIntoDFU kein Lockdown-Request ✓)  
15. CoreDevice-Dienste nach DDI freigeschaltet ergeben neue Hebel. → ? (DDI fehlt ✓)  
16. Sleep/Wake-Notification kann Recovery/BootedOS toggeln. → ?  
17. MobileDevice-Symbole (`AMDeviceWakeupOperation` etc.) sind nutzbare Exit-APIs. → ? nie belegt  
18. PortDFU/`0xF014` hilft für SoC-DFU. → nein ✓ (anderer Silicon)  

### usbliter8 / Exploit

19. usbliter8 funktioniert auf t8006 HomePod **wenn** `0x1227` vorliegt. → ? (Architektur Code ✓; Live BLOCKED)  
20. Soft Checkm8-ähnlich ohne ROM-DFU. → ? / widerspricht SecureROM-Modell ⚠  

### AirPlay / NCM (älterer Strang)

21. USB HostAttached/NCM steuert AirPlay-Advertising. → ✓ Phänomen dokumentiert; Details in Decision-Chain-Docs  
22. `HPAInsufficientPower` / SMC ist Gatekeeper für AirPlay am Mini. → ✓ Synthese dokumentiert  

---

# 9. Nächste Experimente (priorisiert nach Erfolgschance / Gain)

| Prio | Experiment | Chance / Gain | Abhängigkeit | Risiko |
|------|------------|---------------|--------------|--------|
| **1** | HRT flashen + Phase-4 Stick/Maus an PIO-USB | hoch / Plattform | Board am Mac | niedrig |
| **2** | USB-C Injector Variante B (CC-Passthrough) oder A (Decoy+Rp) Power-only dann Daten | mittel–hoch / Observation ohne Orange | BOM-Freigabe | mittel (VBUS) |
| **3** | HomePod an PIO-USB **nur beobachten** (nach 1+2) | mittel / Timing-Baseline | Host stabil | niedrig Observation |
| **4** | Passiveives SWD/Pad-Mapping (Kontinuität, Fotos, keine Force) | hoch Gain für `0x1227` wenn Treffer | Teardown-Disziplin | Hardware-Schaden bei Fehlkontakt |
| **5** | `brew install libimobiledevice idevicerestore` + Tooling-Parität | hoch / Workflow | — | niedrig |
| **6** | Personalized DDI suchen / mounten | mittel / CoreDevice-Tiefe | Image verfügbar | niedrig |
| **7** | MRE nur wenn legal/Service verfügbar | hoch für Force-DFU | Lizenz/HW | hoch organisatorisch |
| **8** | Desk-DFU-Fremdgerät für usbliter8-Regression | mittel | anderes Apple-DFU-Gerät | getrennt von mini |
| **⛔** | PutIntoDFU-/Soft-DFU-/Restore-DFU-Repeat | kein Gain | — | Zeitverschwendung |
| **⛔** | usbliter8 gegen BootedOS/Recovery | Spec/Arch sagt: braucht DFU | — | Policy |

---

# 10. Anhang

## 10.1 Wichtige Befehle

```bash
# USB-PID (Apple)
ioreg -p IOUSB -l -w0 | python3 - <<'PY'
import sys,re
out=sys.stdin.read()
for b in re.split(r"\+-o\s+", out):
    mvid=re.search(r'"idVendor"\s*=\s*(\d+)', b)
    if not mvid or int(mvid.group(1))!=0x05AC: continue
    mpid=re.search(r'"idProduct"\s*=\s*(\d+)', b)
    mprod=re.search(r'"USB Product Name"\s*=\s*"([^"]*)"', b)
    pid=int(mpid.group(1)) if mpid else -1
    print(f"0x{pid:04X} {mprod.group(1) if mprod else '?'}")
PY

# Recovery
irecovery -q

# HRT
source research_tool/env.sh   # oder: bash research_tool/scripts/build_uf2.sh
bash research_tool/scripts/build_uf2.sh
bash research_tool/scripts/flash_uf2.sh
python3 research_tool/scripts/capture_serial.py /dev/cu.usbmodem*

# Mobile (venv)
source tools/env_mobile.sh
```

## 10.2 Product-ID-Schnellreferenz

| PID | Modus |
|-----|--------|
| `0x12B0` | BootedOS |
| `0x1281` | Recovery (iBoot) |
| `0x12AC` | RestoreOS |
| `0x1227` | SecureROM DFU (nie beobachtet) |

## 10.3 Hardwaredaten (Gerät)

- AudioAccessory5,1 · B520AP · CPID `0x8006` · BDID `0x22` · Build `23L471`  
- UDID `<REDACTED_DEVICE_ID>`  
- RP2350-PiZero · PIO DP/DM GPIO6/7  

## 10.4 Kanonische Dokumente

```
docs/SERCI_CHARTER.md
docs/RESEARCH_PLAN.md
docs/KNOWLEDGE_INDEX.md
docs/OPEN_QUESTIONS.md
docs/H-BOOT-002_GOLDEN_TESTPADS.md
docs/H-BOOT-003_POST_RESTORE_ABORT.md
docs/H-BOOT-004_USB_STATE_REFERENCE.md
docs/H-BOOT-005_STATE_VERIFY.md
docs/H-BOOT-006_RESTOREOS.md
docs/H-BOOT-007_RP2350_RESEARCH_PLATFORM.md
docs/H-BOOT-008_RP2350_PLATFORM_V2.md
docs/H-BOOT-009_USB_HOST_BRINGUP.md
docs/H-BOOT-011_POWER_PATH_ANALYSIS.md
docs/H-BOOT-012_USB_C_DATA_INJECTOR.md
docs/H-BOOT-013_USB_C_ARCHITECTURE_VALIDATION.md
docs/H_DFU4_CONSUMER_DFU.md
docs/MRE_DFU_INFRASTRUCTURE_ANALYSIS.md
docs/NEXT_STEP_1227.md
docs/LUNA-HW-008_USB_C_CAPABILITY.md
docs/SOFTWARE_TRACK.md
docs/TOOLING_MOBILE.md
research_tool/README.md
research_tool/POLICY.md
evidence/runs/20260716_182847_H_IPSW1_full/xref_dfu1_entry/securerom/CONCLUSION.md
```

## 10.5 Quellenarten

| Art | Beispiele |
|-----|-----------|
| Projekt-Evidence | `evidence/runs/*`, `logs/*` |
| Host-Disassembly | MobileDevice, MRE-Absent |
| IPSW 23L471 | H-IPSW-1 xrefs |
| Öffentlich | iFixit Teardown, USB Type-C/PD Overviews (ST/TI/USB.org), Waveshare Wiki |
| Community | Gen1 Debug-Port (nicht mini-Pinout) |

---

## Schlussformel für Übernahme

1. Lies zuerst **H-BOOT-004** (USB-Zustände) und **securerom/CONCLUSION**.  
2. Arbeite Observation-only an **HRT** (Flash → Phase-4 → Injector).  
3. Behandle `0x1227` als **unerreicht**; Force nur mit MRE/SWD-Freigabe.  
4. Wiederhole keine Negativ-Tracks aus `KNOWLEDGE_INDEX` / `MATRIX_CONTINUATION`.  
5. Jede neue Behauptung mit ✓ / ⚠ / ? labeln und Evidence-Pfad angeben.

---

*Ende des Forschungsberichts · Stand 2026-07-22*
