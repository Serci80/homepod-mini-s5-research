# HOMEPOD-FORENSIC-MASTER-REPORT-001

**Titel:** Master-Forensikbericht — HomePod mini USB / UVDM / Recovery  
**Status:** Kanonische Projekt-Referenz (ersetzt Teilberichte als Einstieg; ersetzt nicht Evidence-Rohdaten)  
**Erstellt:** 2026-08-05  
**Methode:** Nur vorhandene Artefakte, Logs, Reports, Commits, Screenshots, Projektdateien. Keine neuen Live-Experimente.  
**Primärrepo:** `/Users/<USER>/Desktop/HomePod_Recovery_Research`  
**Begleit-Tool:** `/Users/<USER>/Desktop/macvdmtool` (separates Git-Repo)

### Label-Schema (verbindlich)

| Label | Bedeutung |
|-------|-----------|
| **BESTÄTIGT** | Experimentell oder aus Datei/Registry/Disasm direkt belegt |
| **INFERENZ** | Logisch aus BESTÄTIGT abgeleitet, nicht direkt gemessen |
| **HYPOTHESE** | Plausibel, unbewiesen |
| **UNBEKANNT** | Keine ausreichende Evidenz |
| **NICHT BESTÄTIGT** | Explizit nicht erreicht / Negativbeobachtung |
| **NACHWEISLICH VERÄNDERT / UNVERÄNDERT / NICHT PRÜFBAR** | Nur Abschnitt 6 (Mac-Forensik) |

Ältere Docs nutzen oft **BELEGT** / **FAKT** (= BESTÄTIGT) und **STARKE INFERENZ** (= INFERENZ).

---

## 0. Executive Summary

| Punkt | Inhalt | Label |
|-------|--------|-------|
| Gerät Forschung | HomePod mini `AudioAccessory5,1` / B520AP / CPID `0x8006` / UDID `<REDACTED_DEVICE_ID>` | BESTÄTIGT |
| Gerät Referenz | „<DEVICE_NAME>“ UDID `<REDACTED_DEVICE_ID>`, audioOS 26.6 | BESTÄTIGT |
| Host | MacBook Air M4 `Mac16,12`, macOS **26.2** (25C56) | BESTÄTIGT |
| Kanonische USB-PIDs | `0x12B0` BootedOS, `0x1281` Recovery, `0x12AC` RestoreOS | BESTÄTIGT |
| SecureROM DFU `0x1227` | In Projekt-Watches **0 Treffer** | NICHT BESTÄTIGT (Negativ) |
| AppleUVDM PID | `0x7700` auf CC — **kein** USB-Gadget | BESTÄTIGT |
| Zustand Forschung ab ≥2026-08-02 | CC/UVDM aktiv, USB2/3 nicht Active, kein Finder/Mux | BESTÄTIGT |
| macvdmtool Perform `0x0106`/`0x0606` | ACK, keine USB-Enumeration | BESTÄTIGT |
| Offizielle IPSW über CC-only | **Nein** — Block bei Geräteerkennung | BESTÄTIGT (RE) |
| Mac dauerhaft durch Forschung beschädigt | **Kein Nachweis**; Referenzgerät enumiert `0x12B0` | BESTÄTIGT (Audit) |

---

## 1. Chronologie

### 1.1 Frühe Soft-/Identity-Phase (Juli 2026, vor/mit LunaPod-Export-Spuren)

| Wann | Ereignis | Quelle |
|------|----------|--------|
| 2026-07-11 | `AMDeviceEnterRecovery` → später USB `0x12B0`→`0x1281`; Finder Recovery | `evidence/`, `docs/RECOVERY_CONFIRMED.md` |
| 2026-07-11/12 | Soft-Exit (SetAutoBoot+Reboot / irecovery): RC=0, **kein** BootedOS | `docs/NEGATIVE_RESULTS.md`, `RECOVERY_EXIT_RESULTS.md` |
| 2026-07-12 | Identity Graph (Offline, Companion/AirPlay/HAP) | `docs/IDENTITY_GRAPH.md` |
| ~2026-07-15 | Coldboot-/Gate-/Power-Matrix; RTSP/AirPlay vs Mac-USB; G2 Recovery | `evidence/runs/20260715_*`, `docs/DECISION_CHAIN_RTSP_7000.md` |

### 1.2 USB-Zustände, Restore, DFU-Negativ, Pads

| Wann | Ereignis | Quelle |
|------|----------|--------|
| 2026-07-16 | Finder-Restore-Watch: `0x12B0`→`0x1281`→`0x12AC` (~5,4 min)→`0x12B0`; **0× `0x1227`** | `H-BOOT-004`, `H_DFU4_CONSUMER_DFU.md`, `evidence/runs/20260716_*` |
| 2026-07-16 | Soft-DFU-Watch negativ; SecureROM-Find: Force=MRE/SWD; PortDFU `0xF014`≠`0x1227` | `KNOWLEDGE_INDEX.md`, securerom/portdfu CONCLUSIONS (xref) |
| 2026-07-16 | Operator-STOP Power-A/B-Wiederholung | `RESEARCH_PLAN.md` |
| 2026-07-18 | Post-Restore-Abort → Recovery `0x1281`; kanonische USB-Referenz H-BOOT-004 | `H-BOOT-003`, `H-BOOT-004` |
| 2026-07-18 | Goldene Testpads: DMM/Berührung ≠ SecureROM; PutIntoDFU ohne MRE = No-Op | `H-BOOT-002`, `SOFTWARE_TRACK*` |

**Anmerkung Öffnung:** Destruktive Teardown/„HomePod geöffnet“ als physischer Eingriff ist in den Artefakten **nicht** als abgeschlossenes Event mit Datum belegt. Belegt sind Pad-Inventar und Teardown-Literatur-Abgleich (`H-BOOT-002`). Label: **UNBEKANNT** (ob/wann physisch geöffnet).

### 1.3 Hardware-Lab (RP2350 / USB-C / PD)

| Wann | Ereignis | Quelle |
|------|----------|--------|
| 2026-07-20 | RP2350 Research Platform Bring-up (UF2); Power-Pfad; Orange bei Splitter | `H-BOOT-007`…`009`, `H-BOOT-011` |
| 2026-07-20+ | USB-C Data-Injector-Architektur validiert (Konzept); Fixture nicht als Consumer-Kabel | `H-BOOT-012`, `H-BOOT-013` |

### 1.4 Positiver BootedOS-Goldstandard

| Wann | Ereignis | Quelle |
|------|----------|--------|
| 2026-07-22 ~16:40 | Command-Report: BootedOS `0x12B0`, Serial `…<DEVICE_ID_FRAGMENT_REDACTED>…` | `logs/hboot013_cmd_20260722_163946/` |
| 2026-07-22 ~18:00 | **H-BOOT-014:** Mux + Dual-NCM, Lockdown, CoreDevice, audioOS **26.5** / `23L471` | `docs/H-BOOT-014_BOOTEDOS_OBSERVATION.md` |
| 2026-07-24 | Finder „fünf Einträge“ = Discovery um **ein** `0x12B0`-Gerät | `FINDER_HOMEPOD_FIVE_ENTRIES.md` |
| 2026-07-24 | HRT-029: kein neuer Soft-`0x1227`-Pfad | `HRT-RESEARCH-029_STATUS.md` |

### 1.5 UVDM-Deep-Dive und CC-only-Zustand

| Wann | Ereignis | Quelle |
|------|----------|--------|
| 2026-08-02 | Live: nur AppleUVDM Product **`0x7700`** auf CC; **kein** `0x12B0`/usbmux/Lockdown | `artifacts/live_homepod_20260802/`, `LOCKDOWN_PATH_PHASE41.md` |
| 2026-08-02 | UVDM-RE: Architecture, UserClient, Client-Hunt (**0** Entitlement-Holder), Dispatch, 4CC, IECS, Host-Capability | `docs/UVDM_*.md`, `artifacts/uvdm_*` |
| 2026-08-02 | Phase 4.2: Root Cause — `TransportsActive` nur `CC`; XHCI ConnectCount=0 | `USB_ENUM_PHASE42.md`, `artifacts/usb_enum_phase42/` |
| 2026-08-02 | `nvram boot-args=uvdmlog=7` → **not permitted** (SIP) | `artifacts/uvdmlog_blocker_phase/` |

### 1.6 macvdmtool und Transport-Gate

| Wann | Ereignis | Quelle |
|------|----------|--------|
| 2026-08-05 ~18:04+ | macvdmtool lokal gebaut; Query `actions` / `action-info` / `probe-actions` | `REPORT_HOMEPOD_MACVDM_PROBE_001.md` |
| 2026-08-05 | `dfu` Perform `0x0106` → ACK, LED aus, keine USB-Enum; `0x4606` → NAK | Probe-001 |
| 2026-08-05 ~18:58 | `dfuusb` Perform `0x0606` → ACK `{0x05ac8012,0x01820606}`; weiterhin CC-only | `REPORT_HOMEPOD_DFUUSB_002.md` |
| 2026-08-05 | Transport-Gate 4.3; USB Gadget Enable Phase 5; Official goOnBus-Pfad; IPSW CC-only = nein | `TRANSPORT_GATE_PHASE43.md`, `USB_GADGET_ENABLE_PHASE50.md`, `USB_ONBUS_OFFICIAL_PATH.md`, `IPSW_RESTORE_CC_ONLY.md` |
| 2026-08-05 ~21:06 | Mac Reboot; **MAC-USB-AUDIT-001**; Referenz-HomePod enumiert `0x12B0` | `MAC_USB_AUDIT_001.md` |
| 2026-08-05 ~21:3x | Generischer CLI `perform` / `perform --dry-run` in macvdmtool | `macvdmtool/main.cpp` (Build) |

---

## 2. Bestätigte Fakten (nur experimentell / dateifest)

Jeder Eintrag: **BESTÄTIGT** oder **NICHT BESTÄTIGT**. Keine Interpretation.

### 2.1 Identität & Host

| Aussage | Status |
|---------|--------|
| Forschungsgerät ProductType `AudioAccessory5,1`, Board B520AP, CPID `0x8006` | BESTÄTIGT |
| Forschungs-UDID `<REDACTED_DEVICE_ID>` | BESTÄTIGT |
| Referenz-UDID `<REDACTED_DEVICE_ID>` („<DEVICE_NAME>“) | BESTÄTIGT |
| Host macOS 26.2 (25C56), Chip Apple M4 | BESTÄTIGT |
| SIP enabled; `boot-args` nicht gesetzt | BESTÄTIGT |

### 2.2 USB-Zustände

| Aussage | Status |
|---------|--------|
| BootedOS erscheint als USB `idProduct=0x12B0` | BESTÄTIGT |
| Recovery erscheint als `0x1281` | BESTÄTIGT |
| RestoreOS (Finder-Restore) erscheint als `0x12AC` | BESTÄTIGT |
| SecureROM DFU `0x1227` in Soft-/Restore-/Coldboot-Watches beobachtet | **NICHT BESTÄTIGT** (0 Treffer) |
| Erfolgreicher Finder-Restore-Pfad: `0x12B0`→`0x1281`→`0x12AC`→`0x12B0` | BESTÄTIGT |
| Abgebrochener Restore endet in `0x1281` | BESTÄTIGT |
| Jul 22/24: Forschungsgerät `0x12B0` + Mux + Lockdown | BESTÄTIGT |
| Ab Aug 2: Forschungsgerät ohne `IOUSBHostDevice` `0x12B0` | BESTÄTIGT |
| Aug 5 Audit: Referenzgerät `0x12B0` + `idevice_id`/`ideviceinfo` | BESTÄTIGT |

### 2.3 AppleUVDM / PD / Port

| Aussage | Status |
|---------|--------|
| AppleUVDM Protocol auf CC mit Product ID `0x7700` (HomePod) | BESTÄTIGT |
| `TransportsProvisioned` kann `CC, USB3, USB2` enthalten während nur `CC` active ist | BESTÄTIGT |
| XHCI `ConnectCount=0` korreliert mit fehlender USB-Enum (CC-only-Sessions) | BESTÄTIGT |
| PD Identity: USB Device Capable = 1; Modal Operation = 0 (Live-Decode Phase 4.3) | BESTÄTIGT |
| Consumer-Mac: kein Userspace-Binary mit AppleUVDM-Entitlement gefunden (Scan) | BESTÄTIGT |

### 2.4 Recovery / Lockdown / IPSW

| Aussage | Status |
|---------|--------|
| Soft-EnterRecovery über Lockdown/`AMDeviceEnterRecovery` bei vorhandenem Mux möglich | BESTÄTIGT |
| API-RC=0 allein beweist keinen dauerhaften Moduswechsel | BESTÄTIGT |
| Soft-Exit zu BootedOS ohne Finder in diesem Projekt belegt | **NICHT BESTÄTIGT** |
| Offizielle AP-IPSW-Übertragung über AppleUVDM/CC | **NICHT BESTÄTIGT** (RE: keine API; Block vor Transfer) |

### 2.5 macvdmtool / VDM Actions

| Aussage | Status |
|---------|--------|
| DBMa-Modus am HPM nach Unlock erreichbar | BESTÄTIGT |
| Get Action List `0x10` / Info `0x11` / Perform `0x12` Header-Schema | BESTÄTIGT |
| Action `0x0606` in Liste; Info-Payload `0x01820000`; Perform packed `0x01820606` → ACK | BESTÄTIGT |
| Perform `0x0106` → ACK; danach keine USB-Enum der Watchlist-PIDs | BESTÄTIGT |
| Perform-Pfad `0x4606` → NAK (`0x05ac8092`) | BESTÄTIGT |
| Nach `0x0606`: `TransportsActive` weiterhin nur `CC` | BESTÄTIGT |

### 2.6 Hardware-Lab

| Aussage | Status |
|---------|--------|
| Passiver Charge+Data-Splitter kann Orange/PD stören trotz Daten | BESTÄTIGT |
| RP2350-Plattform UF2/Bring-up dokumentiert | BESTÄTIGT |
| Desk-DFU `0x1227` für usbliter8 Live | **NICHT BESTÄTIGT** (BLOCKED) |

---

## 3. Widerlegte Hypothesen

| Hypothese | Warum widerlegt | Beleg | Label der Widerlegung |
|-----------|-----------------|-------|------------------------|
| Alt-Mode (DP/CIO) nötig für USB2-Daten | Modal Operation=0; USB2 braucht D+/D− | `TRANSPORT_GATE_PHASE43.md` | BESTÄTIGT (Negativ für Notwendigkeit) |
| macvdmtool hat macOS USB dauerhaft beschädigt | SIP an; Stock usbmuxd; Referenzgerät enumiert; Binary nur Desktop | `MAC_USB_AUDIT_001.md` | BESTÄTIGT |
| DFU USB `0x0606` erzeugt automatisch Finder/`0x12B0` | ACK ohne Enum / ohne USB2 Active | `REPORT_HOMEPOD_DFUUSB_002.md` | BESTÄTIGT |
| AppleUVDM (`0x7700`) = SecureROM-DFU / USB-DFU | Andere Schicht (CC); kein `0x1227` | `UVDM_ARCHITECTURE.md`, H-BOOT-004 | BESTÄTIGT |
| `0x0106` DFU/Hold = klassisches Host-DFU `0x1227` | ACK ohne Watchlist-PID | Probe-001, DFUUSB-002 | BESTÄTIGT |
| IPSW-Restore rein über UVDM/CC | Keine UVDM-Restore-API; Block bei Detection | `IPSW_RESTORE_CC_ONLY.md` | BESTÄTIGT (RE) |
| PortDFU/`0xF014` = AP-SecureROM `0x1227` | Unterschiedliche Rollen; HomePod-IPSW ohne Ace3 | KNOWLEDGE_INDEX / portdfu | BESTÄTIGT |
| `kAMDSuccess` / irecovery RC=0 = BootedOS | Soft-Exit bleibt Recovery | `NEGATIVE_RESULTS.md` | BESTÄTIGT |
| Mux/NCM-Treiber „vergessen“ zu enumerieren vor Connect | Greifen erst nach Host-Connect | `USB_GADGET_ENABLE_PHASE50.md` | INFERENZ (stark, RE) |
| Host Auth/Ready blockiert USB | Host Ready/Authorized bei CC-only | Phase 4.2/4.3 | BESTÄTIGT |
| Verlust von `goOnBus` durch macvdmtool-Performs | CC-only bereits 2026-08-02; Tool erst 2026-08-05 | Zeitachse Audit | BESTÄTIGT |

---

## 4. Offene Hypothesen

| # | Hypothese | Wahrscheinlichkeit | Begründung | Fehlende Messung | Widerlegungs-Messung |
|---|-----------|-------------------|------------|------------------|----------------------|
| H1 | Ace/`AppleUSBCController` hält `DataConnection=0` / Soft-Disconnect | hoch | Passt zu PD ja / USB-Daten nein | Device-Log `usbDataConnect` / Ace-4CC | Log zeigt Connect=true + trotzdem kein goOnBus |
| H2 | AP läuft nicht in audioOS (nur Port-Controller antwortet UVDM) | mittel–hoch | LED dunkel; UVDM-ACK ≠ Darwin-Gadget | Ununterscheidbar ohne SWD/UART/Power-Cycle-Verhalten | Nach Power-Cycle erscheint `0x12B0` ohne Extra-Tools |
| H3 | `DFUf`/`UFPf`/ForceOffBus-Zustand | mittel | KC-Strings existieren; Live-Mode nicht auslesbar | Device-Log Mode-String | Mode-String zeigt normalen UFP + Connect |
| H4 | Kabel D+/D− intermittierend defekt | mittel | Kontrast lange fehlend; Referenzgerät funktioniert am Host | A/B gleiches Kabel: Forschung vs Referenz | Beide Geräte gleich → Kabel weniger wahrscheinlich |
| H5 | Power-Cycle stellt Forschungsgerät wieder auf `0x12B0` | mittel | Einziger RE-gestützter offizieller Re-Entry ohne Mux | Kontrollierter Power-Cycle + Monitor | Cycle ohne Enum → tieferer Soft-/HW-Zustand |
| H6 | CH34x „waiting for user“ beeinflusst Apple-Enum | niedrig | Anderer Driver-Pfad | Enum mit/ohne Dext-Approval | Kein Unterschied → verwerfen |

---

## 5. Reverse Engineering — AppleUVDM & macvdmtool/VDM

### 5.1 Stack (Host)

```
USB-C CC
 └─ IOPortTransportProtocolAppleUVDM     BESTÄTIGT
      └─ AppleUVDMEndpoint (DataEP1…)    BESTÄTIGT
           ├─ AppleUVDMLib.plugin        BESTÄTIGT
           └─ AppleUVDMUserClient        BESTÄTIGT
```

Parallel (Perform-Pfad Forschung): **AppleHPM** + `AppleHPMLib` UserClient → Ace-Commands `LOCK`/`DBMa`/`VDMs` — BESTÄTIGT (`macvdmtool`).

### 5.2 DBMa

- Statusregister zeigt `"DBMa"` nach Unlock/`DBMa \x01` — BESTÄTIGT.  
- Destructor sendet `DBMa \x00` („Exiting DBMa mode“) — BESTÄTIGT (Tool-Verhalten).

### 5.3 VDM Header / Reply

| Feld | Regel | Label |
|------|-------|-------|
| Request-Header-Muster | `0x05ac80xx` (xx = Command) | BESTÄTIGT |
| Command ID | `(header & 0xff) & ~0xc0` | BESTÄTIGT |
| ACK | `(hdr & 0xc0) == 0x40` | BESTÄTIGT |
| NAK | `== 0x80` | BESTÄTIGT |
| BUSY | `== 0xc0` | BESTÄTIGT (Schema im Code; Live-BUSY selten dokumentiert) |

Beispiele: ACK Perform `0x05ac8052`; NAK Perform `0x05ac8092` — BESTÄTIGT.

### 5.4 Command IDs (Apple Vendor VDM über HPM `VDMs`)

| Cmd | Header-Beispiel | Rolle | Label |
|-----|-----------------|-------|-------|
| `0x10` | `0x05ac8010` | Get Action List | BESTÄTIGT |
| `0x11` | `0x05ac8011` + Action-ID-Wort | Get Action Info | BESTÄTIGT |
| `0x12` | `0x05ac8012` + Payload-Wörter | Perform Action | BESTÄTIGT |

### 5.5 Action List Payload

- Antwort-Payload-Wörter = gepackte 16-Bit-IDs (lo/hi pro 32-Bit-Wort); `0` übersprungen — BESTÄTIGT (`ParseActionList`).

### 5.6 Action Info → Perform-Packing (generisch / dfuusb)

```
info_payload = received[1]
packed       = (info_payload & 0xffff0000) | action_id
send         = { 0x05ac8012, packed }
```

BESTÄTIGT für `0x0606` (Info `0x01820000` → `0x01820606`).  
**Hinweis:** Hardcodierte Legacy-Befehle `dfu`/`reboot` nutzen **andere** Mehrwort-Formen (`{0x106,0x80010000}` bzw. `{0x105,0x80000000}`) — BESTÄTIGT im Code; generisches `perform` folgt Info-Packing ohne Sonderfälle.

### 5.7 Bekannte Action IDs

| ID | Name (Tool-Markierung) | In Liste gemeldet | Perform-Ergebnis | Bedeutung |
|----|------------------------|-------------------|------------------|-----------|
| `0x0105` | Reboot | ja (Probe) | Legacy `reboot`-Befehl separat | Reboot normal — Name BESTÄTIGT; generisches Live-Perform **UNBEKANNT** |
| `0x0106` | DFU/Hold | ja | ACK; keine USB-Enum | BESTÄTIGT (Wirkung begrenzt beobachtbar) |
| `0x0306` | Debug UART | ja | Legacy `serial` nutzt verwandtes Packing | Name BESTÄTIGT |
| `0x0606` | DFU USB | ja | ACK; keine USB-Enum | BESTÄTIGT |
| `0x4606` | Debug USB | in Markierung; Perform NAK | NAK | BESTÄTIGT |
| `0x0103` | (unbekannt) | Info-Query ACK Payload `0x80000000` | kein generisches Live-Perform in Reports dokumentiert | Info BESTÄTIGT; Semantik **UNBEKANNT** |

### 5.8 Bekannte Perform-Payloads (Live)

| Befehl | Wörter | Antwort |
|--------|--------|---------|
| `dfu` | `{0x05ac8012, 0x00000106, 0x80010000}` | ACK |
| `dfuusb`/`0x0606` | `{0x05ac8012, 0x01820606}` | ACK; RX u. a. `0x05ac8052`, `0x444c0000`, `0x06060000`, … |
| `debugusb`/`0x4606`-Pfad | (Legacy packing) | NAK `0x05ac8092` |

### 5.9 AppleUVDMLib (nicht IPSW)

Exports/Methoden: open/close/read/write/stream/params/lock-artig — **kein** Restore/IPSW-API — BESTÄTIGT (`IPSW_RESTORE_CC_ONLY.md`, UVDM-RE Docs).

### 5.10 Device-seitiger USB Soft-Connect (KC RE)

Kette (Strings/Klassen): Ace `SSPS` → UFP → `usbDataConnect(true)` → optional `ForceOffBusDisable` → `AppleSynopsysOTGDevice::goOnBus` — BESTÄTIGT als Kernel-String/API-Namen; Live-Ausführung am Forschungsgerät **NICHT BESTÄTIGT**.

---

## 6. macOS-Forensik

Quelle primär: `docs/MAC_USB_AUDIT_001.md` + `artifacts/mac_usb_audit_001/` + frühere `uvdmlog_blocker` / Repo-Scans.  
Shell-History: **NICHT PRÜFBAR** (Audit-Limit).

| Prüfpunkt | Bewertung | Begründung |
|-----------|-----------|------------|
| SIP / csrutil | NACHWEISLICH UNVERÄNDERT (enabled) | `csrutil status` |
| NVRAM `boot-args` | NACHWEISLICH UNVERÄNDERT (unset); Set-Versuch fehlgeschlagen | Audit + uvdmlog_blocker |
| LaunchDaemon `usbmuxd` | NACHWEISLICH UNVERÄNDERT (Stock-Plist/Binary) | Audit |
| LaunchAgents (USB-Apple) | NACHWEISLICH UNVERÄNDERT (keine Disable-Treffer) | Audit |
| IOUSBHostFamily / AppleUSBXHCI / AppleTypeC* | NACHWEISLICH UNVERÄNDERT (geladen, Apple) | `kmutil` |
| AppleHPM / AppleUVDM* | NACHWEISLICH UNVERÄNDERT (geladen) | `kmutil` |
| MobileDevice / usbmuxd Binary | NACHWEISLICH UNVERÄNDERT (mtime 2026-02-25, Apple sign) | Audit |
| Finder Sidebar-Exclude | NACHWEISLICH UNVERÄNDERT (leere Exclude-Liste) | `defaults` |
| `/Library/Extensions` HighPoint | Vorhanden, ungeladen — **nicht** durch dieses Projekt eingeführt nachweisbar | NICHT PRÜFBAR (Herkunft) / Zustand ungeladen BESTÄTIGT |
| SystemExtensions Silabs/CH34x | Vorhanden (UART) — Lab-bezogen | NACHWEISLICH vorhanden; „durch HomePod-Forschung geändert“ **NICHT PRÜFBAR** |
| `macvdmtool` systemweit installiert | NACHWEISLICH UNVERÄNDERT (nicht in `/usr/local/bin`) | Audit |
| Apple Configurator | Nicht als modifiziert geprüft | NICHT PRÜFBAR |
| IORegistry Live-Zustand | Session-abhängig; keine persistente „Kaputt-Konfig“ belegt | — |
| Repo-Skripte schreiben `/System` | Kein erfolgreicher Einsatz in Artefakten | NACHWEISLICH UNVERÄNDERT (bezüglich Systempfade) |

---

## 7. Gerätevergleich

| Merkmal | A) Forschung `…<DEVICE_ID_FRAGMENT_REDACTED>…` | B) Referenz `…<REDACTED_DEVICE_ID>…` | Label |
|---------|---------------------------|---------------------------|-------|
| ProductType | AudioAccessory5,1 | AudioAccessory5,1 | BESTÄTIGT |
| audioOS (bekannt) | 26.5 / 23L471 (Jul 22) | 26.6 (Aug 5) | BESTÄTIGT |
| Finder (USB) | Jul 22/24 ja; ab Aug 2 nein | Audit: Mux ja; Finder-UI **nicht** fotografiert | BESTÄTIGT / FEHLEND UI |
| Lockdown / idevice | Jul 22 ja; Aug 2 nein | Aug 5 `ideviceinfo` OK | BESTÄTIGT |
| Recovery `0x1281` | historisch ja (EnterRecovery/Restore) | in Audit-Session nicht getestet | BESTÄTIGT / UNBEKANNT |
| DFU `0x1227` | nie | nicht getestet | NICHT BESTÄTIGT / UNBEKANNT |
| AppleUVDM `0x7700` | Aug 2/5 ja (CC-only) | parallel möglich; Audit: UVDM-String present | BESTÄTIGT |
| USB Enum `0x12B0` | bis Jul 24; ab Aug 2 nein | Aug 5 ja | BESTÄTIGT |
| TransportsActive | Aug 5 Forschung: `("CC")` | Audit: Mengen inkl. `CC","USB2"` | BESTÄTIGT |
| ConnectCount | 0 (CC-only) | ≥1 | BESTÄTIGT |
| DataRole Host | ja (CC-only Sessions) | konsistent mit Enum | BESTÄTIGT |
| USB2 Active | nein (CC-only) | ja (bei Enum) | BESTÄTIGT |
| USB3 Active | nein in CC-only | provisioned; Active nicht als zwingend für HS belegt | BESTÄTIGT / INFERENZ |
| irecovery | Recovery-Phasen ja | Audit nicht | BESTÄTIGT / UNBEKANNT |

---

## 8. Artefakt-Inventar (Überblick)

### 8.1 Dokumentation (`docs/`, 93 Markdown-Dateien)

| Gruppe | Beispiele | Zweck |
|--------|-----------|-------|
| Kanon USB | `H-BOOT-004_USB_STATE_REFERENCE.md`, `H-BOOT-014_*` | PID-Zustände / Goldstandard |
| Recovery | `RECOVERY_CONFIRMED.md`, `RECOVERY_EXIT_RESULTS.md`, `NEGATIVE_RESULTS.md` | Enter/Exit |
| DFU/SecureROM | `H_DFU4_CONSUMER_DFU.md`, `MRE_DFU_*`, `NET_SEARCH_SOFT_1227_*` | `0x1227`-Negativ |
| HW/RP2350 | `H-BOOT-007`…`013`, `LUNA-HW-*` | Lab-Plattform |
| UVDM | `UVDM_ARCHITECTURE.md`, `UVDM_RE_00*.md`, … | Host-RE |
| Gate Aug 5 | `TRANSPORT_GATE_PHASE43.md`, `USB_GADGET_*`, `USB_ONBUS_*`, `IPSW_RESTORE_CC_ONLY.md` | CC-only / goOnBus / IPSW |
| Mac | `MAC_USB_AUDIT_001.md` | Host-Integrität |
| Meta | `KNOWLEDGE_INDEX.md`, `RESEARCH_REPORT_FULL.md`, `OPEN_QUESTIONS.md`, `CLAIM_MATRIX.md` | Navigation |
| **Dieser Bericht** | `HOMEPOD_FORENSIC_MASTER_REPORT_001.md` | Master-Referenz |

### 8.2 `artifacts/` (Auswahl)

| Ordner | Zweck |
|--------|-------|
| `live_homepod_20260802/` | Erster CC-only Live-Snapshot |
| `lockdown_phase41/` | Kein Lockdown ohne `0x12B0` |
| `usb_enum_phase42/` | Transport nicht Active |
| `transport_gate_phase43/` | Gate-Dumps |
| `usb_gadget_phase50/` / `usb_onbus_path_phase51/` | KC goOnBus |
| `ipsw_restore_cc_only/` | IPSW≠UVDM |
| `dfuusb_002/` | Perform `0x0606` + Monitor + Screenshot |
| `mac_usb_audit_001/` | Host-Audit |
| `uvdm_*` / `spmi_*` / `ace_*` / `iecs*` / `vdo_*` | UVDM/Ace-Phasen |
| `kernel_*` | Kernel-String/Callgraph-Extrakte |

### 8.3 `evidence/runs/`

Zahlreiche Runs 2026-07-15 … 2026-07-24: Power-Gate, Recovery-Matrix, Restore-DFU-Watch, Coldboot, Lockdown-Sweeps, H-BOOT-003/005, Finder-Einträge, IPSW-Analyse, SecureROM-Watches.

### 8.4 Tools / Scripts / Builds

| Pfad | Beschreibung |
|------|--------------|
| `tools/*.sh`, `*.c`, `*.py` | Gate, DFU-Watch, Recovery, Control Panel, … |
| `scripts/usb_pid_monitor_dfuusb002.sh` | PID-Monitor für dfuusb |
| `research_tool/` | RP2350 Firmware/Platform |
| `vendor/` | usbliter8, pico-sdk, DarkSword, Toolchain |
| `/Users/<USER>/Desktop/macvdmtool` | VDM-CLI; Upstream-Commits + lokale `main.cpp`-Erweiterungen |

### 8.5 Logs / Screenshots

| Pfad | Beschreibung |
|------|--------------|
| `logs/hboot013_cmd_20260722_163946/` | BootedOS Command-Report |
| `screenshots/2026-07-11_recovery_or_finder.png` | Recovery/Finder |
| `artifacts/dfuusb_002/screenshot_perform_ack_185841.png` | Perform ACK |

### 8.6 Git

| Repo | Bemerkung |
|------|-----------|
| `HomePod_Recovery_Research` | **kein** `.git` im Root (Stand Audit) |
| `macvdmtool` | Git; `main` = upstream; lokale Mods uncommitted (`perform`, `dfuusb`, Queries) |

---

## 9. Fehleranalyse — frühester Verlust normalen USB-Verhaltens

| Aussage | Label |
|---------|-------|
| Am **2026-07-24** war Forschungsgerät noch als `0x12B0` in `ioreg` sichtbar | BESTÄTIGT |
| Am **2026-08-02** war Zustand CC-only / kein `0x12B0` | BESTÄTIGT |
| Verlustfenster liegt **zwischen 2026-07-24 und 2026-08-02** | BESTÄTIGT |
| Welche konkrete Aktion (Power, Kabel, Restore, Soft-Exit, physisch, …) den Übergang auslöste | **UNBEKANNT** (nicht in Artefakten protokolliert) |
| macvdmtool-Performs (`0x0106`/`0x0606`) verursachten den Verlust | **NICHT BESTÄTIGT** — Tool erst 2026-08-05; Zustand vorher schon CC-only |
| Performs reparierten den Verlust nicht | BESTÄTIGT |
| Früheste messbare Host-Erscheinung des Fehlers: fehlendes `IOUSBHostDevice` + `TransportsActive=("CC")` | BESTÄTIGT |
| Device-interner Mechanismus (`goOnBus` unterlassen) | INFERENZ (RE + Host-Messung) |

---

## 10. Die 20 wichtigsten technischen Erkenntnisse

1. HomePod mini BootedOS USB-PID ist **`0x12B0`** (Mux + typisch Dual-NCM).  
2. Recovery = **`0x1281`**; RestoreOS = **`0x12AC`**.  
3. SecureROM-DFU **`0x1227`** wurde in diesem Projekt **nie** erreicht.  
4. Soft-EnterRecovery funktioniert nur mit Mux/`0x12B0`-Session.  
5. API-Erfolg ≠ Gerätezustand.  
6. Soft-Exit aus Recovery zu BootedOS ist hier **unbewiesen**; Finder Update/Restore ist belegter Rückweg.  
7. Finder-Restore-Sequenz `0x12B0→0x1281→0x12AC→0x12B0` ist reproduzierbar beobachtet.  
8. AppleUVDM Product **`0x7700`** läuft über **CC**, parallel/ohne USB-Gadget möglich.  
9. CC-only: `TransportsProvisioned` kann USB2/3 listen, `TransportsActive` nur `CC` → kein XHCI-Connect.  
10. Accessory-Flags (`IOAccessoryUSBActive` etc.) ≠ elektrischer Host-Datenlink.  
11. Offizielle AP-IPSW braucht USB-Restore-Kanal; **nicht** UVDM.  
12. PortDFU/`0xF014` ≠ AP-`0x1227`.  
13. Consumer-Mac hat keinen gefundenen privilegierten UVDM-Client; HPM/`macvdmtool` ist der genutzte VDM-Pfad.  
14. Action List/Info/Perform (`0x10`/`0x11`/`0x12`) sind live nutzbar.  
15. `0x0606` und `0x0106` können **ACK**en ohne USB-Enumeration.  
16. `0x4606` Perform → **NAK**.  
17. Soft-Connect-Ziel auf dem Gerät: **`goOnBus`** nach Ace/UFP/`usbDataConnect`.  
18. Referenz-HomePod beweist: Host-Stack kann HomePod-`0x12B0` weiterhin.  
19. `system_profiler SPUSBDataType` kann leer sein trotz ioreg-`0x12B0`.  
20. Orange LED kann trotz `0x12B0` auftreten (Power-Policy/CC), ist kein PID-Beweis.

---

## 11. Offene Baustellen

1. Was geschah zwischen 2026-07-24 und 2026-08-02 am Forschungsgerät?  
2. Läuft der AP noch in audioOS oder antwortet nur Ace/UVDM?  
3. Stellt Power-Cycle + Datenkabel `0x12B0` wieder her?  
4. A/B Kabel/Port Forschung vs Referenz (TransportsActive)?  
5. Live-Mode-String (`DFUf`/`UFP`/ForceOffBus) ohne invasive Mittel?  
6. Wie erreicht `AudioAccessory5,1` jemals `0x1227` (nur MRE/SWD dokumentiert)?  
7. SWD/Pad-Pinout mini (öffentlich fehlend).  
8. Generisches `perform` für weitere IDs (nur mit Freigabe; dry-run zuerst).  
9. Finder-UI vs Mux: Referenzgerät Sidebar-Sichtbarkeit.  
10. Soft-Exit Recovery ohne Finder.  
11. usbliter8 Live (braucht fremdes `0x1227`-Target).  
12. RP2350 Injector Hardware-Bau/Flash am echten Port.

---

## 12. Empfehlungen (priorisiert)

| Prio | Schritt | Erkenntnis | Risiko | Aufwand |
|------|---------|------------|--------|---------|
| 1 | A/B **gleiches Kabel+Port**: Forschung vs Referenz; logge `TransportsActive`, ConnectCount, `idevice_id` | Kabel vs Gerät | sehr niedrig | niedrig |
| 2 | Kontrollierter **Power-Cycle** Forschungsgerät, Datenkabel am Mac, nur beobachten | Re-Entry `goOnBus`? | niedrig | niedrig |
| 3 | Finder-Screenshot parallel zu `idevice_id` (Referenz + Forschung) | UI vs Mux | keines | niedrig |
| 4 | Bei wieder `0x12B0`: **kein** sofortiges Perform; State-Snapshot (H-BOOT-014-Stil) | Goldstandard retten | niedrig | mittel |
| 5 | `perform --dry-run <id>` für unbekannte Listen-IDs (nur Payload-Plan) | Mapping erweitern | niedrig (kein 0x12) | niedrig |
| 6 | Weitere Performs nur nach neuem Gate-Messpunkt | Vermeidet Blind-Repeats | mittel | — |

**Nicht wiederholen:** Power-A/B-Loops, Soft-DFU-Watch ohne neue Hypothese, `0x0606`/`0x0106` ohne Gate-Änderung, `nvram` unter Full Security, IPSW-Flash-Versuche im CC-only-Zustand.

---

## 13. Kritische Selbstprüfung — Widersprüche

| Thema | Aussage A | Aussage B | Auflösung (Stand 2026-08-05) |
|-------|-----------|-----------|------------------------------|
| „macOS 26.6“ | Auftragstext / Verwechslung Host | Host ist **26.2**; **26.6** = Referenz-HomePod OS | Host≠Device; BESTÄTIGT Audit |
| Forschungs-OS | H-BOOT-014: **26.5** | Referenz: **26.6** | Zwei Geräte / Zeitdifferenz |
| TransportsActive H-014 | Phase 4.3: „nicht erfasst“ | Audit misst Active-Mengen live | Kein Messwiderspruch — fehlende Erfassung damals |
| Port-Index | Phase 4.2: oft `@2` | DFUUSB/Gate: `@1` | Gleiches CC-only-Muster, anderer Port |
| Accessory USB Active vs Host | Flags „aktiv“ | TransportsActive nur CC, ConnectCount 0 | Dokumentierte Flag-Spannung; Host-Link fehlt |
| system_profiler | leer | ioreg zeigt `0x12B0` | Tool-Negativ; USB existiert trotzdem |
| API Success | EnterRecovery/Exit RC=0 | Exit ohne BootedOS | Success ≠ Mode |
| `0x0606` Name „DFU USB“ | impliziert USB-DFU | Verhalten: ACK ohne Enum | Name ≠ beobachtete Host-Wirkung |
| macvdmtool `dfu` vs generisches Packing | Mehrwort `{0x106,0x80010000}` | generisch `(info&hi)\|id` | Zwei Payload-Stile im Tool; nicht vermischen |

---

## 14. Anhang — Tabellen

### 14.1 USB-PIDs (VID `0x05AC` sofern USB)

| PID | Kontext | Status |
|-----|---------|--------|
| `0x12B0` | BootedOS HomePod | BESTÄTIGT |
| `0x1281` | Recovery | BESTÄTIGT |
| `0x12AC` | RestoreOS | BESTÄTIGT |
| `0x1227` | SecureROM DFU | NICHT BESTÄTIGT (0 Watch-Treffer) |
| `0x7700` | AppleUVDM Product (CC) | BESTÄTIGT |
| `0xF014` | PortDFU/UARP-Ökosystem | BESTÄTIGT als ≠`0x1227` |
| `0x1290`/`0x12A0` | Host-Personality-Array | in Array BESTÄTIGT; Live-Session HomePod **UNBEKANNT** |

### 14.2 Action IDs

Siehe §5.7.

### 14.3 Payloads (Perform, Live)

Siehe §5.8.

### 14.4 ACK-Varianten (Beispiele)

| Header | Typ | Zu |
|--------|-----|-----|
| `0x05ac8050` | ACK | List `0x10` (erwartet) |
| `0x05ac8051` | ACK | Info `0x11` (Schema) |
| `0x05ac8052` | ACK | Perform `0x12` |
| `0x05ac8092` | NAK | Perform `0x12` |

### 14.5 Geräte

| Name | UDID / Serial | <REDACTED_DEVICE_ID> |
|------|---------------|-------|
| Forschung | `<REDACTED_DEVICE_ID>` | Primärziel; CC-only ab Aug 2 |
| Referenz <DEVICE_NAME> | `<REDACTED_DEVICE_ID>` | Host-Gegenprobe Aug 5 |
| Host Mac | Serial `<HOST_SERIAL_REDACTED>` (system_profiler Audit) | Mac16,12 |

### 14.6 Getestete macvdmtool-Kommandos (Projekt)

| Kommando | Art | Live dokumentiert |
|----------|-----|-------------------|
| `actions` | Query | ja (Format/Reports) |
| `action-info` | Query | ja (`0x0103`, `0x0606`, …) |
| `probe-actions` | Query | implementiert |
| `dfu` | Perform `0x0106` | ja ACK |
| `dfuusb` | Perform `0x0606` | ja ACK |
| `debugusb` | Perform Debug-USB | ja NAK |
| `reboot` / `serial` | Legacy | im Upstream; HomePod-Live begrenzt dokumentiert |
| `perform` / `--dry-run` | generisch | implementiert 2026-08-05; Live-Lauf in diesem Master **nicht** als separates Evidence-File geführt |

### 14.7 macvdmtool-Versionen

| Stand | Hinweis |
|-------|---------|
| Upstream `origin/main` @ `b22ae51` | Basis |
| Lokal Aug 5 | `main.cpp`: DoVDMEx Logging, actions/info/probe, dfuusb, **perform** |
| Binary | `/Users/<USER>/Desktop/macvdmtool/macvdmtool` (nicht system-installiert) |

### 14.8 AppleUVDM / HPM-Kommandos (relevant)

| Kanal | Kommandos / Selektoren | Label |
|-------|------------------------|-------|
| HPM Ace | `LOCK`, `Gaid`, `DBMa`, `VDMs`, `DVEn` | BESTÄTIGT (Tool) |
| UVDMLib | open/close/read/write/stream/params (Selektoren 0–7) | BESTÄTIGT (RE) |
| UVDM UserClient Open | oft `0xe00002c1` / privilege ohne Entitlement | BESTÄTIGT live |

---

## Verweisgraph (Schnellnavigation)

```
Einstieg früher:     docs/KNOWLEDGE_INDEX.md
USB-PID-Kanon:       docs/H-BOOT-004_USB_STATE_REFERENCE.md
Goldstandard Booted: docs/H-BOOT-014_BOOTEDOS_OBSERVATION.md
CC-only Ursache:     docs/USB_ENUM_PHASE42.md + TRANSPORT_GATE_PHASE43.md
goOnBus:             docs/USB_ONBUS_OFFICIAL_PATH.md
IPSW:                docs/IPSW_RESTORE_CC_ONLY.md
Mac OK?:             docs/MAC_USB_AUDIT_001.md
VDM Live:            docs/REPORT_HOMEPOD_MACVDM_PROBE_001.md
                     docs/REPORT_HOMEPOD_DFUUSB_002.md
Dieser Master:       docs/HOMEPOD_FORENSIC_MASTER_REPORT_001.md
```

---

*Ende HOMEPOD-FORENSIC-MASTER-REPORT-001 — nur artefaktgestützt; Lücken als UNBEKANNT belassen.*
