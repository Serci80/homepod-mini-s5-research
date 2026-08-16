# PID 0x12B0 — Architekturkarte (HomePod mini / AudioAccessory5,1)

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Gerät:** `AudioAccessory5,1` · `t8006` · CPID `0x8006` · USB `0x05AC:0x12B0`  
**Methode:** Auswertung gesicherter Logs + read-only Live-Probe `20260710_152724`  
**Constraints:** kein Restore, keine Firmware, kein Reboot/EnterRecovery, kein Pairing-Change

---

## 1. Kernthese

**PID `0x12B0` ist kein „leerer Normalmodus“.** Er ist der von macOS explizit als **Apple-iOS-Gerät** behandelte USB-Servicezustand:

- Treiber `AppleUSBHostiOSDevice` matched mit `idProductArray = (0x1290, 0x12A0, 0x12B0)`
- `SupportsIPhoneOS = Yes`
- `UsbAppleDeviceECID` in IOKit
- Lockdown-Session, Pairing, `AMDeviceSecureStartService` für klassische `com.apple.mobile.*`-Dienste
- Parallel: NCM → `remotectl` / CoreDevice (`ncm-1`, `<REDACTED_NAME>`)

**libirecovery** sucht Recovery-/DFU-PIDs (`0x1280`–`0x1283`, …) — **nicht** die `0x12Bx`-Familie. „Unable to connect“ bedeutet hier: **falscher Detektor für diese Tür**, nicht „kein Zugang“.

Öffentliche Quelle: [TheAppleWiki USB Product IDs](https://theapplewiki.com/wiki/USB_Product_IDs) listet `0x12B0` als **HomePod**.

---

## 2. Vier Schichten (strikt trennen)

| Schicht | Indikator | HomePod mini (gemessen) | Recovery/DFU |
|---------|-----------|-------------------------|--------------|
| **A — USB-Gerät** | `ioreg` `IOUSBHostDevice`, VID/PID | `0x05AC:0x12B0`, Product `HomePod`, HS, 1 Config | **nicht** `0x128x`; kein DFU-Interface |
| **B — NCM-Netz** | `en11`/`en12`, Link-Local, Bonjour IF 21/22 | aktiv; `remotectl` `InterfaceName=en12` | nicht separat belegt |
| **C — MobileDevice / RSD** | `usbmuxd`, Lockdown, `remotectl ncm-1`, CoreDevice | paired; Properties + Dienste sichtbar | `restored` SecureStart **FAIL** |
| **D — irecovery / USB-Recovery** | `irecovery -m/-q`, klassische Recovery-PIDs | **Unable to connect** | Zielpfad für frühere Bootstufe — **noch nicht erreicht** |

**Regel:** Schicht C kann voll funktionsfähig sein, während Schicht D leer bleibt. DFU-Suche nur über irecovery ist unvollständig.

---

## 3. Schicht A — USB-Gerätezustand

### 3.1 Gerätedeskriptor (IOKit, redigiert)

| Feld | Wert |
|------|------|
| Klasse | `IOUSBHostDevice` |
| Product | `HomePod` |
| VID:PID | `0x05AC:0x12B0` (4784) |
| bcdDevice | 1281 |
| bcdUSB | 2.10 (528) |
| Speed | High Speed (`USBSpeed=3`, `Device Speed=2`) |
| Configurations | 1 (`kUSBCurrentConfiguration=1`) |
| bDeviceClass/SubClass/Protocol | 0 / 0 / 0 |
| `SupportsIPhoneOS` | **Yes** |
| `UsbAppleDeviceECID` | vorhanden (IOKit) |
| `UsbDeviceSignature` | vorhanden (Apple-Struktur, Logs geschwärzt) |
| `IOServiceDEXTEntitlements` | `com.apple.developer.driverkit.transport.usb` |

Quelle: `logs/redacted/20260710_132053_ioreg_IOUSB_HomePod.txt`, Live `20260710_152724`.

### 3.2 Kernel-Match: AppleUSBHostiOSDevice

```
idVendor = 1452 (0x05AC)
idProductArray = (4752, 4768, 4784)  → 0x1290, 0x12A0, 0x12B0
idProductMask = 0xFFF0
IOProbeScore = 99000
CFBundleIdentifier = com.apple.driver.usb.AppleUSBHostiOSDevice
```

**Bedeutung:** macOS stuft `0x12B0` in dieselbe **iOS-Device-USB-Familie** wie `0x1290`/`0x12A0` ein — nicht als Massenspeicher, nicht als reines Audio-USB, nicht als irecovery-Recovery.

### 3.3 USB-Interfaces (Configuration 1)

| IF | Name | Class | Sub | Proto | Endpoints | macOS-Bindung |
|----|------|-------|-----|-------|-----------|---------------|
| 0 | Apple USB Multiplexor | 255 | 254 | 2 | 2 | **`usbmuxd`** (exclusive) |
| 1 | NCM Control | 2 | 13 | 0 | 1 | `AppleUSBNCMControl` |
| 2 | NCM Data | 10 | 0 | 1 | 2 | `AppleUSBNCMData` → **`en11`** |
| 3 | NCM Control | 2 | 13 | 0 | 0 | `AppleUSBNCMControl` |
| 4 | NCM Data | 10 | 0 | 1 | 2 | `AppleUSBNCMData` → **`en12`** |

Quelle: `docs/usb_interface_report.md`.

### 3.4 USB-Port / HPM (Mac-Seite)

Am Mac-USB-C-Port zusätzlich sichtbar (nicht am HomePod-Knoten):

- `AppleHPMInterfaceType10`, `IOPortTransportStateCC`, `AppleUVDM` (IECS Protocol)
- SOP-Metadaten: Vendor `0x05AC`, Product `HomePod`
- USB2 Transport „Ready“, 480 Mbps

---

## 4. Schicht B — NCM-Netzwerkzustand

| Interface | Rolle | IPv4 | IPv6 | Bonjour-IF |
|-----------|-------|------|------|------------|
| **en11** | NCM Data (IF2) | Link-Local `169.254.x.x` | link-local | dns-sd IF **21** |
| **en12** | NCM Data (IF4) | keine (typisch) | link-local | dns-sd IF **22** |

`remotectl` nutzt **`en12`** (`InterfaceName`, `InterfaceIndex=22`).

### Bonjour auf USB-NCM (<REDACTED_NAME> / AudioAccessory5,1)

Sicher HomePod (IF 21/22): `_companion-link`, `_hap`, `_sleep-proxy`, `_meshcop`, `_srpl-tls`, `_trel`, `_remoted` (`ncm`).

**Nicht** auf NCM-IFs: `_apple-mobdev2`, `_ssh`, `_nrd` (nur Wi‑Fi/localhost IF 11).

Quelle: `docs/homepod_usb_service_map.md`.

### Lokale Ports (`dump-local-ports`, Live)

| Dienst | Port (Beispiel-Lauf) |
|--------|----------------------|
| `com.apple.osanalytics.logTransfer` | dynamisch (z. B. 59566) |
| `com.apple.osanalytics.logRelay` | dynamisch (z. B. 59567) |

---

## 5. Schicht C — MobileDevice / Remote-Servicezustand

### 5.1 Prozesse (Host)

| Prozess | Rolle |
|---------|-------|
| **`usbmuxd`** | USB-Mux IF0 → Lockdown-TCP |
| **`AMPDeviceDiscoveryAgent`** | Geräteerkennung / AMP |
| **`audioaccessoryd`** | AudioAccessory-Ökosystem |
| **`remoted`** | Remote Services / RSD-Infrastruktur |
| **`MDRemoteServiceSupport`** (XPC) | MobileDevice Remote-Pfad |
| **`RemotePairingDataVaultHelper`** | Pairing-Daten (_usbmuxd) |

Finder, `devicectl`, eigene Tools hängen an MobileDevice.framework — nicht an irecovery.

### 5.2 CoreDevice / Lockdown (belegt)

| Pfad | Status |
|------|--------|
| `devicectl list` | `<REDACTED_NAME>` · `available (paired)` · `AudioAccessory5,1` |
| `AMDeviceConnect` + `StartSession` | RC 0 (`lockdown_getvalue_live`) |
| `AMDeviceCopyValue` | ProductType, ChipID, BoardId, … RC 0 |
| `remotectl show ncm-1` | volle RSD-Properties inkl. `HardwarePlatform=t8006`, `OSInstallEnvironment=false` |

### 5.3 RSD-Dienste auf `ncm-1` (`dumpstate`)

| Service | RemoteXPC (aus Inventory) |
|---------|---------------------------|
| `com.apple.mobile.lockdown.remote.untrusted` | false |
| `com.apple.internal.dt.coredevice.untrusted.tunnelservice` | true |
| `com.apple.mobile.insecure_notification_proxy.remote` | true |
| `com.apple.mobile.insecure_notification_proxy.shim.remote` | false |
| `com.apple.osanalytics.logTransfer` | true |
| `com.apple.osanalytics.logRelay` | (local + remote) |

### 5.4 SecureStart — zwei Welten

**UsbMux-Pfad (klassische Namen) — RC 0, Socket FD:**

| Service | Ergebnis |
|---------|----------|
| `com.apple.mobile.insecure_notification_proxy` | RC 0 |
| `com.apple.mobile.file_relay` | RC 0 (Protokoll: **keine Nutzdaten**, abgeschlossen) |
| `com.apple.mobile.heartbeat` | RC 0 |
| `com.apple.mobile.notification_proxy` | RC 0 |
| `com.apple.mobile.house_arrest` | RC 0 |
| `com.apple.mobile.mobile_image_mounter` | RC 0 |

**RSD-/Suffixed-Namen — `0xe8000003`:**

`restored`, `ldwatch`, `lockdown.remote.untrusted`, `logTransfer` (über SecureStart), …

Quelle: `docs/homepod_four_tracks.md`, `docs/file_relay_abgeschlossen.md`.

### 5.5 Bereits getestete Protokolle (vor weiteren Resets)

| Protokoll | Ergebnis | Dokument |
|-----------|----------|----------|
| Lockdown GetValue | **OK** | `homepod_lockdown_getvalue_live.md` |
| file_relay (Network, SystemConfiguration, CrashReporter) | Send OK, **0 Bytes / Reset** | `file_relay_abgeschlossen.md` |
| notification_proxy (SecureStart) | RC 0, weiteres Protokoll teils in anderen Docs | `homepod_notification_*` |
| remotectl echo / properties | teilweise OK | `homepod_remotectl_*` |
| irecovery | **N/A** in 0x12B0 | `first_device_report.md` |

---

## 6. Schicht D — Recovery / DFU (nicht erreicht)

| Prüfung | Ergebnis |
|---------|----------|
| `irecovery -m` / `-q` | `Unable to connect` |
| USB-PID-Wechsel (Hulk Interactive `20260710_150829`) | **keiner** — immer `0x12B0` bei Präsenz |
| `OSInstallEnvironment` | `false` |
| NCM bei verbundenem USB | bleibt an (außer bei Kabel-Trennung) |

`irecovery -a` kennt `AudioAccessory5,1` / CPID `0x8006` — Eintrag gilt für **Recovery-Modus**, nicht für den aktuellen USB-Zustand.

---

## 7. Beobachtete Übergänge von 0x12B0

### 7.1 Gemessen (Interactive Hulk `20260710_150829`, Single USB-C)

| Übergang | USB PID | NCM / remotectl | irecovery |
|----------|---------|-----------------|-----------|
| Kabel trennen | Gerät **absent** | `ncm=0` | unable |
| Kabel wieder | **`0x12B0`** `DEVICE_APPEAR` | `ncm=1`, `ncm-1` | unable |
| Power-Cycle / Touch-Reset-Sequenzen | **kein PID-Wechsel** | ggf. kurz absent → wieder `0x12B0` | unable |

**Einziger robuster USB-Übergang:** `present@0x12B0` ↔ `absent` (Strom+Daten weg).

### 7.2 Nicht gemessen (Hypothesen, unbelegt)

| Übergang | Status |
|----------|--------|
| `0x12B0` → `0x1280`–`0x1283` (iOS Recovery) | nicht beobachtet |
| `0x12B0` → anderer PID | nicht beobachtet |
| NCM weg bei weiterhin `0x12B0` | nicht beobachtet |
| `OSInstallEnvironment=true` | nicht beobachtet |

---

## 8. Strategie: frühere Bootstufe (ohne destruktive Aktionen)

**Nicht:** weitere blinde Factory-Reset-Matrizen, solange Schicht C unvollständig kartiert ist.

**Priorität (read-only / minimal-invasiv):**

1. **Mux-Pfad vertiefen** — `com.apple.mobile.mobile_image_mounter`, `heartbeat`, `notification_proxy`: Protokoll-Handshake nach OSS/libimobiledevice (kein Firmware-Upload).
2. **`restored` / `ldwatch`** — warum SecureStart FAIL? Alternative: RSD `tunnelservice` + `remotectl echo` (bereits teils dokumentiert), nicht irecovery.
3. **`logTransfer` / `logRelay`** — über `remotectl netcat`/signiertes Tool (bisher exit 69) oder Tunnel-Service; OSAnalytics ≠ Restore.
4. **Zustandskorrelation** — bei USB-Reconnect Timestamps für: IOKit `sessionID`, `BootSessionUUID` (RSD), NCM-Port-Wechsel; ändert sich BootSessionUUID ohne PID-Wechsel → Software-Reboot innerhalb 0x12B0.
5. **Erst wenn PID wechselt** — irecovery / USB-Sniffer / RP2350-Pfad (siehe `roadmap_rp2350_rammbock.md`).

**Explizit ausgeschlossen:** `AMDeviceEnterRecovery`, Restore-Klick, Firmware, usbliter8 „broken LLB“.

---

## 9. Werkzeuge & Logs

| Artefakt | Pfad |
|----------|------|
| Erstbericht USB | `docs/first_device_report.md` |
| Interface-Map | `docs/usb_interface_report.md` |
| NCM/Bonjour | `docs/homepod_ncm_report.md`, `docs/homepod_usb_service_map.md` |
| Lockdown/RSD | `docs/homepod_lockdown_inventory.md` |
| Service-Sweep | `docs/homepod_four_tracks.md` |
| **Read-only Mapper** | `tools/map_pid_12b0.sh` → `logs/pid12b0_map/<stamp>/` |
| Live-Probe | `logs/pid12b0_map/20260710_152724/` |

```bash
cd /Users/<USER>/Desktop/LunaPod_Export
chmod +x tools/map_pid_12b0.sh
./tools/map_pid_12b0.sh
```

---

## 10. Kurzfassung

| Frage | Antwort |
|-------|---------|
| Ist 0x12B0 „bedeutungslos“? | **Nein** — Apple-iOS-Device-USB mit ECID, Mux, NCM, Lockdown, CoreDevice |
| Sind wir „drinnen“? | **Ja** — Schicht C ist paired und dienstefähig |
| Ist das DFU? | **Nein** — irecovery-Pfad und Recovery-PIDs nicht aktiv |
| Was ist der nächste Hebel? | **Dienste/Protokolle auf Mux+NCM** kartieren, BootSession-/Session-Korrelation; nicht erneut die USB-Tür suchen |
| Was bringen Resets ohne Karten? | Höchstens `absent`↔`0x12B0` — **kein** neuer PID in bisherigen Läufen |
