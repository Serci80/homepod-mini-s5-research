# Finder-Doppelanzeige HomePod mini — technischer Bericht

**Datum:** 2026-07-18  
**Gerät:** AudioAccessory5,1 · UDID `<REDACTED_DEVICE_ID>` · USB `0x05AC:0x12B0`  
**Evidence-Run:** `evidence/runs/20260718_122231_finder_double_homepod/`  
**Labels:** **BELEGT** · **WAHRSCHEINLICH** · **HYPOTHESE**

---

## 0. Kurzfazit

| Aussage | Label |
|---------|--------|
| Auf USB-Ebene existiert **ein** `IOUSBHostDevice` (`0x12B0`) | **BELEGT** |
| `usbmux list` und `devicectl list devices` zeigen je **einen** HomePod | **BELEGT** |
| Finder-UI kann denselben Pod über **AMPDevices** als USB- **und** Netzwerk-/Wi‑Fi-Gerät führen | **WAHRSCHEINLICH** (starke Host-Strings + bekannte iOS-Geräte-Architektur; Live-UI-Differenzierung hier nicht mit Screenshot belegt) |
| Doppelanzeige = zweites physisches USB-Gerät / zweiter Boot-Zustand / DFU | **HYPOTHESE verworfen** gegenüber USB/Mux-Daten — **kein** Beleg |
| Relevanz für SecureROM-/DFU-Forschung | **WAHRSCHEINLICH gering** (UI-/Discovery-Aggregation, kein zweiter USB-PID) |

**Wahrscheinlichste Ursache:** Finder-Sidebar speist sich aus **AMPDevices** (`AMPDevicesAgent` + `AMPDeviceDiscoveryAgent` + `com.apple.amp.devicesui`). Dieselbe Identity kann gleichzeitig als **USB/Mux-Gerät** und als **Wi‑Fi-/Netzwerk-Gerät** (`wifiDeviceRef` / `MatchConnectionTypeNetwork`) erscheinen, während der Pod per WLAN erreichbar bleibt.

---

## 1. Welche Komponenten erzeugen HomePod-Einträge im Finder?

| Komponente | Rolle | Label |
|------------|-------|-------|
| **Finder** | UI/Sidebar; hostet XPC `com.apple.amp.devicesui` | **BELEGT** (Prozessliste dieses Runs) |
| **AMPDevicesAgent** | Sync/Update/Restore-SM; Sidebar-Geräteverwaltung; Wi‑Fi-Sync-Flags | **BELEGT** (LaunchAgent + Strings + Live-Prozess) |
| **AMPDeviceDiscoveryAgent** | Discovery Attach/Detach; `kAMDeviceAttached`; Wi‑Fi-Device-Refs | **BELEGT** (Strings + LunaPod Restore-Trace) |
| **com.apple.amp.devicesui.xpc** | Geräte-UI im Finder | **BELEGT** (Prozessliste) |
| **usbmuxd** | USB-Mux-Transport; liefert **eine** Mux-Identität | **BELEGT** |
| **MobileDevice.framework** | Lockdown/Restorable-APIs unter AMP | **BELEGT** |
| **CoreDeviceService / remotepairingd** | Entwickler-/Tunnel-Identität (`devicectl`); **eine** Zeile HomePod | **BELEGT** — parallel zu AMP, nicht zwingend Sidebar-Quelle |
| **MobileDeviceUpdater** | Host-Support bei Attach | **BELEGT** (Prozess + Trace „BootedOS mode device connected“) |

Öffentliche Doku (AMPDevicesAgent / DiscoveryAgent seit Catalina für Finder-iOS-Geräte): **WAHRSCHEINLICH** auf HomePod übertragbar (Framework enthält explizit `HomePod` / `AudioAccessory`).

---

## 2. Kann derselbe HomePod über mehrere Dienste dargestellt werden?

| Ebene | Anzahl | Label |
|-------|--------|-------|
| USB `IOUSBHostDevice` | 1 | **BELEGT** |
| usbmux | 1 Identifier | **BELEGT** |
| CoreDevice | 1 (`BE5777EF-…`, connected no DDI) | **BELEGT** |
| WLAN + Companion-Link „<DEVICE_NAME>“ | erreichbar parallel zu USB (Ping `<PRIVATE_IP>`, mDNS if 11/21/22) | **BELEGT** |
| AMP intern: USB-Ref **und** `wifiDeviceRef` | Architektur in Binary-Strings | **BELEGT** (Strings); dass Finder daraus **zwei Sidebar-Zeilen** macht | **WAHRSCHEINLICH** |

**BELEGT**-Strings in `AMPDeviceDiscoveryAgent` / `AMPDevicesAgent` u. a.:

- `wifiDeviceRef`, `isWiFiDevice`, `hasSeenWiFiDevice`
- `MatchConnectionTypeNetwork`, `SupportsWiFiSyncing`, `syncOverWifi`
- `podRef->wifiDeviceRef`, `JRCFEqual(podRef->wifiDeviceRef, deviceRef)`
- `ignoring kAMDeviceAttached action; WiFi syncing not enabled`
- `AudioAccessory`, `HomePod`, `HomePodUpdater`

---

## 3. Bekannte Fälle doppelter Darstellung?

| Fall | Bezug | Label |
|------|-------|-------|
| iPhone/iPad: USB **und** „Show this … when on Wi-Fi“ → Sidebar bleibt/netzwerkseitig sichtbar | AMPDevices-Design (George Garside u. a.) | **BELEGT** für iOS-Geräte allgemein |
| Dieselbe Mechanik für HomePod | Framework-Strings `HomePod`/`AudioAccessory` + Wi‑Fi-Ref-Modell | **WAHRSCHEINLICH** |
| Finder-Sidebar-Geister bei Volumes (`sidebarlists.plist`) | bekannte macOS-UI-Bugs | **BELEGT** als Klasse; **HYPOTHESE** ob hier aktiv (nicht geprüft) |
| Anzeigename „<DEVICE_NAME> **(2)**“ | Bonjour-Kollision mit Apple TV „<DEVICE_NAME>“ (historisch dokumentiert) | **BELEGT** als **Namens**-Phänomen — **≠** Beweis für zwei Finder-Zeilen |

---

## 4. Logs / Diagnosen für die zwei Finder-Einträge

| Diagnose | Zweck | Label |
|----------|-------|-------|
| `ioreg -p IOUSB` + Count Apple VID | schließt zweites USB-Gerät aus | **BELEGT** (dieses Run: count=1) |
| `pymobiledevice3 usbmux list` | eine Mux-Identität | **BELEGT** |
| `xcrun devicectl list devices` | eine CoreDevice-Zeile | **BELEGT** |
| `log stream --predicate 'process == "AMPDevicesAgent" OR process == "AMPDeviceDiscoveryAgent"'` während USB-Stecken / Wi‑Fi-Toggle | Attach vs Wi‑Fi-Ref add/remove | **WAHRSCHEINLICH** höchster Informationsgewinn |
| Strings/Trace: `WiFi device ref added/removed`, `enabling WiFi interface for device` | Zuordnung zweiter Discovery-Pfad | **BELEGT** als Log-Marker im Binary |
| Finder-Prefs `iOSDevicesExcludedFromSidebar` | kann Einträge **ausblenden** (historisch ECID) | **BELEGT** (LunaPod); aktuell leer `()` | **BELEGT** dieses Run |

`log show` mit zu breitem Predicate war in diesem Run fehleranfällig — gezielt `process ==` nutzen.

---

## 5. Finder-/CoreDevice-UI vs. besonderer USB-/Bootzustand?

| These | Bewertung |
|-------|-----------|
| Zweiter USB-PID / Recovery / RestoreOS / DFU | **BELEGT widerlegt** für diesen Zustand (`0x12B0` only) |
| Zusätzlicher Boot-Pfad | **kein Beleg** |
| UI-/Discovery: USB + Netzwerk gleichzeitig | **WAHRSCHEINLICH** |
| Extra: NCM-Link-local (`169.254…` auf if 21/22) neben WLAN | **BELEGT** (dns-sd); ob Discovery das als zweite „Netz“-Sicht zählt | **HYPOTHESE** |

---

## 6. Welche Prozesse erzeugen die beiden Finder-Einträge?

| Prozess (Live 2026-07-18) | Beitrag |
|---------------------------|---------|
| **Finder** | Darstellung |
| **AMPDevicesAgent** | Geräte-Session / Sidebar-Logik / Wi‑Fi-Sync |
| **AMPDeviceDiscoveryAgent** | Attach-Events; Wi‑Fi-Device-Refs |
| **com.apple.amp.devicesui** | Finder-Geräte-UI |
| **usbmuxd** | eine USB-Mux-Verbindung (Transport, keine zweite UI-Zeile allein) |
| **CoreDeviceService** | parallele Dev-Identität; Sidebar-Duplikat **nicht** belegt |

**WAHRSCHEINLICH:** Eine Zeile ≈ USB/Mux-Attach über Discovery; zweite Zeile ≈ Wi‑Fi-/Netzwerk-Device-Ref (`wifiDeviceRef`), solange Pod per WLAN/Companion erreichbar ist.

Exakte Zeile↔Prozess-Zuordnung ohne UI-Instrumentierung: **HYPOTHESE** bis A/B-Test (Abschnitt 7).

---

## 7. Experimenteller Nachweis (Reproduktion / Isolation)

Voraussetzung: Doppelanzeige im Finder sichtbar; USB + WLAN wie jetzt.

| # | Schritt | Erwartung wenn USB+Wi‑Fi-These stimmt | Label der Methode |
|---|---------|----------------------------------------|-------------------|
| A | USB trennen, WLAN an | **eine** Sidebar-Zeile bleibt (Netz) | Test |
| B | USB stecken, HomePod WLAN aus / Mac WLAN aus / Pod unreachable | **eine** Zeile (USB) | Test |
| C | USB + WLAN, „Show when on Wi-Fi“ abwählen (falls UI) | zweite Zeile verschwindet offline | Test |
| D | `killall AMPDeviceDiscoveryAgent` (startet neu) + log stream | welche Zeile kurz weg / welche Logs | Test |
| E | `killall AMPDevicesAgent` analog | Sidebar-Geräte weg/neu | Test |
| F | CoreDevice unpair **nicht** nötig zuerst — erst A–E | — | — |

**Nicht** als Beweis werten: nur Finder neu starten (bereits negativ laut Auftraggeber).

---

## 8. Beweiskette (kompakt)

```
USB:        1× IOUSBHostDevice 0x12B0          [BELEGT]
usbmux:     1× UDID                             [BELEGT]
CoreDevice: 1× <DEVICE_NAME>                   [BELEGT]
Netz:       WLAN <PRIVATE_IP> + Companion (2)  [BELEGT]
AMP Binary: USB-Ref + wifiDeviceRef-Modell      [BELEGT]
Finder UI:  2 Einträge (Operator)               [BELEGT als Beobachtung]
Schluss:    Aggregation USB+Netz in AMP/Finder  [WAHRSCHEINLICH]
            ≠ zweites USB-/Boot-Gerät           [BELEGT gegen USB-Daten]
```

---

## 9. Einschätzung für HomePod-Boot-/DFU-Forschung

| Frage | Einschätzung | Label |
|-------|--------------|-------|
| Hinweis auf SecureROM-DFU / zweiten PID? | Nein | **BELEGT** (kein `0x1227`/`0x1281`/`0x12AC`) |
| Hinweis auf NCM/HostAttached-Policy? | Nur indirekt (Netz+USB parallel) | **HYPOTHESE** / niedrige Priorität |
| Primär UI/Discovery? | Ja | **WAHRSCHEINLICH** |

**Empfehlung:** A/B-Tests A–C zuerst dokumentieren (Screenshot + `usbmux`/`ping`/log). Danach erst tiefere AMP-Logs. Für DFU-Entry-Track **kein** neuer Informationszwang.

---

## 10. Artefakte dieses Runs

- `usb.txt` — 1× Apple USB  
- `mux.txt` — usbmux + Lockdown-Ausschnitt (`DeviceName=<DEVICE_NAME>`)  
- `procs.txt` — Finder/AMP/CoreDevice/usbmuxd  
- `coredevice.txt` — `devicectl`  
- `amp_strings.txt` — Wi‑Fi-Device-Ref / HomePod-Strings  
- `ping_wlan.txt` / Companion dns-sd — Netz parallel zu USB  
