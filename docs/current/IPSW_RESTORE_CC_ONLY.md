# IPSW_RESTORE_CC_ONLY

**Frage:** Kann ein HomePod mini (`AudioAccessory5,1`), der nur über AppleUVDM/CC (`0x7700`) erreichbar ist und **nicht** als USB-Gerät enumeriert, mit einer offiziellen Apple-IPSW wiederhergestellt werden?

**Methode:** Reverse Engineering (MobileDevice, AMPDevicesAgent/Configurator-Imports, AppleUVDMLib, restoreOS-Bezüge) + Abgleich mit belegten Restore-/Recovery-Läufen.  
**Nicht:** Perform-Actions, Flash, unbekannte UVDM-Writes.

**Datum:** 2026-08-05

---

## Verdict

**Nein.** Offizielle IPSW-Wiederherstellung des **AP/audioOS** setzt zwingend einen USB-Restore-Kanal voraus (`0x12B0` → Mux/Lockdown, und/oder `0x1281` Recovery, und/oder `0x1227` SecureROM-DFU, danach typisch `0x12AC` RestoreOS).

Über AppleUVDM/CC wird **keine** IPSW übertragen. Der Prozess blockiert **vor** jedem Image-Transfer — bei der **Geräteerkennung**.

| Aussage | Label |
|---------|--------|
| MobileDevice-Restore-Strings enthalten **kein** `AppleUVDM` / `UVDM` | **BELEGT** (Scan dieser Session) |
| AppleUVDMLib exportiert nur Access/Stream/Params/Lock — **kein** Restore/IPSW/DFU-Image-API | **BELEGT** |
| Soft-Recovery = Lockdown `EnterRecovery` über **usbmux** | **BELEGT** (Phase 3.2) |
| Live CC-only = kein usbmux-Gerät → kein `AMDevice` / kein mux ID | **BELEGT** (Phase 4.1 + Live) |
| Erfolgreicher Finder-Restore-Pfad historisch: `0x12B0→0x1281→0x12AC→0x12B0` | **BELEGT** (H-BOOT-004) |
| „Port DFU“ / Ace-UARP ≠ HomePod-AP-IPSW | **BELEGT** (MD-Strings: `USBPortController1`, Ace3Firmware, sibling zu AP-DFU per `locationID`) |

---

## 1. Offizieller Restore-Prozess (RE)

### 1.1 Soft-Pfad (BootedOS vorhanden)

```
Configurator / Finder / AMPDevicesAgent
  → MobileDevice: AMDeviceConnect + Session (usbmux IF0)
  → AMDeviceEnterRecovery          ← Lockdown Request "EnterRecovery"
  → USB Re-Enum: 0x12B0 → 0x1281
  → AMRestorableDeviceRestore*
  → iBEC / Ramdisk / Images über USB
  → 0x12AC RestoreOS (AMRestoreMuxed* / Ramrod)
  → Abschluss → 0x12B0
```

**BELEGT:** Phase 3.2 REPORT; MD-Symbol `EnterRecovery`; AMPDevicesAgent importiert `AMDeviceEnterRecovery` + `AMRestorableDeviceRestore*`.

### 1.2 Recovery-Pfad (bereits `0x1281`)

MobileDevice: Recovery-Mode-Device (`Apple Mobile Device (Recovery Mode)`).  
Befehle/Dateien nur wenn „device is in recovery mode“ — sonst explizite Fehlerstrings (`Can't send file since device is not in recovery mode`). **BELEGT**

Image-Transfer-Namen in MD: `_sendLargeFile`, `_handleKernelCacheRequest`, `_handleRecoveryOSImageRequest`, … alle an **`AMRestoreMuxedDeviceMessage`** — **Muxed** = USB-Mux-Kanal. **BELEGT**

### 1.3 SecureROM-DFU-Pfad (`0x1227`)

`AMDFUModeDevice` / „Apple Mobile Device (DFU Mode)“.  
Host matched **USB**-DFU-Geräte (`DFU mode device connected with ECID…`, `locationID`).  
HomePod: `0x1227` in Projekt-Watches **0 Treffer**. **BELEGT** (Negativ)

### 1.4 restoreOS

Gerätseitiger Darwin-Zustand mit Host-PID **`0x12AC`**.  
Host spricht weiter über Restorable/Muxed-Kanäle — nicht über UVDMLib. **BELEGT** (PID-Timeline + MD `AMRestoreMuxed*`)

### 1.5 AppleUVDM

| API-Fläche | Inhalt |
|------------|--------|
| AppleUVDMLib | `open/close`, `read/writeAccess`, `read/writeStream`, `getTransportParameters`, `lockBus`/`unlockBus` |
| Kernel Ace | u. a. `mUFC` / `aUFC` — Mode/Reset, **kein** IPSW-Pipeline |
| Consumer-Client mit UVDM-Entitlement | **fehlt** (Phase 3.1) |

**BELEGT:** Kein Restore-/IPSW-Pfad in UVDMLib-Exports; Recovery explizit **nicht** über UVDM (Phase 3.2).

### 1.6 idevicerestore

Tool auf diesem Host **nicht** installiert (`idevicerestore not found`).  
Projektbeleg: Soft-Restore/Recovery laufen über MobileDevice/USB-PIDs (H-BOOT-004).  
Öffentliche idevicerestore/libirecovery-Architektur matcht USB-DFU/Recovery-Geräte — **kein** UVDM-Transport in Apple-MD-Strings gefunden.  
Für UVDM-IPSW: **kein Beleg**; Widerspruch zu MD-Negativscan. Label für OSS-Detail ohne lokale Binary: nicht als Fakt über Apple-Stack hinaus behaupten.

### 1.7 Apple Configurator

- `enterRecovery:` / MobileDeviceKit → `AMDeviceEnterRecovery` (**BELEGT**, Phase 3.2)  
- Phase-40-Scan: **kein** UVDM-Entitlement in Configurator-Trefferdatei (`configurator_uvdm_ent.txt` leer)  
- Kein Beleg für IPSW-Send über AppleUVDM

---

## 2. Wird IPSW irgendwo direkt über AppleUVDM übertragen?

**Antwort: Nein — in den untersuchten offiziellen Host-Komponenten nicht.**

| Prüfpunkt | Ergebnis | Label |
|-----------|----------|--------|
| `MobileDevice` Restore-/DFU-Stringmenge × `UVDM`/`AppleUVDM` | **0 Treffer** | **BELEGT** |
| IPSW-große Payloads (`_sendLargeFile`, KernelCache, RecoveryOS Image, NOR, …) | gebunden an `AMRestoreMuxedDeviceMessage` | **BELEGT** |
| Restorable ohne Mux | `Can't locate restorable device since AMDevice has no mux ID` / `No restorable exists for mux ID` | **BELEGT** |
| Device-Notify ohne usbmux | `…disabled both RemoteXPC and usbmuxd` / `RemoteXPC unsupported… usbmuxd is disabled` | **BELEGT** |

### Abgrenzung: Port DFU / Ace UARP

MobileDevice kennt **Port DFU** / `AMPortDFUModeDevice` / Ace3UARPExternalDFU* / `USBPortController1,USBFirmware`.

Das ist Firmware für den **USB-C-Port-Controller (Ace/HPM)**, gematcht über USB **`locationID`** als Sibling zu AP-DFU — **nicht** der HomePod-AP-IPSW-Restore über CC/UVDM.

**BELEGT** (Stringinhalte). Gleichsetzung mit audioOS-IPSW-Restore wäre falsch.

---

## 3. Setzt jeder AP-IPSW-Restore USB voraus?

**Für den offiziellen Apple-Stack: ja** — einer der USB-Gerätezustände:

| Zustand | USB Product (Host) | Rolle |
|---------|-------------------|--------|
| BootedOS | `0x12B0` | Mux → EnterRecovery → Restore-Start |
| Recovery | `0x1281` | iBoot; Datei/Kommandos; Einstieg Restore |
| RestoreOS | `0x12AC` | laufende Wiederherstellung |
| SecureROM DFU | `0x1227` | DFU-Image-Pfad (am HomePod nie beobachtet) |

Nur AppleUVDM `0x7700` (CC) erfüllt **keinen** dieser Zustände. **BELEGT**

---

## 4. Exakter Blocker (CC-only Live)

```
[Jetzt]
  AppleUVDM / CC  PID 0x7700
  IOUSBHostDevice = 0
  usbmux list = leer
        │
        ▼
  BLOCKER A — Device Discovery
  Kein AMDevice / kein mux ID / kein DFU-/Recovery-USB-Device
  MobileDevice: kein Restorable
        │
        ✗ AMDeviceEnterRecovery         (braucht BootedOS-Mux + Lockdown)
        ✗ Recovery send file/command    (braucht 0x1281)
        ✗ AMDFUModeDevice IPSW stage    (braucht 0x1227)
        ✗ AMRestoreMuxed* large file    (braucht Muxed USB session)
        │
        ▼
  IPSW wird nie geöffnet/gesendet
```

**Erster harter Schritt:** Erkennung eines Restorable/DFU/Recovery-**USB**-Geräts.  
Alles danach (Personalization, iBEC, Ramdisk, ASR/Ramrod) wird nicht erreicht.

---

## 5. „Falls theoretisch möglich“ — PoC?

**AP-IPSW über UVDM:** In offiziellen Komponenten **nicht** als Pfad belegt → **kein** Flash-PoC, **kein** Senden unbekannter UVDM-Payloads.

### Erlaubter Observational-PoC (kein Flash, keine unbekannten Daten)

Nur Host-seitig dokumentieren, dass Restore **gar nicht startet**:

```bash
# A — kein USB-Apple-Device
ioreg -p IOUSB -l -w0 | grep -E 'idProduct|HomePod' || true

# B — kein usbmux-Gerät
idevice_id -l || true
# erwartet: leer

# C — optional: Configurator/Finder öffnen
# erwartet: HomePod nicht als wiederherstellbares USB-Gerät
# Keine „Restore“-Aktion auslösen, die Images senden würde.
```

**Erfolgskriterium des PoC:** Restore-UI/CLI findet kein Gerät → Abbruch **vor** IPSW-Transfer. Das bestätigt den Blocker, ohne Flash.

---

## 6. Was wieder Restore ermöglichen würde

Nur Zustände, die den offiziellen Stack wieder bedienen (aus RE + Historie):

1. Wieder **USB `0x12B0`** (goOnBus / Power-Cycle — siehe `USB_ONBUS_OFFICIAL_PATH.md`)  
2. Oder **`0x1281` / `0x1227`** (Recovery/DFU)  
3. Dann erst offizielle IPSW über MobileDevice/Configurator/Finder

UVDM allein reicht dafür nach aktuellem RE-Stand **nicht**.

---

## Artefakte

```
artifacts/ipsw_restore_cc_only/
  logs/MobileDevice_restore_uvdm_strings.txt
  logs/blocker_quotes.txt
  logs/AppleUVDMLib_exports.txt
  logs/amp_configurator_restore_uvdm.txt
docs/IPSW_RESTORE_CC_ONLY.md
```
