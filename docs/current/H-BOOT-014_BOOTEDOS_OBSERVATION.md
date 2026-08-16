# H-BOOT-014 — BootedOS Observation Session (nur Beobachtung)

**Status:** OBSERVATION ONLY  
**Messzeit:** 2026-07-22 ~18:00–18:02 CEST  
**Evidence-Run:** `evidence/runs/20260722_180049_hboot014_bootedos_obs/`  
**Policy:** Keine Recovery · kein Restore · kein DFU · keine Schreib-/Experiment-Aktionen  
**Labels:** **BELEGT** · **WAHRSCHEINLICH** · **HYPOTHESE** · **FEHLEND** (Tool lieferte nichts)

Verwandt: `docs/H-BOOT-004_USB_STATE_REFERENCE.md` · `docs/H-BOOT-005_STATE_VERIFY.md` · `docs/LUNA-HW-008_USB_C_CAPABILITY.md`

---

## 1. Zusammenfassung

| Frage | Antwort | Label |
|-------|---------|--------|
| Aktueller Gerätezustand | **BootedOS** (Darwin/audioOS) | **BELEGT** |
| USB `idProduct` | **`0x12B0`** (4784) · Product „HomePod“ | **BELEGT** |
| Recovery `0x1281` / RestoreOS `0x12AC` / DFU `0x1227` | **nicht** aktiv | **BELEGT** |
| `irecovery -q` | Unable to connect (exit 255) | **BELEGT** (erwartet für BootedOS) |
| usbmux / Lockdown (`ideviceinfo`) | Gerät gelistet; Werte lesbar | **BELEGT** |
| CoreDevice | `available (paired)` · `bootState: booted` · wired · später Tunnel `connected` nach `device info` | **BELEGT** |
| DDI | Mount fehlgeschlagen · `ddiServicesAvailable: false` | **BELEGT** |
| USB-Composite | IF0 Mux + 2× NCM (Control/Data) → `en12`/`en13` | **BELEGT** |
| `system_profiler SPUSBDataType` | leerer Output / XML `_items: []` | **FEHLEND** (Tool-Negativ dieses Hosts) |

**Verdict:** Der HomePod mini befindet sich im kanonischen BootedOS-Zustand gemäß H-BOOT-004. Diese Session liefert die bisher detaillierteste **Host-seitige** Charakterisierung (Interfaces, Owner, CoreDevice, Lockdown-Felder) ohne Zustandsänderung am Gerät.

---

## 2. Rohdaten — Inventory

Alle Artefakte unter:

`evidence/runs/20260722_180049_hboot014_bootedos_obs/`

| Datei | Inhalt | Ergebnis |
|-------|--------|----------|
| `system_profiler_SPUSBDataType.txt` | Text-Dump | **0 Bytes** |
| `system_profiler_SPUSBDataType.xml` | XML | `_items` **leer** (679 Bytes Wrapper) |
| `system_profiler_retry.txt` | Retry | **0 Bytes** |
| `ioreg_IOUSB_full.txt` | kompletter IOUSB-Tree `-l` | **BELEGT** (~95 KB) |
| `ioreg_IOUSB_tree.txt` | Tree ohne `-l` | **BELEGT** |
| `ioreg_HomePod_named.txt` | `ioreg -r -n HomePod -l` | **BELEGT** (primäre USB-Quelle) |
| `ioreg_IOUSBHostDevice.txt` | HostDevice-Match | **BELEGT** |
| `usb_device_descriptor_summary.json` | geparste Device-Felder | **BELEGT** |
| `usb_interfaces_from_named.json` | geparste Interfaces | **BELEGT** (IF0–3; IF4 siehe §4 aus Rohtext) |
| `endpoint_search.txt` | Suche `bEndpointAddress` / Pipe | **keine** Endpoint-Descriptor-Felder |
| `devicectl_list_devices.txt` | verbose list | **BELEGT** |
| `devicectl_list_devices.json` | JSON | **BELEGT** |
| `devicectl_device_info_details.txt` | details (DDI-Warnung) | **BELEGT** |
| `remotectl_list.txt` | RSD/NCM Einträge | **BELEGT** |
| `idevice_id.txt` | UDID | **BELEGT** |
| `ideviceinfo.txt` / `.xml` | Lockdown GetValue | **BELEGT** |
| `usbmux_list.txt` | usbmuxd ListDevices | **BELEGT** |
| `irecovery_q.txt` | Recovery-Protokoll | Unable to connect |
| `ifconfig_all.txt` / `ifconfig_homepod_hits.txt` | BSD `en12`/`en13` | **BELEGT** |
| `lockdown_get_value_safe.txt` | pymobiledevice3 async | **FEHLEND** (API-Fehler; siehe §6) |
| `MANIFEST.txt` | Dateiliste | — |

---

## 3. USB Device- / Configuration-Descriptor (Host-Registry)

Quelle: `ioreg_HomePod_named.txt` (Zeilen 1–36) · Summary JSON.

| Feld | Wert | Hex / Deutung | Label |
|------|------|----------------|--------|
| USB Vendor Name | Apple Inc. | — | **BELEGT** |
| idVendor | 1452 | **`0x05AC`** | **BELEGT** |
| USB Product Name | HomePod | — | **BELEGT** |
| idProduct | 4784 | **`0x12B0`** BootedOS | **BELEGT** |
| USB Serial Number | `<REDACTED_DEVICE_ID>` | = UDID ohne Bindestriche | **BELEGT** |
| bcdDevice | 1281 | `0x0501` | **BELEGT** |
| bcdUSB | 528 | `0x0210` (USB 2.10 laut bcd) | **BELEGT** |
| USBSpeed | 3 | Host-Enum (High-Speed-Klasse) | **BELEGT** Wert; Mapping-Tabelle Host-intern **WAHRSCHEINLICH** |
| Device Speed | 2 | Host-Enum | **BELEGT** Wert |
| bDeviceClass / Sub / Proto | 0 / 0 / 0 | Composite (Interfaces definieren Klassen) | **BELEGT** |
| bMaxPacketSize0 | 64 | EP0 | **BELEGT** |
| bNumConfigurations | 1 | — | **BELEGT** |
| kUSBCurrentConfiguration | 1 | aktive Config | **BELEGT** |
| locationID | 17825792 | `0x01100000` | **BELEGT** |
| UsbPowerSinkAllocation | **500** | mA am Mac-Host | **BELEGT** |
| UsbAppleDeviceECID | <REDACTED_DEVICE_ID> | = `<REDACTED_DEVICE_ID>` | **BELEGT** |
| SupportsIPhoneOS | Yes | Personality-Flag | **BELEGT** |
| USBPortType | 5 | Host-Enum | **BELEGT** Wert; Semantik **?** |

### Personality `AppleUSBHostiOSDevice`

`idProductArray = (4752, 4768, 4784)` = **`0x1290`, `0x12A0`, `0x12B0`**  
(`ioreg_HomePod_named.txt` Zeilen 38–52)

Stimmt mit `LUNA-HW-008` überein. **BELEGT**

### Roh-Descriptor-Bytes

`UsbDeviceSignature` vorhanden (`ioreg_HomePod_named.txt:24`) — Host-Cache eines Device-Signature-Blobs.  
**Keine** vollständige Roh-`wTotalLength`-Configuration-Descriptor-Hexdump-Ausgabe über `system_profiler` (leer) und keine `bEndpointAddress`-Felder in ioreg.  
→ Product/Vendor/Config-**Felder** aus Registry: **BELEGT**; klassische Endpoint-Descriptor-Tabelle: **FEHLEND** in diesem Capture.

---

## 4. USB-Interfaces

Quelle: `ioreg_HomePod_named.txt` Zeilen 54–404.

| IF# | String | Class / Sub / Proto | Alt | bNumEndpoints | Owner | BSD / Kind | Label |
|-----|--------|---------------------|-----|---------------|-------|------------|--------|
| **0** | Apple USB Multiplexor | **255 / 254 / 2** | 0 | 2 | `pid 141, usbmuxd` | usbmux / Lockdown | **BELEGT** |
| **1** | NCM Control | **2 / 13 / 0** (CDC NCM) | 0 | 1 | `AppleUSBNCMControl` | NCM #1 Control | **BELEGT** |
| **2** | NCM Data | **10 / 0 / 1** (CDC Data) | **1** | 2 | `AppleUSBNCMData` | → **`en13`** | **BELEGT** |
| **3** | NCM Control | **2 / 13 / 0** | 0 | **0** | `AppleUSBNCMControl` | NCM #2 Control | **BELEGT** |
| **4** | NCM Data | **10 / 0 / 1** | **1** | 2 | `AppleUSBNCMData` | → **`en12`** | **BELEGT** |

**Hinweis:** JSON-Parser erfasste IF4 nicht vollständig (Indent-Regex); Werte IF4 aus Rohtext Zeilen 285–308. **BELEGT**

### Netzwerk (NCM)

| BSD | ether (ioreg/ifconfig) | Zustand | Label |
|-----|------------------------|---------|--------|
| `en13` | `<MAC_ADDRESS>` | UP, RUNNING, inet6 link-local | **BELEGT** |
| `en12` | `<MAC_ADDRESS>` | UP, RUNNING, inet6 link-local | **BELEGT** |

`remotectl list`: Einträge `coredevice-1` und `ncm-1` für `AudioAccessory5,1` / `26.5 (23L471)`. **BELEGT**

### Endpoint-Informationen

| Quelle | Ergebnis |
|--------|----------|
| ioreg `bNumEndpoints` je Interface | **BELEGT** (siehe Tabelle) |
| ioreg `bEndpointAddress` / `bmAttributes` / `wMaxPacketSize` | **FEHLEND** — keine Treffer in HomePod-Subtree |
| system_profiler Endpoint-Detail | **FEHLEND** — Tool leer |

Keine Umgehungsversuche (Policy). Endpoint-Detail bleibt offen für spätere **read-only** LibUSB-Descriptor-Dumps (separater Auftrag).

---

## 5. Welche Dienste erkennt macOS?

| Schicht | Dienst / Prozess | Beobachtung | Label |
|---------|------------------|-------------|--------|
| USB IF0 | **usbmuxd** (pid 141) | Exclusive Owner Multiplexor | **BELEGT** |
| USB NCM | **AppleUSBNCMControl** / **AppleUSBNCMData** | Dual-NCM | **BELEGT** |
| BSD | **configd** | `IONetworkStackUserClient` Creator | **BELEGT** |
| Mux-Protokoll | **Lockdown** via `ideviceinfo` | GetValue erfolgreich | **BELEGT** |
| CoreDevice | **devicectl** | `available (paired)`, Capabilities Connect/Service Hub/… | **BELEGT** |
| RSD | **remotectl** | `coredevice-1`, `ncm-1` | **BELEGT** |
| Recovery-Stack | **irecovery** | keine Verbindung | **BELEGT** Negativ |
| Developer Disk | DDI Mount | Fehlermeldung; Services nicht verfügbar | **BELEGT** |

CoreDevice Capabilities (nach `device info details`, Auszug):  
Acquire Usage Assertion, Connect/Disconnect, Create Service Connection/Socket, Enable DDI Services, Get Lock State, Service Hub Profile, Unpair, …  
(`devicectl_device_info_details.txt`)

**Nebenwirkung der Observation:** Beim Abruf von `devicectl device info details` wechselte `tunnelState` von `disconnected` (list) zu **`connected`** mit `tunnelIPAddress: fd4a:d6db:bc6c::1`. Das ist Host-Tunnel-Aufbau zum Lesen — **kein** Recovery/Restore/DFU. Dennoch dokumentiert als **BELEGT** Side-Effect.

---

## 6. MobileDevice- / Lockdown-Informationen

### usbmux

`usbmux_list.txt`:

| Feld | Wert | Label |
|------|------|--------|
| ProductID | 4784 (`0x12B0`) | **BELEGT** |
| SerialNumber | `<REDACTED_DEVICE_ID>` | **BELEGT** |
| ConnectionType | USB | **BELEGT** |
| ConnectionSpeed | 480000000 (High Speed) | **BELEGT** |
| LocationID | 17825792 | **BELEGT** |

### idevice_id / ideviceinfo (Lockdown GetValue)

`idevice_id.txt`: `<REDACTED_DEVICE_ID>` **BELEGT**

Ausgewählte Felder (`ideviceinfo.txt`) — **nur Beobachtung**:

| Key | Wert | Label |
|-----|------|--------|
| ProductType | AudioAccessory5,1 | **BELEGT** |
| DeviceClass | AudioAccessory | **BELEGT** |
| HardwareModel | B520AP | **BELEGT** |
| HardwarePlatform | t8006 | **BELEGT** |
| ProductVersion / HumanReadable | 26.5 | **BELEGT** |
| BuildVersion | 23L471 | **BELEGT** |
| ProductName | Apple TVOS | **BELEGT** (Plattform-String) |
| FirmwareVersion | iBoot-13822.120.5 | **BELEGT** |
| CPUArchitecture | arm64e | **BELEGT** |
| ChipID | 32774 (= `0x8006`) | **BELEGT** |
| BoardId | 34 (= BDID `0x22`) | **BELEGT** |
| SerialNumber | <REDACTED_DEVICE_ID> | **BELEGT** |
| UniqueDeviceID | <REDACTED_DEVICE_ID> | **BELEGT** |
| HostAttached | true | **BELEGT** |
| TrustedHostAttached | true | **BELEGT** |
| ActivationState | Unactivated | **BELEGT** |
| BrickState | true | **BELEGT** (Wert); Semantik für HomePod **?** |
| PasswordProtected | false | **BELEGT** |
| TelephonyCapability | false | **BELEGT** |
| SupportedDeviceFamilies | 5 | **BELEGT** |
| ModelNumber | MY5G2 | **BELEGT** |
| EthernetAddress / WiFiAddress / BluetoothAddress | vorhanden in Dump | **BELEGT** (Rohdatei) |

### pymobiledevice3 Lockdown

`lockdown_get_value_safe.txt`: Fehler `coroutine object has no attribute 'udid'` / never awaited.  
→ Tooling-Negativ dieses Versuchs (**FEHLEND**); funktionales Lockdown bereits über `ideviceinfo` **BELEGT**. Keine Umgehung versucht.

---

## 7. CoreDevice

Aus `devicectl_list_devices.txt` / `device info details`:

| Feld | Wert | Label |
|------|------|--------|
| Name | HomePod | **BELEGT** |
| Identifier | <UUID> | **BELEGT** |
| marketingName | HomePod mini | **BELEGT** |
| productType | AudioAccessory5,1 | **BELEGT** |
| hardwareModel | B520AP | **BELEGT** |
| platform (CoreDevice) | **tvOS** | **BELEGT** |
| deviceType | homePod | **BELEGT** |
| osVersionNumber | 26.5 | **BELEGT** |
| osBuildUpdate | 23L471 | **BELEGT** |
| bootState | **booted** | **BELEGT** |
| pairingState | paired | **BELEGT** |
| transportType | wired | **BELEGT** |
| cpuType | arm64e | **BELEGT** |
| isProductionFused | true | **BELEGT** |
| ddiServicesAvailable | **false** | **BELEGT** |
| developerModeStatus | enabled | **BELEGT** |
| DDI mount | „could not be mounted“ | **BELEGT** |

Zusätzlich in Liste: iPhone 16 Pro (`unavailable`) — Host-Inventar, nicht Gegenstand dieser Session.

---

## 8. Unterschiede zu H-BOOT-004 / H-BOOT-005

### Gegen H-BOOT-004 (BootedOS-Referenz)

| Merkmal | H-BOOT-004 Phase 1 | H-BOOT-014 (jetzt) | Diff |
|---------|-------------------|--------------------|------|
| PID | `0x12B0` | `0x12B0` | gleich **BELEGT** |
| Product | HomePod | HomePod | gleich |
| usbmux | ≥1 | 1 Gerät | gleich |
| Lockdown | ja | ja (`ideviceinfo`) | gleich |
| CoreDevice | connected, oft no DDI | available/paired; DDI fail; Tunnel nach info | konsistent; **detaillierter** |
| OS/Build | 26.5 / 23L471 | 26.5 / 23L471 | gleich |
| Interface-Detail | in 004 nur Begleitmatrix | **5 Interfaces + Owner + en12/13** | **neu vertieft** |
| Power Sink | (früher oft 500) | **500 mA** | bestätigt |
| FirmwareVersion (iBoot string) | nicht in 004-Kernmatrix | `iBoot-13822.120.5` | **neu in dieser Obs** |

### Gegen H-BOOT-005 (damals Recovery)

| Dimension | H-BOOT-005 Recovery | H-BOOT-014 BootedOS |
|-----------|---------------------|---------------------|
| PID | **`0x1281`** | **`0x12B0`** |
| USB Product | Apple Mobile Device (Recovery Mode) | HomePod |
| Interfaces | 2 (0xFE/1/2 + 0xFF/255/81) | **5** (Mux + 2×NCM) |
| Serial-String | CPID/BDID/CPFM/IBFL-Form | UDID-Form `00008006…` |
| irecovery | MODE: Recovery | **Unable to connect** |
| usbmux | `[]` | **1 Attached** |
| Lockdown | not connected | **GetValue OK** |
| CoreDevice | unavailable | **available (paired), bootState booted** |
| NCM en12/en13 | nicht | **aktiv** |

→ Klare Zustandstrennung bestätigt. **BELEGT**

---

## 9. Was fehlt noch? (ohne Umgehung)

| Information | Status | Kommentar |
|-------------|--------|-----------|
| `system_profiler SPUSBDataType` Inhalt | **FEHLEND** | XML `_items: []`; Ursache Host/Tooling **?** |
| Roh-Endpoint-Descriptoren (Adresse/Attr/MPS) | **FEHLEND** | nicht in ioreg exportiert |
| Vollständige Configuration-Descriptor Hex | **FEHLEND** | nur Registry-Felder + Signature-Blob |
| Lockdown Service-Liste (alle Domains) | teilweise | Top-Level Keys in `ideviceinfo`; keine separate Service-Probe |
| pymobiledevice3 async Lockdown | **FEHLEND** | Tooling-Fehler |
| DDI / Developer Services | nicht verfügbar | erwartet für AudioAccessory 26.5 |
| Finder-UI-Screenshot | nicht erfasst | optional Operator |
| LED-Zustand | nicht als Beweis genutzt | Policy/Subjektivität |
| RP2350/HRT Parallel-Capture | nicht Teil dieser Session | — |

---

## 10. Offene Fragen

1. Warum liefert `system_profiler SPUSBDataType` auf diesem Mac leere `_items`, während `ioreg` den HomePod vollständig zeigt?  
2. Warum meldet Lockdown `BrickState: true` bei normalem BootedOS-Betrieb?  
3. Warum reportet NCM Control IF3 `bNumEndpoints = 0`, IF1 dagegen `1`?  
4. Welche der Dual-NCM-Links (`en12` vs `en13`) trägt den CoreDevice-Tunnel (`fd4a:…`)?  
5. Lassen sich Endpoint-Descriptors read-only ohne Zustandswchsel (z. B. LibUSB get_descriptor) später ergänzen?  
6. Ändert allein `devicectl device info` den Tunnelzustand dauerhaft, oder nur für die Query-Dauer?

---

## 11. Neue Hypothesen (klar als Hypothese)

| ID | Hypothese | Status |
|----|-----------|--------|
| H-014-1 | `system_profiler` USB-Leere ist ein **Host-/Sandbox-/Permission-Artefakt**, kein Geräteproblem. | **HYPOTHESE** |
| H-014-2 | `BrickState: true` ist bei AudioAccessory ein **Lockdown-Default/Flag ohne „gebrickt“-Semantik** im Consumer-Sinn. | **HYPOTHESE** |
| H-014-3 | IF3 mit `bNumEndpoints=0` ist ein **CDC-NCM-Control ohne Interrupt-EP** (oder Host zeigt AltSetting 0 vor Claim anders). | **HYPOTHESE** |
| H-014-4 | CoreDevice-Tunnel hängt typischerweise an **einem** der beiden NCM-Interfaces; das andere dient RSD/Backup/Isolation. | **HYPOTHESE** |
| H-014-5 | `ProductName: Apple TVOS` + CoreDevice `platform: tvOS` spiegelt **Shared-Tree audioOS/tvOS**, nicht „das Gerät ist ein Apple TV“. | **HYPOTHESE** (stark gestützt durch bestehende Identity-Docs; hier als Hypothese belassen) |

---

## 12. Policy-Compliance dieser Session

| Aktion | Durchgeführt? |
|--------|----------------|
| Recovery auslösen | **Nein** |
| Restore / Finder Update | **Nein** |
| DFU / PutIntoDFU | **Nein** |
| Pair/Unpair ändern | **Nein** |
| DDI mount erzwingen (Write) | **Nein** (nur Fehler beobachtet) |
| Write Lockdown SetValue | **Nein** |
| Observation Reads (ioreg, usbmux list, ideviceinfo GetValue, devicectl list/info) | **Ja** |

---

## 13. Kurzfazit für HRT / Weiterarbeit

BootedOS-Baseline für Observation ist **stabil und reichhaltig**:

- PID **`0x12B0`**, Composite **Mux + Dual-NCM**, Power Sink **500 mA**, Build **23L471**.  
- Host-Dienste: **usbmuxd**, **NCM-Treiber**, **CoreDevice/RSD**, **Lockdown**.  
- Abgrenzung zu Recovery (H-BOOT-005) ist vollständig bestätigt.  

Nächster Observation-Schritt (optional, eigener Auftrag): read-only LibUSB-Descriptor-Dump für Endpoints — **ohne** State-Change — oder HRT PIO-USB Parallelbeobachtung desselben Zustands.

---

*Ende H-BOOT-014 · Evidence `20260722_180049_hboot014_bootedos_obs`*
