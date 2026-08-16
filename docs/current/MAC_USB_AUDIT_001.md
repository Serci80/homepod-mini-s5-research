# MAC-USB-AUDIT-001

**Datum:** 2026-08-05 ~21:06–21:20 CEST  
**Host:** MacBook Air M4 (`Mac16,12`)  
**Scope:** Nur Analyse — keine Systemänderungen, keine HomePod-Kommandos (kein UVDM Perform, kein Restore).  
**Artefakte:** `artifacts/mac_usb_audit_001/`

Label-Legende: **FAKT** = direkt gemessen/gelesen · **INFERENZ** = logisch aus Fakten · **HYPOTHESE** = unbewiesen · **FEHLEND** = nicht geprüft.

---

## Kurz-Verdict

Am Mac ist **kein dauerhafter, durch die Forschung verursachter Bruch** des USB-/Finder-Stacks nachweisbar. SIP an, keine `boot-args`, Apple-USB-Kexts geladen, `usbmuxd` läuft aus Stock-Pfad. Live (nach Reboot 21:06) enumeriert ein **anderer** HomePod mini als `0x12B0` mit aktivem USB2-Transport und erfolgreichem `idevice_id`/`ideviceinfo`.

Das Forschungsgerät (`…0018C328…`) und das Live-Gerät (`…<REDACTED_DEVICE_ID>…`, Name „Unterhaltungszimmer“, audioOS **26.6**) sind **verschiedene Units**.

---

## 1. Systemintegrität

| Prüfpunkt | Ergebnis | Label |
|-----------|----------|-------|
| SIP | `enabled` | **FAKT** |
| `nvram boot-args` | Variable nicht gesetzt (`data was not found`) | **FAKT** |
| `kern.bootargs` | leer | **FAKT** |
| Gatekeeper / `spctl` | `assessments enabled` | **FAKT** |
| OS | macOS **26.2** (Build **25C56**), Darwin 25.2.0 | **FAKT** |
| Boot Mode | Normal; Secure Virtual Memory Enabled | **FAKT** |
| Letzter Boot | 2026-08-05 21:06:01 | **FAKT** |

**Hinweis Auftragstext „macOS 26.6“:** Der **Mac** läuft 26.2. Die Zahl **26.6** erscheint live als **HomePod**-`ProductVersion` (audioOS) des aktuell gesteckten Geräts — **FAKT**. Kein Beleg, dass der Host „26.6“ ist.

Früherer Versuch `sudo nvram boot-args="uvdmlog=7"`: **fehlgeschlagen** mit `not permitted` bei SIP enabled (`artifacts/uvdmlog_blocker_phase/REPORT.md`) — **FAKT**. Kein Beleg, dass SIP jemals deaktiviert wurde.

---

## 2. USB-Stack

| Komponente | Status | Label |
|------------|--------|-------|
| `IOUSBHostFamily` | geladen | **FAKT** |
| `AppleUSBXHCI` / `AppleSynopsysUSBXHCI` / `AppleSynopsysUSB40XHCI` | geladen | **FAKT** |
| `AppleTypeCPhy` / `AppleT8132TypeCPhy` / `AppleTypeCRetimer` | geladen | **FAKT** |
| `AppleUSBHostiOSDevice` | geladen | **FAKT** |
| `AppleUSBHostCompositeDevice`, Hub, CDC/NCM, PacketFilter | geladen | **FAKT** |
| `AppleHPM`, `AppleUVDM`, `AppleUVDMDriver` | geladen | **FAKT** |
| `IOAccessoryManager` | geladen | **FAKT** |
| Drittanbieter-**Kexts** geladen | keine (außer Apple) in `kmutil showloaded`-Filter | **FAKT** |
| `/Library/Extensions` | HighPointIOP / HighPointRR vorhanden, **nicht** geladen | **FAKT** |
| Stock-Binaries `MobileDevice` / `usbmuxd` | mtime 2026-02-25, Apple codesign, TeamIdentifier not set (Apple system) | **FAKT** |

Kein Hinweis auf Ersetzen/Deaktivieren von `IOUSBHostFamily`, `AppleUSBHost*`, `AppleUSBXHCI`, `AppleTypeC*`, Mux-Pfad.

---

## 3. LaunchDaemons / Agents

| Item | Ergebnis | Label |
|------|----------|-------|
| `com.apple.usbmuxd` | **running**; Plist unter `/Library/Apple/System/Library/LaunchDaemons/`; Program = Stock-`usbmuxd -launchd` | **FAKT** |
| USB/Mobile in `launchctl print-disabled system` | keine Treffer (disabled u. a. nur `CSCSupportd`, `mdmclient…`, `ftpd`) | **FAKT** |
| Fremde Daemons | Adobe, Microsoft, Mullvad — nicht USB-Apple-Stack | **FAKT** |
| User Agents | Proton Bridge, Google Updater, Homebrew ollama | **FAKT** |

Kein `launchctl bootout/disable` gegen usbmux/MobileDevice nachweisbar in Repo-Artefakten.

---

## 4. DriverKit / Extensions

| Extension | State | Label |
|-----------|-------|-------|
| `com.silabs.cp210x` | activated enabled | **FAKT** |
| `cn.wch.CH34xVCPDriver` | activated **waiting for user** | **FAKT** |

Beide sind **UART-USB-Serial**-Dexts (Lab-Hardware), nicht der Apple iOS/HomePod-Mux-Pfad.  
**INFERENZ:** Unwahrscheinlich als Ursache fehlender HomePod-Finder-Einträge.  
**FEHLEND:** Ob CH34x „waiting for user“ jemals USB-Enumeration anderer Geräte beeinflusste (kein Messbeleg).

---

## 5. Git- / Code-Analyse

### macvdmtool (`/Users/<USER>/Desktop/macvdmtool`)

| Fakt | Label |
|------|-------|
| Branch `main` = `origin/main`; lokale Änderungen nur `main.cpp` (+ Reports/Backup/Object) | **FAKT** |
| Binary nur unter Desktop; **nicht** in `/usr/local/bin` oder PATH | **FAKT** |
| `make install` existiert (Upstream), installiert nach `$(PREFIX)/bin` — **wurde hier nicht ausgeführt** (kein Binary dort) | **FAKT** / **INFERENZ** |
| Codepfad: IOKit + `AppleHPMLib` UserClient (VDM) — kein Schreiben in `/System`, kein `csrutil`/`nvram`/`kmutil`/`launchctl` | **FAKT** |
| Upstream-README (historisch) erwähnt `kmutil` zum Entfernen von `AppleSerialShim` auf Monterey/Ventura — auf diesem Host **nicht** angewendet; README sagt Update auf neuere macOS | **FAKT** |

### HomePod_Recovery_Research

| Fakt | Label |
|------|-------|
| Kein `.git` im Projektroot | **FAKT** |
| Skripte/`cp` schreiben in Workspace-`artifacts`/`logs`, nicht nach `/System` | **FAKT** (Stichprobe) |
| Erwähnungen von `nvram`/`csrutil`/`kmutil` in Docs = geplante/fehlgeschlagene Diagnose, nicht erfolgreiche Systemmod | **FAKT** |
| Shell-History des Users: in diesem Audit **nicht** ausgewertet (**FEHLEND** — Tool-Freigabe blockiert) | **FEHLEND** |

Gefährliche Ops (`sudo cp` Systempfade, `install_name_tool`, `codesign` auf System, `csrutil`, erfolgreiches `nvram`, `kmutil configure-boot`, `kextload`, `launchctl disable/bootout`): **in den geprüften Repo-Quellen kein erfolgreicher Einsatz nachgewiesen**.

---

## 6. Finder / MobileDevice

| Prüfpunkt | Ergebnis | Label |
|-----------|----------|-------|
| `usbmuxd` Prozess | läuft als `_usbmuxd` | **FAKT** |
| Socket | `/var/run/usbmuxd` vorhanden | **FAKT** |
| `idevice_id -l` | `<REDACTED_DEVICE_ID>` | **FAKT** |
| `ideviceinfo` | `Unterhaltungszimmer`, `AudioAccessory5,1`, audioOS **26.6**, B520AP | **FAKT** |
| Finder Sidebar-Exclude | `iOSDevicesExcludedFromSidebar = ()` (leer) | **FAKT** |
| AMPDevicesAgent Prefs | unkritische Update-Queue-Keys | **FAKT** |
| Crashlogs 14d | kein usbmux/MobileDevice-Crash; ein **AMPDevicesAgent disk-writes**-Diag 2026-07-31 (kein Crash) | **FAKT** |
| `/var/db/lockdown` Listing | Permission denied in dieser Session | **FEHLEND** (Inhalt) |

**FAKT:** Mux + Lockdown-GetValue funktionieren live für das gesteckte Gerät.  
**FEHLEND:** Ob Finder die Sidebar-Zeile **sichtbar** zeigt (UI nicht in diesem Audit geöffnet).

---

## 7. USB-Enumeration — Host vs. Kabel vs. Gerät

### Live-Snapshot (dieser Audit)

| Merkmal | Wert | Label |
|---------|------|-------|
| Apple `IOUSBHostDevice` | 1× `0x12B0` HomePod | **FAKT** |
| USB Serial | `<REDACTED_DEVICE_ID>` | **FAKT** |
| `TransportsActive` Mengen u. a. | `CC` allein **und** `CC","USB2"` | **FAKT** |
| `TransportsProvisioned` | `CC","USB3","USB2"` | **FAKT** |
| `kPortStatConnectCount` | enthält **1** (und Nullen anderer Ports) | **FAKT** |
| AppleUVDM im Registry | ja | **FAKT** |

### Abgleich Forschungsgerät

| Unit | UDID / Serial | <REDACTED_DEVICE_ID> belegter Zustand |
|------|---------------|---------------------------|
| Forschung (H-BOOT-014) | `<REDACTED_DEVICE_ID>` | 2026-07-22/24: `0x12B0`; ab 2026-08-02: CC-only `0x7700` |
| Live jetzt | `<REDACTED_DEVICE_ID>` („Unterhaltungszimmer“) | `0x12B0` + Mux OK |

### Zu den Audit-Fragen

| Frage | Antwort | Label |
|-------|---------|-------|
| Warum erscheint ein fabrikneuer mini „auch nicht“ im Finder? | Live **tut** dieses zweite Gerät (oder ein anderes Nicht-Forschungsgerät) per USB/`idevice_*` erscheinen. Eine pauschale Host-Blindheit ist damit **widerlegt**. Falls Finder-UI trotzdem leer wirkte: **FEHLEND** (UI); mögliche UI-/Pairing-Verwirrung **HYPOTHESE**. | gemischt |
| Hostproblem? | Für den aktuellen Port/Stack: **nein** (Enum + Mux + Lockdown). Historisches CC-only am Forschungsgerät war geräte-/linkseitig (Phase 4.2/4.3), nicht „usbmux tot“. | **FAKT** / **INFERENZ** |
| Kabelproblem? | Als **alleinige** globale Ursache unwahrscheinlich, solange dasselbe Setup jetzt `0x12B0` liefert. Kabel kann trotzdem **geräteabhängig** oder zeitweise defekt sein. | **INFERENZ** |
| Portproblem? | Ein Port zeigt ConnectCount≥1 und USB2 active — **kein** totaler Port-Tod. | **FAKT** |
| Wurde „macOS 26.6“ geändert? | Host ist **26.2**; keine Belege für Kernel-/MobileDevice-Patch durch die Forschung. 26.6 = HomePod-OS des Live-Geräts. | **FAKT** |

---

## 8. Abschluss

### A) Nachgewiesene Fakten

1. SIP enabled; keine Custom-`boot-args`.  
2. Apple USB/Type-C/HPM/UVDM-Stack geladen; `usbmuxd` Stock und running.  
3. `macvdmtool` nur lokal; nicht systemweit installiert; ändert keine Systempfade.  
4. Dokumentierter `nvram`-Versuch schlug fehl (`not permitted`).  
5. Live nach Reboot: anderer HomePod mini = `0x12B0` + Mux + Lockdown.  
6. Forschungs-UDID ≠ Live-UDID.  
7. Host-OS 26.2 (25C56), nicht 26.6.

### B) Auffälligkeiten

1. CH34x-Dext „activated waiting for user“.  
2. HighPoint-Kexts unter `/Library/Extensions` (ungeladen).  
3. AMPDevicesAgent Disk-Write-Diag (31.07., kein Crash).  
4. Shell-History nicht auditiert (**FEHLEND**).  
5. Finder-UI-Sichtbarkeit nicht direkt verifiziert (**FEHLEND**).

### C) Ausgeschlossene Ursachen

1. Dauerhaft deaktiviertes SIP / gesetzte forensische `boot-args` durch erfolgreiche Forschung.  
2. Ersetzte/entfernte Apple-USB-Host-Kexts oder totes `usbmuxd`.  
3. Globale Host-Unfähigkeit, HomePod-`0x12B0` zu erkennen (durch Live-Gegenbeispiel widerlegt).  
4. `macvdmtool` als System-Installer/Patcher.

### D) Wahrscheinlichste Ursache (für „kein Finder“ am Forschungsgerät)

**INFERENZ (stark):** Gerät-/Link-Zustand des Forschungs-HomePods (CC/UVDM ohne Soft-Connect / ohne `goOnBus`), nicht eine dauerhafte Mac-OS-Beschädigung durch die Research-Tools.  
**HYPOTHESE:** Temporäre Kabel-/Port-/Power-Kombinationen erklärten Einzel-Sessions mit „auch der neue nicht“ — ohne dass der Stack dauerhaft kaputt war.

### E) Empfohlene nächste Messung (read-only)

1. **A/B am selben Kabel+Port:** Forschungsgerät vs. „Unterhaltungszimmer“ — je 60 s `ioreg` auf `TransportsActive` + `idevice_id`.  
2. Finder-Sidebar parallel fotografieren/notizenen (UI-Fakt).  
3. Optional zweites Datenkabel nur beobachten.  
4. Keine UVDM-Perform, kein `nvram`, kein SIP-Eingriff.

---

*Ende MAC-USB-AUDIT-001*
