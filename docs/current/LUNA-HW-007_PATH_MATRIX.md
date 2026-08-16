# LUNA-HW-007 – Vollständige Pfad- & Möglichkeitsmatrix

**Gerät:** <DEVICE_NAME> · AudioAccessory5,1 · B520AP · 26.5/23L471  
**TS-Lauf:** `20260715_183432` (+ Prior `20260715_182509`)  
**Constraint:** kein Restore/Flash/Reset/Unpair · Manus HomePod unversehrt

---

## 0. Transports (live bestätigt)

| Transport | Status | Evidenz |
|---|---|---|
| USB Multiplexor → usbmux/Lockdown | aktiv, paired | SecureStart / CopyValue |
| NCM en12 | aktiv (IPv6 link-local) | ifconfig, HAP/Companion TCP |
| NCM en13 | aktiv (+ 169.254) | ifconfig, HAP/Companion TCP |
| CoreDevice Tunnel utun5 | `fd33:d626:c7e4::1` connected | `devicectl` details |
| RSD ncm-1 | connected | remotectl |
| RSD coredevice-1 | connected, viele Shims gelistet | remotectl dumpstate |
| Developer Mode | enabled | details |
| DDI | **false** · `0xe800010f` MissingVariant board 34 / chip 32774 | ddi_*.txt |

---

## 1. Alle vermittelten Steuerungspfade (Übersicht)

```
Mac
 ├─ USB usbmux ──► Lockdown CopyValue ──► Metadaten / Batterie / Disk  (kein LED/Mic/Touch)
 ├─ USB usbmux ──► SecureStart ──► wenige Dienste startbar (idle/kein HW-RPC)
 ├─ USB NCM ─────► HAP :54164 ──► Temp/Feuchte (HomeKit-Crypto fehlt hier)
 ├─ USB NCM ─────► Companion-Link :49153 ──► Rapport (nicht Amp/LED)
 ├─ USB Tunnel ──► CoreDevice Shims ──► blockiert ohne DDI
 ├─ Wi‑Fi ───────► AirPlay/RAOP ──► ⚠️ aktuell NUR AppleTV „<DEVICE_NAME>“, NICHT HomePod
 └─ Host Apps ───► Home / homed / mediaremoted ──► User-legitim, nicht USB-Rohdienst
```

---

## 2. Lockdown-Domain-Inventar (CopyValue, live)

### Domains mit Daten (relevant)
| Domain | Keys | HW-Bezug |
|---|---|---|
| `(global)` | 45 | Identität: ProductType, ChipID, BoardId, HardwareModel=B520AP, Extern-USB sichtbar |
| `com.apple.mobile.battery` | 6 | **ExternalConnected=true**, HasBattery=false, Capacity=100 — USB-Versorgung lesbar |
| `com.apple.disk_usage` | 10 | NANDInfo vorhanden (kein Sensor) |
| `com.apple.mobile.wireless_lockdown` | 4 | WiFi Sync/Bonjour-Name |
| `com.apple.mobile.software_behavior` | 8 | VolumeLimit=false (Flag, keine Lautstärke) |
| `com.apple.Accessibility` | 6 | VoiceOverTouch…=0 (keine Touch-Events) |
| `com.apple.mobile.iTunes` | 2 | FairPlay IDs |
| `com.apple.mobile.internal` | 3 | IsInternal=false |
| `com.apple.mobile.restriction` | 2 | App-Flags |
| `com.apple.international` | 4 | Locale |
| `com.apple.mobile.backup` | 1 | RequiresEncryption |
| `com.apple.mobile.sync_data_class` | 9 | Sync-Caps |

### Domains leer (keys=0) — explizit HW-gesucht
audio, diagnostics, os_diagnostics, thermal, sensors, sensor, temperature, humidity,  
homekit, HomeKit, mobile.homekit, homepod, HomePod, audioaccessory, AudioAccessory,  
factory, mobile.factory, calibration, diagnostics_relay, iosdiagnostics,  
siri, voice, assistant, coreaudio, coremedia, airplay, accessory, media, power,  
bluetooth, wifi, network, fahrenheit, debug, debugserver, …

→ **Kein Lockdown-Domain liefert LED, Amp, Mic-Pegel, Touch, Temp/Feuchte oder ALS.**

---

## 3. SecureStart (Prior + Katalog)

| Service | SecureStart | HW? |
|---|---|---|
| notification_proxy / insecure_notification_proxy | RC 0, idle | Nein (Notifications) |
| file_relay / heartbeat / house_arrest / mobile_image_mounter | RC 0, idle | Nein |
| logTransfer / logRelay / RSD names / restored / ldwatch | `0xe8000003` | — |
| diagnostics_relay / iosdiagnostics / syslog / sysdiagnose (Tunnel-gelistet) | praktisch DDI-gated | potenziell Diagnose, **nicht freigeschaltet** |

Keiner der startbaren Mux-Dienste ist ein LED-/Speaker-/Mic-/Sensor-RPC.

---

## 4. NCM / mDNS / Netzwerk (HomePod-spezifisch)

| Dienst | Instanz | Port | en12/en13 | Bewertung |
|---|---|---|---|---|
| `_hap._tcp` | HomePodSensor 138543 | **54164** | TCP **OK** | Sensor-Pfad · Characteristic braucht HomeKit |
| `_companion-link._tcp` | <DEVICE_NAME> · `rpMd=AudioAccessory5,1` | **49153** | TCP **OK** | Continuity/Rapport · kein Amp-Direct |
| `_airplay` / `_raop` HomePod | **nicht präsent** | — | — | HomePod wirbt aktuell **kein** AirPlay |
| `_airplay` „<DEVICE_NAME>“ | **AppleTV14,1** | 7000 | Wi‑Fi if11 | **Falschzuordnung vermeiden** |

Korrektur gegenüber früherem HW-007-Entwurf: Lautsprecher-Pfad über AirPlay zum **HomePod** ist im aktuellen USB-versorgten Zustand **nicht nachgewiesen**.

---

## 5. CoreDevice Capabilities

| Capability | Erreichbar? | HW? |
|---|---|---|
| Get Lock State | ja | Nein |
| Create Service Connection / Socket | gelistet | DDI-Dienste scheitern |
| Enable DDI Services | **FAIL 0xe800010f** | blockiert Diagnose/Prozess/Log |
| Post Darwin Notification | gelistet | **nicht** ohne bekannte sichere Names ausgeführt |
| process list / sysdiagnose / displays | FAIL (DDI) | — |
| Unpair | vorhanden | **verboten** (Constraint) |

---

## 6. Host-Framework / Prozess-Orakel

| Artefakt | Befund |
|---|---|
| `audioaccessoryd` | läuft · Framework Shared-Cache |
| `homed` | läuft · legitimer HAP-Client |
| `rapportd` | Strings: Touch-Events (Host-HID → Companion), HomePod-Varianten |
| `sharingd` | HomePod Setup/Handoff · B520-Identität |
| CoreDevice | DDI-Pipeline, AudioAccessory ProductTypes |
| MobileDevice service-IDs | Standard-Mux · **keine** LED/Touch/HDC-Service-IDs |

---

## 7. Pfadmatrix je Hardwarekomponente

### LED / Animation / Helligkeit
| Pfadkandidat | Ergebnis | Status |
|---|---|---|
| USB HID/Class | nicht vorhanden | 🔴 |
| Lockdown Domain | leer / kein LED-Key | 🔴 |
| SecureStart / RSD Dienst | keiner gefunden | 🔴 |
| Darwin Notification (CoreDevice) | Capability da, Name unbekannt, unsafer Blind-Post | 🟡 blockiert (Policy) |
| DDI-Instrumente | MissingVariant | 🟡 fehlende Host-DDI |
| AirPlay „Now Playing“ LED-Nebeneffekt | HomePod AirPlay fehlt live | 🔴 aktuell |

### Lautsprecher / Testton / Lautstärke
| Pfadkandidat | Ergebnis | Status |
|---|---|---|
| USB Audio | nein | 🔴 |
| Lockdown `mobile.audio` / airplay / music | keys=0 | 🔴 |
| AirPlay/RAOP zum HomePod | **nicht** advertisiert | 🔴 (aktuell) |
| AirPlay „<DEVICE_NAME>“ | = Apple TV, nicht HomePod | ⚠️ Verwechslung |
| Companion :49153 USB | TCP OK, Protokoll ≠ Amp | 🟡 |
| Home Music / MediaRemote (Host UI) | legitim möglich, nicht USB-Dienst | 🟡 User-Pfad |

### Mikrofone / Pegel
| Pfad | Ergebnis | Status |
|---|---|---|
| Lockdown audio/siri/voice | keys=0 | 🔴 |
| corecaptured RSD | auf Device gelistet, nicht als Mic-Capture belegt | 🔴 |
| DDI Log-Korrelation | blockiert | 🟡 |

### Touch
| Pfad | Ergebnis | Status |
|---|---|---|
| USB HID | nein | 🔴 |
| Accessibility Domain | nur iTunes-Flags=0 | 🔴 |
| Companion/rapportd | Host-Touch→Remote, nicht HomePod-Top-Touch lesen | 🔴 |

### Temp / Feuchte (HDC2010)
| Pfad | Ergebnis | Status |
|---|---|---|
| Lockdown thermal/sensor/humidity/fahrenheit | keys=0 | 🔴 |
| **HAP über USB-NCM** | TCP en12+en13 OK · TXT md=HomePod ci=10 | 🟡→ praktisch nächster Schritt |
| Home-App / `homed` | legitimer Read | 🟡 (User) |

### ALS / Amp-Health / Factory
| Pfad | Ergebnis | Status |
|---|---|---|
| Lockdown factory/calibration/diagnostics | keys=0 | 🔴 |
| diagnostics_relay SecureStart/DDI | nicht nutzbar ohne DDI | 🟡 |
| DDI Personalized Bundle für board 34 / chip 32774 | **fehlt auf Host** | 🟡 Jackpot-Blocker |

### USB-Power / „Hardwarezustand“ (Bonus, live 🟢)
| Pfad | Ergebnis |
|---|---|
| Lockdown `com.apple.mobile.battery` | ExternalConnected=true, HasBattery=false — **praktisch ausgelesen** |

---

## 8. Offene, realistischste nächste Schritte (safe)

1. **Sensorwert:** Home-App Temp/Feuchte von <DEVICE_NAME> lesen → 🟢-Nachweis Characteristic  
2. **HAP über NCM:** nur mit bestehender HomeKit-Session/`homed` (kein neues Pairing erzwingen)  
3. **AirPlay-Zustand klären:** HomePod vom Mac-USB trennen (Batterie/AC) und prüfen, ob `_airplay` für AudioAccessory erscheint — **ohne** HomeKit zu entfernen  
4. **DDI:** warten/finden auf offizielle Personalized DDI Variant (boardID 34, chipID 32774)  
5. Kein Blind-Post von Darwin Notifications; kein File-Relay Write; kein Restore

---

## 9. Abschlussurteil (alle Pfade)

| Frage | Antwort |
|---|---|
| Vermittelter USB-Pfad zu HW? | **JA eingeschränkt:** HAP-Sensoren + Companion über NCM; Lockdown-Batterie/Identität; **kein** LED/Mic/Touch/Amp |
| Praktisch ausgelesen? | **Batterie/USB-Extern 🟢**; HAP-TCP 🟢 Transport; Sensorwert noch nicht; LED/Mic/Touch 🔴 |
| Interne Kontrolle übriger HW? | audioOS hinter S5; Host nur über HomeKit / (wenn advertiert) AirPlay / Companion |
| Dominante Barriere | **DDI MissingVariant 0xe800010f** + leere HW-Lockdown-Domains + fehlendes HomePod-AirPlay live |
| Geschlossene Luna-USB-HW-Anbindung | **TEILWEISE** (Sensoren + Metadaten/Power; kein LED/Touch/Mic/Amp) |
