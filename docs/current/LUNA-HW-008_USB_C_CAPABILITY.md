# LUNA-HW-008 – USB-C Full Capability Research

**Gerät:** HomePod mini · `AudioAccessory5,1` · `B520AP` · `t8006` · audioOS 26.5 / `23L471`  
**Zustand:** vollständig zusammengebaut · BootedOS · Mac USB-C · paired · DevMode on · kein DDI  
**Live-Capture:** `evidence/luna_hw008/` · TS `20260715_184922`  
**Constraint:** kein Zerlegen · kein Flash/Restore/Unpair · Manus HomePod unversehrt  

Dieses Dokument ordnet den **USB-C-Port** systematisch ein – bewiesen / theoretisch / testbar / Software-blockiert / Hardware-blockiert / fehlender Nachweis – ohne frühere Annahmen als Wahrheit zu übernehmen. Frühere Captures dienen nur als Querverweis, wenn live bestätigt.

---

## Kurzfazit

Über USB-C exponiert der HomePod mini in BootedOS **genau eine Composite-Funktion**:

1. **Apple USB Multiplexor** → usbmux / Lockdown / MobileDevice  
2. **2× CDC-NCM** → Ethernet `en12`/`en13` → RSD / CoreDevice-Tunnel / IP-Dienste (HAP, Companion, …)

Dazu: **USB-Stromversorgung als Sink** (~500 mA Allocation, Extern verbunden).

**Nicht** exponiert: USB Audio, HID, Mass Storage, DFU-Interface, DisplayPort/TB Alt-Mode, SuperSpeed-Datenlink (aktuell HS), Factory-Test-Endpoints.

Alles andere (LED, Amp, Mic, Touch, Sensor-I²C) läuft hinter dem **S5**/audioOS und ist nur über **vermittelte Protokolle** (Lockdown Read, HAP über NCM, ggf. Companion) erreichbar – oder gar nicht.

---

# 1. USB Physical Layer

## Live bewiesen

| Feld | Wert | Bedeutung |
|---|---|---|
| `idVendor` | `0x05AC` | Apple |
| `idProduct` | `0x12B0` (4784) | BootedOS |
| `bcdUSB` | `0x0210` | USB 2.10 Descriptor |
| `Device Speed` | `2` (= High Speed) | **aktiver Link = USB2 HS** |
| `USBSpeed` | `3` (= Super in Enum) | Port-/Stack-Fähigkeit am Host; ≠ negotiated link |
| `bNumConfigurations` | `1` | eine Config |
| `bMaxPacketSize0` | 64 | EP0 HS-üblich |
| `bcdDevice` | `0x0501` | Device revision |
| Product String | `HomePod` | |
| Personality `idProductArray` | `0x1290, 0x12A0, 0x12B0` | AppleUSBHostiOSDevice match range |

### Interfaces (bewiesen)

| IF# | Name | Class/Sub/Proto | EPs | Treiber / BSD |
|---|---|---|---|---|
| 0 | Apple USB Multiplexor | 255 / 254 / 2 | 2 | `usbmuxd` |
| 1 | NCM Control | 2 / 13 / 0 | 1 | `AppleUSBNCMControl` |
| 2 | NCM Data | 10 / 0 / 1 | 2 | `AppleUSBNCMData` → **en13** (AltSetting 1) |
| 3 | NCM Control | 2 / 13 / 0 | 0 | `AppleUSBNCMControl` |
| 4 | NCM Data | 10 / 0 / 1 | 2 | `AppleUSBNCMData` → **en12** (AltSetting 1) |

Zusätzlich: `AppleUSBHostiOSDevice` Personality.

### Explizit nicht sichtbar

- USB Audio Class (`bInterfaceClass=1`)
- HID (`3`)
- Mass Storage (`8`)
- DFU Runtime/Mode Interface
- Video / Billboard / DP Alt Mode Descriptors
- zweite Configuration mit anderen Funktionen

## Theoretisch möglich

- **Andere USB-PIDs / Modes** in anderen Boot-Zuständen: Recovery `0x1281`, DFU `0x1227` (historisch/Projekt; DFU nie live beobachtet) – anderer Descriptor-Satz möglich.  
- **USB3 SuperSpeed**, falls Kabel/Port/Device-Firmware SS-Companion-Descriptors anbietet – derzeit **nicht** negotiated.  
- **Vendor Requests** auf EP0 zu Mux/NCM (Apple-proprietär) – theoretisch mehr als Standard-CDC.  
- Alternate Modes (DP/TB): theoretisch auf USB-C-Stecker-Ebene, aber **kein** Billboard/Alt-Mode in diesem BootedOS-Composite.

## Praktisch testbar (safe)

- Descriptor/IOREG-Dump (gemacht)  
- Geschwindigkeit: Host-Key `Device Speed` beobachten bei anderem Kabel/Port  
- Interface-Claim: bestätigt exclusive durch `usbmuxd`/`AppleUSBNCM*` (HW-002)  
- **Nicht** empfohlen ohne Freigabe: aggressive Vendor-Request-Fuzzer

## Software-blockiert

- Host-Treiber claimen alle 5 IFs → Userland kann keine Raw-Endpoints öffnen  
- Keine zusätzliche Config zum Umschalten aus Userland

## Hardware-/Firmware-blockiert (aktuelle Config)

- Kein Audio/HID-Endpoint in der vom Device veröffentlichten Config  
- Aktiver Link = HS trotz Super-Enum am Port  
- Alt-Modes nicht als USB Device Function exponiert

## Fehlender Nachweis

- Vollständiger SS Companion Descriptor Dump (falls latent)  
- CC-Line-Zustände / Orientation-Bits (nur indirekt über HPM)  
- EP0 Vendor-Request-Katalog Mux  
- Ob Recovery/DFU andere USB-Klassen exponiert (bewusst nicht forciert)

---

# 2. Power Delivery

## Live bewiesen

| Signal | Wert |
|---|---|
| Rolle | HomePod = **Sink**, Mac = Source (USB-versorgt, oranges Blinken) |
| `UsbPowerSinkAllocation` | **500 mA** |
| Host `kUSBBusCurrentAllocation` | 500 mA |
| Mac-Port | `Port-USB-C@2` unter **AppleHPM** (SPMI HPM), Limits wake **3000 mA** |
| Lockdown `com.apple.mobile.battery` | `ExternalConnected=true`, `HasBattery=false`, `ExternalChargeCapable=true`, Capacity 100 |

## Theoretisch möglich

- Höhere Sink-Currents (bis Port-Limit), falls Device/Host neu verhandeln  
- Sink↔Source-Swap (DRP), falls HomePod jemals Source werden könnte (im Normalbetrieb nicht beobachtet)  
- PD PDO-Profile jenseits Default-USB-Ladung  
- Power-only ohne Daten (anderes Kabel/Mode)

**Hinweis CD3217:** Das ist typischerweise ein **älterer Host-PD-Controller**. Am M4-Mac erscheint live **AppleHPM**/`Port-USB-C`, nicht ein als „CD3217“ gelabelter Node. HomePod-seitiger USB-C-PD-IC ist ohne Teardown **nicht** sichtbar.

## Praktisch testbar

- IOREG Power Keys (gemacht)  
- Lockdown battery (gemacht)  
- Anderes USB-C-Netzteil **ohne** Daten an den HomePod (Power-only) vs. Mac-Kabel – Verhalten der LED/Boot (User-kontrolliert, kein Flash)

## Software-blockiert

- Keine Userland-API zum Setzen von PDOs am HomePod  
- Kein exakt exponierter PDO-mV-Tree in IOREG für dieses Device

## Hardware-blockiert / Firmware

- HomePod im Mac-Kabel-Betrieb bleibt Sink  
- Interne Rails (Amp/LED/Mic) nicht über USB-C Host messbar

## Fehlender Nachweis

- PD-Message-Trace (CC/PD sniff)  
- Max negotiated current unter Lab-Sinks  
- HomePod als Source?

### Kann USB-C mehr als Strom?

**Ja – Daten:** Mux + 2× NCM.  
**Nein –** keine zusätzlichen Power-alt-Modes sichtbar, die Hardware „freischalten“.

---

# 3. USB Transport

## Was läuft wirklich über USB? (bewiesen)

```
USB-C
 ├─ IF0 Multiplexor ──► usbmuxd ──► Lockdown / MobileDevice APIs
 │                         SecureStart ausgewählter Dienste (notif, file_relay, MIM, …)
 │
 ├─ IF1–4 NCM×2 ──► en12 / en13
 │         ├─ RSD (remotectl ncm-1): Tunnel, lockdown.remote.untrusted, notif, logTransfer
 │         ├─ CoreDevice Tunnel (utun, z.B. fd33:…::1) = coredevice-1 (+ viele Shims)
 │         ├─ HAP TCP :54164 (HomePodSensor)  ← über NCM IP
 │         └─ Companion-Link TCP :49153      ← über NCM IP
 │
 └─ VBUS Power ──► Sink ~500 mA
```

| Protokoll | Über USB? | Status |
|---|---|---|
| usbmux | ja (IF0) | 🟢 |
| Lockdown | ja (über usbmux) | 🟢 GetValue |
| MobileDevice | ja (Host-API → usbmux) | 🟢 |
| CoreDevice | ja (Tunnel über NCM) | 🟢 connected, no DDI |
| RSD / RemoteXPC | ja (NCM + Tunnel) | 🟢 gelistet |
| DTX / Instruments | shim gelistet | 🟡 ohne DDI nicht nutzbar |
| Companion | TCP über NCM (+ ggf. Wi‑Fi) | 🟢 TCP USB |
| NCM | ja | 🟢 |
| HAP | TCP über NCM (+ LAN) | 🟢 TCP USB |
| AirPlay / RAOP | **nicht** als USB-Dienst; HomePod wirbt derzeit kein AirPlay | 🔴 über USB / aktuell am Pod |

## Dienst-Kommunikation

- **Mux-Welt:** Host Tools ↔ Lockdown ↔ audioOS Daemons  
- **NCM-Welt:** IP/v6 ↔ RSD handshake ↔ CoreDevice Service Hub  
- **HAP/Companion:** unabhängig von Lockdown, über IP auf denselben USB-Ethernet-Ifaces  

## Software-blockiert

- DDI-abhängige Shims (sysdiagnose, diagnostics_relay Nutzung, process list, …) → `0xe800010f` MissingVariant board 34 / chip 32774  
- Viele RSD-Namen via SecureStart `0xe8000003` ohne Enable  

## Fehlender Nachweis

- Vollständige RemoteXPC-Methodenmaps der startbaren Dienste  
- Companion-Protokollsequenzen über NCM (über TCP-Connect hinaus)

---

# 4. Audio

| Pfad | Bewiesen | Theoretisch | Testbar | Block |
|---|---|---|---|---|
| USB Audio Class | **abwesend** | andere Boot-Config | Descriptor-Watch | Firmware-Config |
| CoreAudio HomePod Device | **kein** | — | Enumeration | kein Treiberangebot |
| Lockdown `com.apple.mobile.audio` | query OK, **keys=0** | versteckte Keys | CopyValue | Soft: leer |
| AirPlay/RAOP HomePod | **nicht advertisiert** (live) | wenn Wi‑Fi/Stack aktiv | dns-sd | Soft/State; nicht USB-Endpoint |
| Companion | TCP OK | Media/Continuity | Protokoll | ≠ Amp-Register |
| Diagnose-Audio / Testton RPC | nicht gefunden | hinter DDI/Factory | nur mit DDI/Docs | Soft: DDI fehlt |
| Interne Amp-Steuerung | nein über USB-IF | S5 I²C | Teardown | HW hinter S5 |

**Fazit Audio über USB:** Kein isochrones USB-Audio. Höchstens vermittelte Streams über IP (wenn advertisiert) oder Companion – nicht über einen Audio-Endpoint.

---

# 5. Mikrofone

| Frage | Antwort |
|---|---|
| USB Capture Endpoint? | **Nein** (kein Audio-IF) |
| Lockdown Pegel/Loopback Domain? | Domains audio/siri/voice/sensors = **keys=0** |
| corecaptured RSD | Name gelistet; kein Mic-Capture-Nachweis |
| Warum genau? | Composite published nur Mux+NCM; Mics = PDM hinter S5; kein UAC; keine public Mic-RPC ohne Entitlement/DDI |

**Status:** 🔴 Capture über USB. 🟠 unklar ob personalized DDI jemals Mic-Diagnose freigibt.

---

# 6. LEDs

| Pfad | Status |
|---|---|
| USB HID/Vendor LED | 🔴 nicht in Descriptor |
| Lockdown LED Domain | 🔴 keine Keys |
| HAP | 🟠 theoretisch Accessory-Apps könnten Status spiegeln – kein LED-Control belegt |
| Companion | 🟠 unbelegt |
| Darwin Notification Capability | 🟡 Capability existiert – **kein** sicherer bekannter Name; Blind-Post vermieden |
| Beobachtetes Orange-Blinken | Firmware-Reaktion auf **USB-Power/Host-Attach**, nicht Host-API |

---

# 7. Touch

| Pfad | Status |
|---|---|
| USB HID Digitizer | 🔴 0 Treffer (HW-002) |
| Accessibility Domain | nur iTunes-Flags = 0 |
| Eventstream über Lockdown/RSD | 🔴 nicht belegt |
| Factory Touch-Test | 🔴 kein public Endpoint |

---

# 8. Sensoren

| Sensor | Über USB? | Dienst | Status |
|---|---|---|---|
| Temp / Feuchte (HDC-Klasse) | **indirekt ja** | HAP `HomePodSensor` :54164 auf **en12/en13** | 🟡 TCP 🟢; Wert braucht HomeKit |
| Licht (ALS) | nein belegt | — | 🔴 |
| Batterie/USB-Extern | ja | Lockdown `mobile.battery` | 🟢 |
| Thermal Lockdown Domain | keys=0 | — | 🔴 |
| Disk/NANDInfo | ja | `disk_usage` | 🟢 (nicht Umweltsensor) |

---

# 9. Firmware (sichtbar über USB)

| Komponente | Quelle | Wert |
|---|---|---|
| OS | Lockdown / CoreDevice | 26.5 / `23L471` |
| ProductName | Lockdown | `Apple TVOS` (audioOS-Familie) |
| iBoot | Lockdown `FirmwareVersion` | **`iBoot-13822.120.5`** |
| SoC | Lockdown | `HardwarePlatform=t8006`, ChipID 32774 (`0x8006`) |
| Board | Lockdown | BoardId **34**, `B520AP` |
| Production fuse | CoreDevice / Lockdown | prod / ProductionSOC true |
| Images am Host | DeveloperDiskImages | iOS/tvOS/watchOS/xrOS_DDI – **kein** AudioAccessory-DDI |
| Restore/DFU Images | — | nicht gemountet; nicht untersucht (Constraint) |

Rollen: **iBoot** → **audioOS**; USB-Firmware exponiert Mux+NCM-Stack im AP-OS.

---

# 10. Developer

| Feature | Status |
|---|---|
| Developer Mode | 🟢 enabled |
| Pairing | 🟢 manualPairing |
| DDI Services | 🔴 `ddiServicesAvailable=false` |
| Enable DDI | 🔴 `0xe800010f` MissingVariant `boardID:34 chipID:32774` · Host mountet `tvOS_DDI` |
| Host DDI Ordner | iOS/tvOS/watchOS/xrOS – **AudioAccessory fehlt** |
| Capabilities | Create Service Connection, Post Darwin Notification, Get Lock State, … |
| process list / sysdiagnose | blockiert ohne DDI |

**Fehlt:** Personalized Developer Disk Image Variant für AudioAccessory5,1 / B520AP.

---

# 11. Factory (nur belegbare Hinweise)

Host-`MobileDevice`-Strings: Restore/Baseband/FactoryDiskImage/Calibration **generisch** – **keine** HomePod-spezifischen „LED Test / Speaker Sweep / Mic Loopback“-Service-IDs gefunden.

Lockdown Domains `factory`, `mobile.factory`, `calibration`, `fahrenheit` → **keys=0**.

**Kein** öffentlich belegbarer, startbarer Factory-Test-Endpoint über USB in BootedOS.

---

# 12. Grenzen – Status-Tabelle

| Funktion | Status | Begründung |
|---|---|---|
| USB-Daten Mux (usbmux/Lockdown) | 🟢 | IF0 live, CopyValue/SecureStart |
| Dual-NCM Ethernet | 🟢 | en12/en13 live |
| CoreDevice-Tunnel über USB | 🟢 | connected |
| Geräteidentität / iBoot-Version lesen | 🟢 | Lockdown global |
| USB-Power-Zustand lesen | 🟢 | Sink 500 mA + battery ExternalConnected |
| HAP Temp/Feuchte-Transport über USB-NCM | 🟢/🟡 | TCP bewiesen; Characteristic-Wert noch HomeKit |
| Companion über USB-NCM | 🟢/🟡 | TCP; höhere Protokollnutzung offen |
| Developer Mode flag | 🟢 | enabled |
| Personalized DDI / Diagnose-RPC | 🟡 | theoretisch vorgesehen, Host-Variant fehlt |
| Darwin-Notification → LED/UI | 🟠 | Capability da, Namen/Wirkung ungeklärt (nicht geblinden) |
| Companion → Audio/LED | 🟠 | TCP da, Semantik ungeklärt |
| USB3 SS Datenpfad | 🟠 | Enum Super am Port, Link HS; Spec unklar |
| PD höher / Role swap | 🟠 | nicht beobachtet; Trace fehlt |
| AirPlay Audio zum HomePod über USB | 🔴 | kein UAC; kein AirPlay-Advert am Pod live |
| USB Mic Capture | 🔴 | kein Audio-IF / leere Domains |
| LED Direct Control | 🔴 | kein Endpoint/Domain |
| Touch Eventstream | 🔴 | kein HID |
| ALS / Amp Register | 🔴 | nicht exponiert |
| Factory Acoustic/LED Tests | 🔴 | kein belegbarer Endpoint |
| DFU über diese Session | 🔴 | irecovery fail; PID 0x12B0 |

---

# Endfragen

### 1. Was kann der USB-C-Port heute bereits?

- High-Speed USB2 Composite: **Mux + 2× NCM**  
- **Stromversorgung** als Sink (~500 mA Allocation)  
- **Lockdown-Inventar** (Identität, iBoot, Battery/Extern, Disk…)  
- **IP über USB**: CoreDevice/RSD, **HAP-Sensor-TCP**, **Companion-TCP**  
- Developer Mode / Pairing (ohne DDI)

### 2. Was wurde noch nicht untersucht?

- PD-CC-Sniff / PDO-Trace  
- vollständiger EP0 Vendor-Request-Map des Multiplexors  
- Companion- und HAP-Session-Payloads (Crypto) über NCM  
- Verhalten unter Power-only-Kabel / anderem Port / SS-Kabel Matrix  
- Recovery/DFU USB-Descriptors (bewusst nicht forciert)  
- sichere Darwin-Notification-Namen (nur dokumentierte)

### 3. Theoretisch erreichbar?

- HAP Characteristic Reads (Temp/Feuchte) über bestehende HomeKit-Session **über denselben USB-NCM-Pfad**  
- Mehr Diagnose/Logs **wenn** AudioAccessory-DDI erscheint  
- Andere USB-Modi in Recovery/DFU (eigenes Risikoprofil)  
- Evtl. höhere Protokollnutzung von Companion

### 4. Definitiv ausgeschlossen (aktueller BootedOS-Descriptor)?

- USB-Audio-Class Capture/Playback  
- USB-HID Touch/LED  
- Direct Amp/Mic/LED-Register über USB-IF  
- Host-seitiges DFU in dieser PID-Session  

### 5. Forschungslücken

- Personalized **DDI Variant** board 34 / chip 32774  
- Ob USB-Power-Zustand AirPlay-Advertising unterdrückt  
- Ob NCM-Dienste jenseits HAP/Companion HW-Telemetrie liefern  
- Host-HPM vs. Device-PD-Controller Mapping  

### 6. Fehlende Experimente (safe priorisiert)

1. Home-App: Temp/Feuchte Screenshot → Sensor🟢  
2. Power-only vs. Data-Kabel: dns-sd AirPlay am HomePod?  
3. Passiver PD-Analyzer am Mac-Port  
4. Dokumentierte Darwin Notifications (falls Apple-Liste) – **ein** Name  
5. Warten/Validieren offizieller AudioAccessory-DDI  

### 7. Ein Jahr Forschung – größtes Potenzial des USB-C-Ports?

**Nicht** LED/Amp-Register-Direct (das bleibt hinter S5).  

**Größtes Potenzial:** den USB-C-Port als **stabile, lokale, kabelgebundene IPC-Brücke** ausbauen:

1. **NCM + HAP/HomeKit** → Sensorik & Home-Zustand ohne WLAN-Abhängigkeit  
2. **NCM + CoreDevice/RSD** → falls DDI kommt: Logs, Diagnostics, ggf. Audio-Self-Tests  
3. **Mux + Lockdown** → Identität, Power, Health-Metadaten  
4. Langfristig: dokumentierte Companion-Fähigkeiten als Media-Steuerung  

Kurz: USB-C ist bereits ein **dualer High-Speed-Daten- + Power-Port mit Apple-Device-Stack**; das Potenzial liegt in **IP- und Lockdown-Vermittlung**, nicht in einem versteckten USB-Audio/HID-Gerät.

---

## Artefakte

- `evidence/luna_hw008/raw/` – ioreg, remotectl, battery, NCM probes  
- `evidence/luna_hw008/analysis/` – Decodes, Composite-Map, RSD-Liste, Identity  
- Querverweise: HW-001 Interfaces, HW-002 HPM/Claim, HW-007 Path Matrix  

## Constraints

Read-only / keine Factory-Writes / keine Unpair/Restore/Flash / keine Entitlement-Fakes.
