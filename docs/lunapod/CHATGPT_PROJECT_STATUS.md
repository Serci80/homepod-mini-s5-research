# LunaPod / HomePod mini — vollständiger Projektstatus für ChatGPT

**Dokumenttyp:** Handoff-Bericht (ohne Vorwissen verständlich)  
**Stand:** 2026-07-12 (~15:00 CEST)  
**Arbeitsverzeichnis:** `/Users/<USER>/Desktop/LunaPod_Export`  
**Gerät:** HomePod mini · ProductType `AudioAccessory5,1` · Hardware `B520AP` · CPID `0x8006` · BDID `0x22`  
**ECID:** `<REDACTED_DEVICE_ID>` · UDID: `<REDACTED_DEVICE_ID>`  
**Aktueller Anzeigename (AirPlay):** „<DEVICE_NAME>“ · Hostname: `<DEVICE_NAME>-F434F0779F9A.local`  
**Frühere Namen:** „<REDACTED_NAME>“, kurz nach Restore „HomePod“, Home-App-Setup wieder „<DEVICE_NAME>“

---

## 0. Projektziel in einem Satz

**LunaPod** erforscht den HomePod mini (`AudioAccessory5,1`) über **lesende** USB-/Netzwerk-/Host-Analyse (Lockdown, Bonjour, MobileDevice/Restore-Stack), dokumentiert Boot-/Restore-Zustände und bereitet optional Hardware-Forschung (RP2350/usbliter8) vor — **ohne** ungefragte Exploits, Pairing-Brute-Force oder destruktive Aktionen.

### Harte Regeln (immer einhalten)

| Erlaubt | Verboten (ohne explizite User-Freigabe) |
|---------|----------------------------------------|
| Lesende Diagnosen, Inventare, Traces | Exploits / Exploit-PoCs / Angriffe |
| Dokumentieren, Kartieren | Firmware-Upload ohne Auftrag |
| Passiver Netzwerk-Scan im eigenen LAN | Brute-Force, Paketmanipulation |
| Explizit freigegebene Einzelaktionen (z. B. EnterRecovery, Restore) | Annehmen „HomePod = Apple TV“ |
| Antworten an User: **Deutsch** | Commits ohne User-Anfrage |

---

## 1. Aktueller Stand (2026-07-12)

### 1.1 Gerätezustand

| Feld | Wert | Beleg |
|------|------|-------|
| USB-Modus | **BootedOS** · PID **`0x12B0`** (4784) · Product „HomePod“ | Post-Restore-Check 2026-07-12 ~00:18 |
| CoreDevice | `available (paired)` | `devicectl list devices` |
| WLAN IPv4 | **`<PRIVATE_IP>`** | Bonjour + ARP |
| MAC | **`<MAC_ADDRESS>`** | ARP; Hostname-Suffix `F434F0779F9A` |
| audioOS | **26.5** · AirTunes/srcvers **950.7.1** | AirPlay TXT 2026-07-12 |
| Bonjour AirPlay | **„<DEVICE_NAME>“** · `model=AudioAccessory5,1` | Netzwerk-Probe |
| Nicht verwechseln | AirPlay **„<DEVICE_NAME>“** = **Apple TV** `AppleTV14,1` · IP **`<PRIVATE_IP>`** | TXT `model=AppleTV14,1` |

### 1.2 Was zuletzt passiert ist (11.–12.07.2026)

1. Statische/Runtime-Analyse PutIntoDFU → **No-Op ohne MRE**.
2. EnterRecovery-Test → Gerät in **Recovery `0x1281`** gefangen.
3. Software-Exit (`SetAutoBoot`+`Reboot`, irecovery) → **blieb Recovery**.
4. Finder zeigte Gerät nicht → ECID in `iOSDevicesExcludedFromSidebar`.
5. Finder-Update: Fehler **2006** (USB iBoot-Send), dann zweiter Versuch → **RestoreOS `0x12AC`** → Erfolg → **BootedOS**.
6. Neu-Einrichtung in Home-App als „<DEVICE_NAME>“; AirPlay bleibt oft „<DEVICE_NAME>“.
7. Netzwerk-Probe 2026-07-12: Mini eindeutig **`AudioAccessory5,1` @ <PRIVATE_IP>**.

### 1.3 Projektphasen (Überblick)

| Phase | Thema | Status |
|-------|-------|--------|
| 1–2 | USB/Mux, Lockdown, Remoted/RSD | weitgehend kartiert |
| 3–4 | Open Doors (Image Mounter, installation_proxy, Notifications) | Soft-Kanäle weitgehend geschlossen |
| IPSW / Host-Restore-SM | Bundle + MobileDevice/AMP | dokumentiert |
| DFU / MRE | Consumer-Mac PutIntoDFU | **confirmed_noop_without_MRE** |
| Recovery Runtime | EnterRecovery + Exit + Finder-Restore | Exit nur via Restore belegt |
| Netzwerk | Bonjour/Ports | Mini eindeutig; kein Mic-Dienst öffentlich |
| Hardware/Teardown | Platinen-Inventar (passiv) | dokumentiert; kein Öffnen am Gerät |
| RP2350 „Rammbock“ | usbliter8 | **gesperrt** bis DFU belegt |

---

## 2. Geräte-Identität (kanonisch)

```
ProductType:     AudioAccessory5,1
DeviceClass:     AudioAccessory
HardwareModel:   B520AP / b520ap
ChipID / CPID:   32774 / 0x8006   (Apple T8006 / S5-SiP Familie)
BoardId / BDID:  34 / 0x22
ECID:            <REDACTED_DEVICE_ID>
UDID:            <REDACTED_DEVICE_ID>
CoreDevice UUID: <UUID>
Seriennr. (USB): H0KFT14GPQ1H   (in öffentlichen Docs oft schwärzen)
```

**Firmware-Referenz-IPSW:** `AudioAccessory5,1_26.5_23L471_Restore.ipsw`  
SHA1: `41d5c0b9cee06eb7f78b3ad05542b35699397d89`  
Metadaten: `exports/ipsw_AudioAccessory5,1_23L471/`

---

## 3. Architektur

### 3.1 SoC / Board (öffentlich + Host-Belege)

| Komponente | Befund | Stufe |
|------------|--------|-------|
| Application Processor | T8006 (`0x8006`), SiP verwandt mit Watch S5 | [OK] Wiki + ChipID |
| Board | B520AP | [OK] |
| RAM / NAND (Teardown) | ~1 GB LPDDR · ~32 GB NAND im SiP | [~] TechInsights |
| USB | USB-C am Netzteil/Kabelpfad; Consumer: Multiplexor + NCM in BootedOS | [OK] ioreg |
| Debug SWD | Apple **externe** Fixtures (Gorilla/Kong/…) — **nicht** PCB-Labels | [OK] MRE-Analyse |
| Gen1 HomePod Bottom-Pogo | gilt **nicht** für mini | [−] ausgeschlossen |

Details: `docs/luna_board_inventory.md`, `docs/MRE_DFU_INFRASTRUCTURE_ANALYSIS.md`

### 3.2 USB-Zustände (beobachtet)

| Modus | VID:PID | Dez | Product String | Beobachtung |
|-------|---------|-----|----------------|-------------|
| **BootedOS** | `0x05AC:0x12B0` | 4784 | HomePod | Normalbetrieb, Mux+NCM, Lockdown |
| **Recovery** | `0x05AC:0x1281` | 4737 | Apple Mobile Device (Recovery Mode) | irecovery MODE=Recovery; CoreDevice unavailable |
| **RestoreOS** | `0x05AC:0x12AC` | 4780 | HomePod | Nur während Finder-Restore/Flash |
| **DFU** | — | — | — | **Nie beobachtet** auf diesem Gerät |

Quellen: `docs/STARTING_STATE_AND_USB_IDS.md`, `docs/HOMEPOD_MINI_RECOVERY_CONFIRMED.md`, Traces unter `exports/recovery_trace_*`

### 3.3 Boot- / Restore-Kette (Host + Gerät)

```
BootedOS (0x12B0)
    │
    ├─[A] AMDeviceEnterRecovery (Lockdown) ──► Recovery (0x1281)
    │         (1× getestet 2026-07-11; bleibt in Recovery ohne Restore)
    │
    └─[A] Finder „Aktualisieren/Wiederherstellen“
              │
              ▼
         Recovery (Proxy / kurz absent)
              │
              ▼
         RestoreOS (0x12AC)  ← Flash / Ramdisk-Phase
              │
              ▼
         BootedOS (0x12B0)

PutIntoDFU auf Consumer-Mac:
  AMRestorableDevicePutIntoDFU → RC=0, aber MREPutIntoDFU=NULL → No-Op
  (kein DFU-USB)
```

**IPSW-Inhalt (kurz):**

- Identities: Erase / Upgrade / Recovery Customer  
- OS: AEA-verschlüsseltes APFS; Recovery: kleineres AEA  
- DFU-Dateien: `Firmware/dfu/` iBSS/iBEC vorhanden  
- Personalization: Rules inkl. `ApInRomDFU`; keine ApNonce-Literale in Plists  

→ `docs/IPSW_ANALYSIS.md`

### 3.4 Host-Software-Stack (macOS)

```
Finder / com.apple.amp.devicesui
        │
        ▼
AMPDevicesAgent  ──► AMRestorableDeviceRestore / EnterRecovery / SetAutoBoot+Reboot
        │
        ▼
MobileDevice.framework
  • AMDevice* (Lockdown über usbmux)
  • AMRecoveryModeDevice*
  • AMRestorableDevice* / State Machine
  • PutIntoDFU → optional MRE (libMobileRestoreInternalExtensions) — Consumer: fehlt
        │
        ▼
usbmuxd / IOUSB
```

Orchestrator-Doku: `docs/RESTORE_ORCHESTRATOR_DECISION_ANALYSIS.md`, `docs/HOST_TRANSITION_API_ANALYSIS.md`

### 3.5 Software-Dienste auf dem Gerät (BootedOS)

| Kanal | Inhalt | Status |
|-------|--------|--------|
| usbmux / Lockdown | Domains, GetValue | 57/57 Domains OK (Phase 4) |
| NCM + RSD | Remoted, remotectl | inventarisiert; viele Helos exit≠0 |
| AirPlay/RAOP | TCP 7000 (+ 5000/7100) | Audio **Empfang** |
| Companion-Link | TCP 49153 | sichtbar; `rpMd=AudioAccessory5,1` |
| HAP | dynamischer Port (z. B. 65204) | HomePodSensor |
| Port 62078 | Lockdown-artig über usbmux/NCM-Kontext | WLAN ohne Pairing nicht nutzbar |
| Mikrofon-Stream | — | **nicht** als öffentlicher Netz-Dienst |

### 3.6 OTA / Firmware

- Offizieller Pfad: Apple CDN IPSW + Finder/AMP Restore (Personalization am Host).  
- OTA-Internals der Home-App **nicht** tief reverse-engineert.  
- Nach erfolgreichem Update 2026-07-12: weiterhin **26.5** / srcvers **950.7.1**.

### 3.7 Microcontroller / Luna-Hardware (geplant)

| Element | Rolle | Status |
|---------|-------|--------|
| RP2350 + usbliter8 | USB SecureROM „Rammbock“-Pfad | Repo unter `hardware/usbliter8/`; **nicht** am Gerät ausgeführt |
| Voraussetzung | nachweisbarer DFU (oder klarer Target-Modus) + `irecovery -q` | DFU-PID HomePod **offen** |
| Risiko | CPID `0x8006` nicht in öffentlicher usbliter8-Geräteliste | Erfolg unbekannt |

→ `docs/roadmap_rp2350_rammbock.md`, `docs/phase4_luna_hardware_research.md`

---

## 4. Bestätigte Erkenntnisse (Kurzliste)

1. **USB-PIDs** BootedOS `0x12B0`, Recovery `0x1281`, RestoreOS `0x12AC` — für dieses Gerät belegt.  
2. **EnterRecovery** funktioniert einmalig über Lockdown (`AMDeviceEnterRecovery` = success).  
3. **Recovery-Exit** nur zuverlässig über **Finder-Software-Update/Restore**, nicht über `SetAutoBoot(true)+Reboot` / irecovery allein.  
4. **`AMRestorableDevicePutIntoDFU`** auf Consumer-macOS = **No-Op** (`confirmed_noop_without_MRE`).  
5. **MRE** / Gorilla/Kong = externe Manufacturing/Service-Fixtures, nicht PutIntoDFU-Backend für Consumer-USB.  
6. **Mercury** = Remote Pairing/XPC — parallel, nicht PutIntoDFU-Kette.  
7. **IPSW** enthält DFU-Binaries und AEA-OS; kein USB-PID in Manifesten.  
8. **file_relay** liefert auf diesem HomePod keine verwertbaren Payloads (0 Bytes / Reset).  
9. **installation_proxy**: Browse/Lookup OK; Install-Pipeline bis Preflight; Hard-Stop Signatur.  
10. **Netzwerk:** Mini = `<DEVICE_NAME>` / `AudioAccessory5,1` / `<PRIVATE_IP>`; Apple TV = `<DEVICE_NAME>` / `AppleTV14,1` / `<PRIVATE_IP>`.  
11. **Finder-Sidebar:** ECID kann in `iOSDevicesExcludedFromSidebar` landen → Gerät „unsichtbar“.  
12. **Restore-Fehler 2006** = USB `DeviceRequest`/iBoot-Send-Fehler (`0xe00002ed`), Retry möglich.

---

## 5. Getestete Methoden und Ergebnisse

| Methode | Ergebnis |
|---------|----------|
| `ioreg` / system_profiler USB | BootedOS/Recovery/RestoreOS unterscheidbar |
| `irecovery -q/-m` | Nur in Recovery; BootedOS: unable to connect |
| Lockdown Domain Sweep | 57 Domains OK |
| GetValue / NANDInfo Tools | Inventare; Diff-Tools vorhanden |
| file_relay / CrashReporter | leer / unbrauchbar |
| notification_proxy | rename/reboot Events; USB reconnect 0 Relay |
| installation_proxy browse/inspect | System-Apps lesbar |
| AFC staging integrity | Upload-Integrität Host↔Device OK (Staging) |
| remotectl / RSD hello | teils inventarisiert; SecureStart/Helos oft FAIL |
| `AMDeviceEnterRecovery` | success → Recovery `0x1281` |
| `AMRecoveryModeDeviceSetAutoBoot(true)+Reboot` | RC=0, bleibt Recovery |
| irecovery `setenv/saveenv/reboot/go/-n` | bleibt Recovery |
| `AMRestorableDevicePutIntoDFU` | RC=0, No-Op ohne MRE |
| Finder Aktualisieren | Erfolg (einmal 2006, dann OK) |
| Stromzyklus ohne Mac | befreit nicht aus Recovery-Schleife nach EnterRecovery |
| Bonjour + nmap Top-300 (nur Mini-IP) | AirPlay/Companion/HAP/Ports kartiert |
| DFU Hulk Sweep (Touch/Power) | kein DFU-PID erzeugt |

---

## 6. Sicher ausgeschlossen

| Annahme | Status |
|---------|--------|
| PID `0x12B0` = Recovery | **falsch** — BootedOS |
| PutIntoDFU auf Consumer-Mac schaltet HomePod in DFU | **falsch** — No-Op ohne MRE |
| Gorilla/Kong = Silkscreen auf mini-PCB | **falsch** — externe Fixtures |
| Gen1-homepwn-Pogo = mini | **falsch** |
| AirPlay „<DEVICE_NAME>“ = HomePod mini | **falsch** — Apple TV `AppleTV14,1` |
| Öffentlicher Mikrofon-TCP-Dienst | **nicht gefunden** |
| WLAN-Port 62078 als Shell | **nicht** — kein Login-Pfad ohne Pairing |
| Software-Exit Recovery ohne Restore (bisherige APIs) | **nicht belegt / fehlgeschlagen** |

---

## 7. Offene Hypothesen

| ID | Hypothese | Status |
|----|-----------|--------|
| H1 | HomePod mini kann überhaupt sichtbares USB-DFU (`0x122x`) erreichen | **offen** |
| H2 | Factory-MRE + SWD-Fixture kann PutIntoDFU echt machen | plausibel, nicht testbar hier |
| H3 | Recovery nach EnterRecovery setzt NVRAM so, dass nur Restore heilt | **[~]** konsistent mit Tests |
| H4 | Companion-Link 49153 ist interessanter Soft-Einstieg als HAP | **offen** (nur passiv) |
| H5 | usbliter8 gegen `0x8006` könnte greifen | **unbekannt** / gesperrt |
| H6 | UART/SWD-Pads existieren auf mini-PCB | **[?]** Teardown, nicht gemessen |

---

## 8. Ausstehende Experimente (priorisiert)

1. **Passiv:** AirPlay-`features`-Bitfeld dokumentieren; Companion nur sniffen (kein Pairing).  
2. **Bei USB:** erneutes Lockdown-/Property-Inventar nach Restore (Diff zu Pre-Recovery).  
3. **Optional User:** WLAN-/Home-App-Notification-Szenarien abschließen.  
4. **Nicht** ohne Freigabe: erneutes EnterRecovery, Erase-Restore, DFU-Zwang, RP2350 am Gerät.  
5. **Hardware-Vorbereitung parallel:** RP2350 Board flashen **ohne** HomePod (Idle-Test).  
6. **Dokumentation:** diesen Handoff aktuell halten nach jedem Runtime-Lauf.

---

## 9. Wichtige Logs und Interpretation

| Pfad | Interpretation |
|------|----------------|
| `exports/enter_recovery_runtime_20260711_151635/` | EnterRecovery RC=0; Gerät → Recovery |
| `exports/recovery_trace_20260711_151636/` | Parallel-Trace EnterRecovery |
| `exports/recovery_trace_20260711_142207/` | Erfolgreicher Finder-Restore früher; PIDs `12B0→12AC→12B0` |
| `exports/put_into_dfu_runtime_20260711_181047/` | PutIntoDFU No-Op; PID blieb `0x1281` |
| `exports/ipsw_AudioAccessory5,1_23L471/` | IPSW-Metadaten/Plists |
| `exports/host_transition_api/`, `restore_orchestrator/`, `host_state_machine/` | Strings/nm Host-Analyse |
| `~/Desktop/homepod_network_probe_20260712_145408/` | Bonjour+ARP+nmap Mini-Identität |
| Unified logs AMPDevicesAgent | Restore 2006 = `_sendiBootFirmwareToDevice`; Success = „Restore was successful“ |
| Finder Pref `iOSDevicesExcludedFromSidebar` | Enthielt ECID → Sidebar unsichtbar |

---

## 10. Chronologische Meilensteine

| Datum | Meilenstein |
|-------|-------------|
| 2026-07-10 | Erste USB-Diagnose; Lockdown/Open-Doors-Kampagne; file_relay tot; IPSW-Analyse; Phase-4 Status |
| 2026-07-10 | DFU-Hulk-Sweep; Remoted/RSD/NCM-Docs; Board-Research-Start |
| 2026-07-11 | StartingState/USB-IDs; Host Transition APIs; Restore-Orchestrator; EnterRecovery Runtime |
| 2026-07-11 | PutIntoDFU Runtime → **confirmed_noop_without_MRE**; MRE/Mercury/SWD-Doku |
| 2026-07-11 | Netzwerk-Scan; Port-62078-Identifikation; Platinen-Inventar |
| 2026-07-11→12 | Recovery-Exit-Versuche fail; Finder-Fix; Restore 2006 dann Erfolg → BootedOS |
| 2026-07-12 | Netzwerk-Probe: Mini eindeutig vs. Apple TV |

---

## 11. Dateien, Skripte, Tools

### 11.1 Kerndokumente (Restore/DFU/Host)

- `docs/IPSW_ANALYSIS.md`
- `docs/STARTING_STATE_AND_USB_IDS.md`
- `docs/HOST_TRANSITION_API_ANALYSIS.md`
- `docs/HOST_STATE_MACHINE_ANALYSIS.md`
- `docs/RESTORE_ORCHESTRATOR_DECISION_ANALYSIS.md`
- `docs/RESTORE_PATH_ANALYSIS.md`
- `docs/ENTER_RECOVERY_AUDIOACCESSORY_ANALYSIS.md`
- `docs/HOMEPOD_MINI_RECOVERY_CONFIRMED.md`
- `docs/DFU_PATH_PREFLIGHT_ANALYSIS.md`
- `docs/DFU_PUTINTO_RUNTIME_TEST.md`
- `docs/MRE_DFU_INFRASTRUCTURE_ANALYSIS.md`
- `docs/RESTORABLE_CALLBACK_ABI.md`
- `docs/CHATGPT_PROJECT_STATUS.md` ← dieses Dokument

### 11.2 Netzwerk / USB Soft-Stack

- `docs/homepod_network_scan_report.md`
- `docs/HOMEPOD_NETWORK_SERVICE_IDENTIFICATION.md`
- `docs/homepod_bonjour_report.md`
- `docs/homepod_ncm_report.md`
- `docs/pid_12b0_architecture.md`
- `docs/homepod_usb_service_map.md`
- `docs/usb_interface_report.md`
- `docs/luna_board_inventory.md`

### 11.3 Lockdown / Open Doors

- `docs/homepod_lockdown_*.md`, `docs/lockdown_domain_*.md`
- `docs/installation_proxy_*.md`, `docs/mobile_image_mounter_*.md`
- `docs/phase4_open_doors_status.md`, `docs/open_doors_strategy.md`
- `docs/file_relay_abgeschlossen.md`, `docs/ddi_service_map.md`

### 11.4 Runtime-Tools (Auswahl `tools/`)

| Tool | Zweck |
|------|-------|
| `enter_recovery_once.c` | Einmal EnterRecovery |
| `exit_recovery_once.c` | SetAutoBoot+Reboot |
| `put_into_dfu_once.c` / `put_into_dfu_phase2.c` | PutIntoDFU Runtime |
| `restorable_listen_only.c` | Nur Restorable-Events |
| `restorable_callback_abi_probe.c` | ABI-Probe |
| `lockdown_getvalue_live.c` | Live GetValue |
| `lockdown_domain_sweep.c` | Domain-Sweep |
| `property_inventory_probe.c` | Property-Inventar |
| diverse `installation_proxy_*.c`, `*_probe.c` | Soft-Service-Probes |
| `run_*_campaign.sh`, `run_*_scenario.sh` | Orchestrierung |
| `watch_homepod_usb_mode.sh` | USB-Mode watch |

Weitere: siehe Verzeichnislisting `tools/` (~80+ Quellen/Skripte).

### 11.5 Exports / Artefakte

- `exports/enter_recovery_runtime_*`, `recovery_trace_*`, `put_into_dfu_runtime_*`
- `exports/ipsw_AudioAccessory5,1_23L471/`
- `exports/network_scan_20260711/`, `network_service_id_20260711/`
- `exports/host_*`, `restore_orchestrator/`
- Desktop: `~/Desktop/homepod_network_probe_20260712_145408/`

### 11.6 Hardware

- `hardware/usbliter8/` (+ README) — Vorbereitungs-Clone/Scripts, kein Geräte-Lauf

---

## 12. Empfehlungen für die nächsten Schritte

### Sofort (sicher, passiv)

1. Weiterhin **Apple TV „<DEVICE_NAME>“** und **Mini „<DEVICE_NAME>“** getrennt halten.  
2. Bei Bedarf: Diff Lockdown/Property **jetzt (post-restore)** vs. ältere Inventare.  
3. Companion/HAP nur **passiv** weiter kartieren.

### Kurzfristig (nur mit User-OK)

4. Kein EnterRecovery „zum Spaß“ — Exit ist schmerzhaft.  
5. Falls wieder Recovery: zuerst Sidebar-ECID prüfen, USB stabil, dann Finder **Aktualisieren**.

### Mittelfristig (Hardware-Linie)

6. RP2350 Idle-Build **ohne** HomePod.  
7. Rammbock erst wenn DFU-USB **positiv** beobachtet oder User Risiko akzeptiert.

### Nicht tun

- PutIntoDFU erneut erwarten als echten DFU-Schalter auf Consumer-Mac.  
- Gen1-homepwn-Pinout auf mini anwenden.  
- Exploits/PoCs schreiben oder ausführen.

---

## 13. Schnell-Checkliste für den nächsten Agenten

```
[ ] Workspace: /Users/<USER>/Desktop/LunaPod_Export
[ ] User-Sprache: Deutsch
[ ] Gerät: AudioAccessory5,1 / ECID <REDACTED_DEVICE_ID>
[ ] Aktuell erwartet: BootedOS 0x12B0, WLAN <PRIVATE_IP>, AirPlay „<DEVICE_NAME>“
[ ] Apple TV: „<DEVICE_NAME>“ / AppleTV14,1 / <PRIVATE_IP> — NICHT der Mini
[ ] PutIntoDFU: confirmed_noop_without_MRE
[ ] Recovery-Exit ohne Restore: bisher FAIL
[ ] DFU-USB: nie beobachtet
[ ] Vor destruktiven Aktionen: explizite User-Freigabe
[ ] Dieser Bericht: docs/CHATGPT_PROJECT_STATUS.md
```

---

*Ende Handoff. Bei Widerspruch zwischen diesem Dokument und neuerem Runtime-Log gewinnt das neuere Log — und sollte hier nachgezogen werden.*
