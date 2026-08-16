# LUNA-HW-001 – Live Hardware Investigation (USB, zusammengebaut)

**Status:** Capture erfolgreich · read-only · kein Zerlegen / Flash / Jailbreak  
**Host:** Apple Silicon Mac (M4-Klasse) · macOS 25.x  
**Capture-ID:** siehe `raw/LATEST_TS.txt`

## Kurzfazit

Der orange blinkende HomePod mini ist **nicht** im USB-Recovery-Modus.

Er ist per USB als **BootedOS** (`idProduct = 0x12B0`) erreichbar, paired, mit dualem **NCM**-Ethernet und **usbmux**-Multiplexor. CoreDevice meldet das Gerät als **HomePod mini / AudioAccessory5,1 / B520AP** mit laufendem OS.

## Aktueller USB-Modus

| Signal | Wert | Bedeutung |
|---|---|---|
| USB Product | HomePod | Geräte-String |
| idVendor | `0x05AC` | Apple |
| idProduct | `0x12B0` | BootedOS (normaler Mobile-Device-Modus) |
| bcdDevice | `0x0501` (dezimal 1281) | USB-Device-Revision · **nicht** Recovery-PID |
| bcdUSB | `0x0210` | USB 2.10 |
| Device Speed | High Speed | USB2-Pfad (HS-Port) |
| SupportsIPhoneOS | Yes | Host behandelt als iPhoneOS-Klasse |
| `irecovery -q` | Unable to connect | **kein** Recovery (`0x1281`) / DFU (`0x1227`) |

### Orangees Blinken

LED-Zustand **≠** USB-Recovery. In diesem Capture bedeutet Orange-Blinken **nicht** `0x1281`. Das Gerät ist gebootet und per CoreDevice/`usbmux`+NCM adressierbar.

## Verbaute Hardware (über USB/CoreDevice ableitbar)

| Feld | Wert |
|---|---|
| marketingName | HomePod mini |
| productType | AudioAccessory5,1 |
| hardwareModel | B520AP |
| CPID (aus USB-Serial/UDID-Prefix) | `0x8006` (t8006 / S5) |
| cpuType | arm64e |
| platform (CoreDevice) | tvOS |
| deviceType | homePod |
| isProductionFused | true |
| bootState | booted |
| osVersionNumber | 26.5 |
| osBuildUpdate | 23L471 |
| developerModeStatus | enabled |
| ddiServicesAvailable | false |
| hasInternalOSBuild | false |
| transportType | wired |
| tunnelState | connected (TCP over USB NCM) |
| pairingState | paired |
| authenticationType | manualPairing |

Sensitive IDs (UDID/ECID/Serial) liegen nur in `raw/` und sind hier redigiert.

## Über USB sichtbare Schnittstellen (Host-Device)

Unter `HomePod@…` (IOUSBHostDevice) erscheinen **genau 5 Interfaces**:

| # | Name | Class | SubClass | Protocol | Endpoints | Host-Treiber / BSD |
|---|---|---|---|---|---|---|
| 0 | Apple USB Multiplexor | 255 | 254 | 2 | 2 | `usbmuxd` UserClient |
| 1 | NCM Control | 2 (CDC) | 13 (NCM) | 0 | 1 | `AppleUSBNCMControl` |
| 2 | NCM Data | 10 (CDC-Data) | 0 | 1 | 2 | `AppleUSBNCMData` → **en13** |
| 3 | NCM Control | 2 (CDC) | 13 (NCM) | 0 | 0 | `AppleUSBNCMControl` |
| 4 | NCM Data | 10 (CDC-Data) | 0 | 1 | 2 | `AppleUSBNCMData` → **en12** |

Zusätzlich: `AppleUSBHostiOSDevice` (Personality am Device).

### Explizit **nicht** sichtbar

- kein USB Audio Class (`bInterfaceClass = 1`)
- kein USB Mass Storage
- kein DFU-Interface (`0x1227`)
- kein Recovery/iBoot-Protokoll (`irecovery` fail)
- kein HID der HomePod-Sensorik über diese Composite-Config

## Netzwerkpfad (read-only Beobachtung)

- **en12** / **en13**: aktiv, NCM-Pair (wie in früherer Audio-Research)
- CoreDevice-Tunnel: IPv6 über USB-Tunnel (`utun*`), `tunnelTransportProtocol: tcp`
- Keine Open-DDI-Services (`ddiServicesAvailable: false`)

## Was man damit über die Hardware weiß – und was nicht

### Gewonnen (ohne Zerlegen)

1. SoC-Familie: **t8006 / B520AP / AudioAccessory5,1**
2. Production-Fuse gesetzt
3. Laufendes Consumer-OS 26.5 (23L471), nicht RestoreOS/DFU
4. USB-Funktionsschnittstelle ist **Mobile-Device-Composite**: Mux + 2× NCM
5. Host-seitige Dev-Services beschränkt (kein DDI gemountet)

### Nicht über USB bestimmbar (braucht Teardown oder andere Quellen)

- PCB-Revision, Mikrofon-Array-Hardware, Amp/DAC-Chips, Wi‑Fi/BT-Modul-Marking
- Spannungsrails, interne Flex-Kabel, Sensor-Platzierung
- BootROM/DFU-Erreichbarkeit (in diesem Zustand nicht exponiert)

## Constraints eingehalten

- nicht zerlegt
- nicht geflasht
- kein Jailbreak
- keine Security-Bypasses
- nur lesende System-/USB-/CoreDevice-Abfragen

## Artefakte

- `raw/` – Rohdumps (ioreg, ifconfig, devicectl, irecovery)
- `analysis/` – gefilterte Summaries
- `docs/RESULT.md` – dieses Dokument
