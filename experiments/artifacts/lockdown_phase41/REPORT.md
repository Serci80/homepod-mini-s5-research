# Phase 4.1 – Unlock the Lockdown Path

**Host:** Mac16,12 · macOS 26.2 (25C56)  
**Datum Live-Snapshot:** 2026-08-02  
**Policy:** nur Beobachtung; keine UVDM-/Lockdown-Schreibaufrufe; kein Entitlement-Bypass

## Kurzantwort

Der HomePod erscheint **jetzt nur als AppleUVDM auf dem CC/PD-Pfad** (`VID 0x05AC`, **PD-PID `0x7700`**).  
Es fehlt das **USB-HostDevice BootedOS `0x12B0`** mit **IF0 Apple USB Multiplexor** → deshalb kein usbmux, kein Lockdown, kein `AMDeviceEnterRecovery`.

Historisch (2026-07-22, H-BOOT-014) war derselbe Pod **vollständig** als `0x12B0` + Mux + Dual-NCM + Lockdown sichtbar. **BELEGT**

---

## 1. Zustandsfluss & Interfaces

Siehe auch `flow_diagram.md`, `timeline.md`.

| Zustand | Sichtbarkeit | USB/IOKit | usbmux | Lockdown | Label |
|---------|---------------|-----------|--------|----------|--------|
| Power / PD | CC negotiate | HPM/TC | — | — | **STARKE INFERENZ** |
| AppleUVDM | `IOPortTransportProtocolAppleUVDM` | Product HomePod, PID **0x7700**, Serial oft UNKNOWN | nein | nein | **BELEGT** (live) |
| BootedOS USB | `IOUSBHostDevice` | **0x12B0**, IF0 Mux + 2×NCM | ja | ja | **BELEGT** (H-014) |
| Recovery | USB | **0x1281** | typisch leer | nein | **BELEGT** |
| RestoreOS | USB | **0x12AC** | Restore-Kanal | nicht normales LD | **BELEGT** |
| SecureROM DFU | USB | **0x1227** | — | — | **BELEGT** nie |

### Interfaces in BootedOS `0x12B0` (H-BOOT-014)

| IF | Name | Class/Sub/Proto | Owner | Zweck |
|----|------|-----------------|-------|--------|
| 0 | Apple USB Multiplexor | 255/254/2 | usbmuxd | **Lockdown-Transport** |
| 1–2 | NCM #1 | CDC NCM | AppleUSBNCM* | RSD/CoreDevice (`en13`) |
| 3–4 | NCM #2 | CDC NCM | AppleUSBNCM* | Companion/RSD (`en12`) |

**usbmux braucht IF0.** Ohne IF0 gibt es keinen MobileDevice-USB-Pfad. **BELEGT**

### Live 2026-08-02

```
IOUSB:        keine HostDevices (nur Root)
AppleUVDM:    Product=HomePod VID=0x05AC PID=0x7700 Serial=<REDACTED_DEVICE_ID>
DataEP1:      IECS Protocol ID 4
idevice_id:   ERROR: Unable to retrieve device list
usbmuxd:      running (LaunchDaemon), aber ohne 0x12B0-Gerät nichts zu muxen
```

**BELEGT:** UVDM ≠ USB-BootedOS. Zwei getrennte Ebenen.

---

## 2. Lockdown-Voraussetzungen

| Frage | Antwort | Label |
|-------|---------|--------|
| Wann startet lockdownd auf AudioAccessory? | Mit BootedOS, sobald Mux-Dienst erreichbar; Host sieht es über usbmux Port | **STARKE INFERENZ** (Gerät); Host-seitig: nach Mux-Attach **BELEGT** |
| Wann usbmux aktiv? | Wenn IF0 Multiplexor von `usbmuxd` geclaimed | **BELEGT** |
| Welche IFs braucht MobileDevice? | Primär Mux (IF0); Session über Lockdown-Port auf Mux | **BELEGT** |
| Welche VID/PID? | VID `0x05AC`; Personality `AppleUSBHostiOSDevice` akzeptiert u. a. **4784 = 0x12B0** (Array 4752/4768/4784) | **BELEGT** |
| IF0 im Normalbetrieb? | Ja, in vollem BootedOS | **BELEGT** (H-014) |
| Lockdown nur WLAN? | Nein — USB-Mux war primär; Network/Wireless-Lockdown-Strings existieren in MobileDevice; RSD über NCM parallel | **BELEGT** Strings + H-014 USB |
| Lockdown erst nach Pairing? | **GetValue** teils ohne volle Trust-Session; **StartSession**/EnterRecovery brauchen gültige Session/Pairing. Ohne Gerät in der Mux-Liste ist Pairing irrelevant | **STARKE INFERENZ** |

MobileDevice-Strings (Auszug):  
`Could not connect to lockdown port` · `The device is not paired.` · `Device class does not support lockdown` · `Ignoring USBMux device … supports RemoteServiceDiscovery` · Network paired device.

---

## 3. MobileDevice APIs

| API | Voraussetzung | Typische Verweigerung |
|-----|---------------|------------------------|
| `AMDeviceConnect` | Gültige `AMDeviceRef` (Mux/Network Notify) | NULL device → `0xe800000f`-Familie; kein Attach |
| `AMDeviceStartSession` | Connect OK + Pairing/Trust | `The device is not paired.` |
| `AMDeviceEnterRecovery` | Session + Lockdown erreichbar | send_enter_recovery schlägt fehl / kein Device |

Fehlerraum: `kAMD*` Symbole (`kAMDDeviceDisconnectedError`, `kAMDDeviceRefNoGood`, …) + `AMDErrorString`. **BELEGT** (Symbol-/String-Ebene)

**Live:** Es gibt **keine** Device-Ref → EnterRecovery ist gar nicht erreichbar. **BELEGT**

---

## 4. Warum erkennt der Mac den Pod nicht als MobileDevice?

| Hypothese | Bewertung |
|-----------|-----------|
| Fehlendes Pairing | **nicht primär** — ohne `0x12B0`/Mux erscheint das Gerät erst gar nicht |
| Fehlendes Interface / USB-Config | **ja** — kein IOUSB HostDevice / kein IF0 |
| Fehlendes Lockdown | **Folge**, nicht Ursache |
| Falscher „USB-Modus“ | **STARKE INFERENZ:** nur CC/PD-UVDM aktiv; USB-Device-Gadget (XDCI/`0x12B0`) nicht enumeriert |
| BrickState/Unactivated | In H-014 trotz `BrickState:true` / Unactivated war Mux+Lockdown **aktiv** → kein Ausschlusskriterium für Kanal | **BELEGT** |

---

## 5. HomePod-Besonderheiten

| Thema | Befund | Label |
|-------|--------|--------|
| AudioAccessory | DeviceClass; ProductType `AudioAccessory5,1` | **BELEGT** |
| Wireless / Network Lockdown | MobileDevice-Strings + Bonjour; nicht der aktuelle Live-Pfad | **BELEGT** Capability-Strings |
| Pair Record | `/var/db/lockdown` live leer; früher TrustedHostAttached | **BELEGT** / **UNBEKANNT** Speicherort modern |
| Bonjour / Companion | bei vollem BootedOS über NCM | **BELEGT** (Finder-Analyse) |
| RSD | `remotectl` ncm-1 / coredevice-1 bei `0x12B0` | **BELEGT** (H-014) |
| WiFi Pairing | möglich laut Framework-Strings; EnterRecovery-Erfolg historisch über **USB** | **STARKE INFERENZ** |

---

## 6. iPhone vs HomePod BootedOS

Siehe `comparison_table.csv`.

Gemeinsam bei vollem Betrieb: VID Apple, Multiplexor-IF0, usbmuxd, Lockdown.  
HomePod-spezifisch: PID **0x12B0**, Dual-NCM, paralleles **AppleUVDM `0x7700`** auf CC, DeviceClass AudioAccessory, oft Unactivated/BrickState-Flags ohne Mux-Verlust.

---

## 7. Abschlussfragen

### 1. Warum funktioniert `AMDeviceEnterRecovery` derzeit nicht?

Weil **kein usbmux-/Lockdown-Gerät** existiert: der Pod ist nur als **AppleUVDM (`0x7700`)** sichtbar, nicht als USB **`0x12B0`**. **BELEGT**

### 2. Welche Voraussetzung fehlt?

**USB-BootedOS-Enumeration** mit **IF0 Multiplexor** (usbmux-Kanal). Pairing ist nachrangig. **BELEGT** / **STARKE INFERENZ**

### 3. Kann das offiziell auf Consumer-macOS hergestellt werden?

**Ja, grundsätzlich** — sobald der HomePod wieder als `0x12B0` enumeriert (Kabel/Port/Power/Boot abwarten; historisch belegt). Kein Entitlement-Hack nötig. **STARKE INFERENZ** (Reproduktion abhängig vom Gerätestart)

### 4. Ist fehlender Lockdown die letzte große Hürde vor Recovery?

**Ja für den Soft-EnterRecovery-Pfad:** sobald Mux+Session stehen, ist EnterRecovery der belegte Trigger zu `0x1281`. **BELEGT** (Phase 3.2 + Recovery-Confirmed), vorausgesetzt `0x12B0` kehrt zurück.

### 5. Kleinster legitime nächste Test

1. PID-/IOKit-Watch: warten auf `IOUSBHostDevice` idProduct **4784** / Product „HomePod“.  
2. Parallel: UVDM-Node beobachten (kann bleiben oder verschwinden).  
3. Bei Erscheinen: `idevice_id -l` (read-only).  
4. **Kein** EnterRecovery in diesem Schritt, außer bewusst und mit Exit-Plan.  
5. Optional: Kabel umstecken / Power-Cycle (Operator), weiter nur beobachten.

---

## Artefakte

```
artifacts/lockdown_phase41/
  REPORT.md
  flow_diagram.md
  timeline.md
  comparison_table.csv
  logs/  (live UVDM, IOUSB leer, H-014 Kopien, usbmuxd)
  strings/ disasm/
docs/LOCKDOWN_PATH_PHASE41.md
```
