# USB-Interface-Bericht — HomePod (VID 0x05AC / PID 0x12B0)

**Datum:** 2026-07-10 13:20:53 (UTC+2)  
**Projekt:** LunaPod_Export  
**Diagnoseart:** ausschließlich lesend  
**Zeitstempel der Logs:** `20260710_132053`

---

## 1. Gerät

| Feld | Wert |
|------|------|
| USB Product Name | HomePod |
| Hersteller | Apple Inc. |
| VID | `0x05AC` (1452) |
| PID | `0x12B0` (4784) |
| bcdDevice | 1281 (`0x0501`) |
| bcdUSB | 528 (`0x0210`) |
| locationID | 17825792 (`0x01100000`) |
| Quelle | `ioreg -p IOUSB -n HomePod -r -l -w 0` / `ioreg -p IOService` |

`system_profiler SPUSBDataType -detailLevel full` lieferte eine leere Ausgabe (0 Bytes).

---

## 2. Device Class / Subclass / Protocol

| Feld | Wert |
|------|------|
| bDeviceClass | 0 |
| bDeviceSubClass | 0 |
| bDeviceProtocol | 0 |
| bMaxPacketSize0 | 64 |

---

## 3. Configuration Descriptors

| Feld | Wert |
|------|------|
| bNumConfigurations | 1 |
| kUSBCurrentConfiguration | 1 |
| bConfigurationValue (Interfaces) | 1 |
| bmAttributes (Configuration) | nicht ermittelt |
| bMaxPower | nicht ermittelt |
| vollständiger Configuration Descriptor (Rohbytes) | nicht ermittelt |

In den erfassten `ioreg`-Ausgaben sind keine vollständigen Configuration-Descriptor-Rohdaten enthalten.

---

## 4. Interfaces

Alle Interfaces gehören zu Configuration `1`.

### Interface 0 — Apple USB Multiplexor

| Feld | Wert |
|------|------|
| Interface Number | 0 |
| kUSBString | Apple USB Multiplexor |
| bAlternateSetting | 0 |
| bInterfaceClass | 255 |
| bInterfaceSubClass | 254 |
| bInterfaceProtocol | 2 |
| bNumEndpoints | 2 |
| UsbExclusiveOwner | `pid 141, usbmuxd` |
| UserClient | `usbmuxd` (`AppleUSBHostInterfaceUserClient`, `IOUserClientCreator = pid 141, usbmuxd`) |

### Interface 1 — NCM Control

| Feld | Wert |
|------|------|
| Interface Number | 1 |
| kUSBString | NCM Control |
| bAlternateSetting | 0 |
| bInterfaceClass | 2 |
| bInterfaceSubClass | 13 |
| bInterfaceProtocol | 0 |
| bNumEndpoints | 1 |
| UsbExclusiveOwner | `AppleUSBNCMControl` |
| gebundener Treiber | `AppleUSBNCMControl` (`com.apple.driver.usb.cdc.ncm`) |

### Interface 2 — NCM Data

| Feld | Wert |
|------|------|
| Interface Number | 2 |
| kUSBString | NCM Data |
| bAlternateSetting | 1 |
| bInterfaceClass | 10 |
| bInterfaceSubClass | 0 |
| bInterfaceProtocol | 1 |
| bNumEndpoints | 2 |
| UsbExclusiveOwner | `AppleUSBNCMData` |
| gebundener Treiber | `AppleUSBNCMData` (`com.apple.driver.usb.cdc.ncm`) |
| Netzwerk-Interface | `en11` (`IOEthernetInterface`) |

### Interface 3 — NCM Control

| Feld | Wert |
|------|------|
| Interface Number | 3 |
| kUSBString | NCM Control |
| bAlternateSetting | 0 |
| bInterfaceClass | 2 |
| bInterfaceSubClass | 13 |
| bInterfaceProtocol | 0 |
| bNumEndpoints | 0 |
| UsbExclusiveOwner | `AppleUSBNCMControl` |
| gebundener Treiber | `AppleUSBNCMControl` (`com.apple.driver.usb.cdc.ncm`) |

### Interface 4 — NCM Data

| Feld | Wert |
|------|------|
| Interface Number | 4 |
| kUSBString | NCM Data |
| bAlternateSetting | 1 |
| bInterfaceClass | 10 |
| bInterfaceSubClass | 0 |
| bInterfaceProtocol | 1 |
| bNumEndpoints | 2 |
| UsbExclusiveOwner | `AppleUSBNCMData` |
| gebundener Treiber | `AppleUSBNCMData` (`com.apple.driver.usb.cdc.ncm`) |
| Netzwerk-Interface | `en12` (`IOEthernetInterface`) |

Weitere Interface Numbers: nicht ermittelt.

---

## 5. Endpoints

Unter dem HomePod-Knoten (`IOUSBHostDevice`) wurden keine `IOUSBHostPipe`-Objekte und keine Felder `bEndpointAddress`, `bmAttributes`, `wMaxPacketSize` oder `bInterval` gefunden.

| Feld | Wert |
|------|------|
| Endpoint-Adressen | nicht ermittelt |
| Endpoint-Typen | nicht ermittelt |
| MaxPacketSize (pro Endpoint) | nicht ermittelt |
| bInterval | nicht ermittelt |

Bekannt ist nur die Endpoint-Anzahl pro Interface (`bNumEndpoints`) sowie `bMaxPacketSize0 = 64` auf Geräteebene.

| Interface | bNumEndpoints |
|-----------|---------------|
| 0 | 2 |
| 1 | 1 |
| 2 | 2 |
| 3 | 0 |
| 4 | 2 |

---

## 6. Gebundene macOS-Treiber / Dienste

Erfasst unter dem HomePod-USB-Gerät (`HomePod@01100000`):

| Ebene | Klasse / Dienst | Bundle / Prozess |
|-------|-----------------|------------------|
| Gerät | `AppleUSBHostiOSDevice` | `com.apple.driver.usb.AppleUSBHostiOSDevice` |
| Interface 0 | UserClient `usbmuxd` | Prozess `usbmuxd` (pid 141) |
| Interface 1 | `AppleUSBNCMControl` | `com.apple.driver.usb.cdc.ncm` |
| Interface 2 | `AppleUSBNCMData` | `com.apple.driver.usb.cdc.ncm` |
| Interface 2 / Netz | `IONetworkStack` / UserClient | `com.apple.iokit.IONetworkingFamily`; `configd` (pid 108) |
| Interface 3 | `AppleUSBNCMControl` | `com.apple.driver.usb.cdc.ncm` |
| Interface 4 | `AppleUSBNCMData` | `com.apple.driver.usb.cdc.ncm` |
| Interface 4 / Netz | `IONetworkStack` / UserClient | `com.apple.iokit.IONetworkingFamily`; `configd` (pid 108) |

Zusätzlich am Gerät / an Interfaces gesetzt:

| Feld | Wert |
|------|------|
| IOServiceDEXTEntitlements | `com.apple.developer.driverkit.transport.usb` |
| IOCFPlugInTypes (Gerät) | `IOUSBHostFamily.kext/.../IOUSBLib.bundle` |

### Suche nach MobileDevice / AMPDevice / AudioAccessory

| Suchbegriff | Unter HomePod-USB-Knoten | In erweiterter IOService-Suche |
|-------------|--------------------------|--------------------------------|
| MobileDevice | nicht ermittelt | nicht ermittelt |
| AMPDevice | nicht ermittelt | nicht ermittelt |
| AudioAccessory | nicht ermittelt | nicht ermittelt |
| audioaccessoryd | nicht ermittelt | `IOUserClientCreator = pid 491, audioaccessoryd` an anderen IOService-Knoten (nicht unter `HomePod@01100000`) |

---

## 7. Fehlende Werte

| Wert | Status |
|------|--------|
| Configuration Descriptor (Rohbytes) | nicht ermittelt |
| Configuration bmAttributes | nicht ermittelt |
| Configuration bMaxPower | nicht ermittelt |
| Endpoint-Adressen | nicht ermittelt |
| Endpoint-Typen | nicht ermittelt |
| Endpoint MaxPacketSize | nicht ermittelt |
| Endpoint bInterval | nicht ermittelt |
| `IOUSBHostPipe`-Objekte | nicht ermittelt |
| `system_profiler` USB-Daten | nicht ermittelt (leere Ausgabe) |
| MobileDevice unter HomePod | nicht ermittelt |
| AMPDevice unter HomePod | nicht ermittelt |
| DriverKit-DEXT aktiv an HomePod gebunden | nicht ermittelt (nur Entitlement-String vorhanden) |

---

## 8. Ausgeführte Befehle

```bash
ioreg -p IOUSB -n HomePod -r -l -w 0
ioreg -p IOService -l -w 0 | grep -i -B 20 -A 120 -E "HomePod|12B0|4784"
system_profiler SPUSBDataType -detailLevel full
ioreg -p IOService -l -w 0 | grep -i -B 20 -A 80 -E "MobileDevice|AMPDevice|HomePod|AudioAccessory"
```

---

## 9. Logs

| Befehl | Geschwärzte Kopie |
|--------|-------------------|
| `ioreg -p IOUSB -n HomePod -r -l -w 0` | `logs/redacted/20260710_132053_ioreg_IOUSB_HomePod.txt` |
| `ioreg ... HomePod\|12B0\|4784` | `logs/redacted/20260710_132053_ioreg_IOService_HomePod_PID.txt` |
| `system_profiler SPUSBDataType -detailLevel full` | `logs/redacted/20260710_132053_system_profiler_SPUSBDataType_full.txt` |
| `ioreg ... MobileDevice\|AMPDevice\|HomePod\|AudioAccessory` | `logs/redacted/20260710_132053_ioreg_IOService_drivers.txt` |

Rohdaten: `logs/raw/`. ECID, Seriennummern, UsbDeviceSignature und MAC-Adressen in `logs/redacted/` geschwärzt.
