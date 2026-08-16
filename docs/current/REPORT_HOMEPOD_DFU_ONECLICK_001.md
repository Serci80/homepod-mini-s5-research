# REPORT — HOMEPOD-DFU-ONECLICK-001

**Datum:** 2026-08-05  
**Produkt:** `HomePod DFU Tool.app`  
**Build-Ausgabe:** `/Users/<USER>/Desktop/HomePod DFU Tool.app`  
**Quellen:** `apps/HomePodDFUTool/`  
**DFU-Pfad (einziger Perform):** `/Users/<USER>/Desktop/macvdmtool/macvdmtool dfu` → Action **0x0106**

---

## 1. Architektur

```
SwiftUI (HomePodDFUToolApp)
  └─ ContentView / AppViewModel
        ├─ DeviceProbe          idevice_id, ideviceinfo, ioreg, irecovery -q
        ├─ ProcessRunner        subprocess + osascript admin shell
        ├─ VDMAckParser         ACK/NAK/BUSY / Fehlerklassen
        ├─ DFUWorkflow.verify   irecovery poll ≤20s
        └─ LogSession           ~/Desktop/HomePod_DFU_Logs/YYYYMMDD_HHMMSS/
```

- **Keine** Electron-Abhängigkeit, **kein** generisches `perform`, **kein** `dfuusb`/`debugusb`/`reboot`.
- Privilegien: Prototyp über `osascript` → `do shell script "…/macvdmtool dfu" with administrator privileges` (Passwort nur im System-Dialog, nie geloggt).

---

## 2. Erstellte Dateien

| Pfad | Rolle |
|------|-------|
| `apps/HomePodDFUTool/Sources/HomePodDFUToolApp.swift` | `@main` SwiftUI App |
| `apps/HomePodDFUTool/Sources/ContentView.swift` | UI |
| `apps/HomePodDFUTool/Sources/AppViewModel.swift` | Status, Dry-Test, DFU-Flow |
| `apps/HomePodDFUTool/Sources/Models.swift` | Status, Result-JSON, Pfade |
| `apps/HomePodDFUTool/Sources/DeviceProbe.swift` | Vorprüfung |
| `apps/HomePodDFUTool/Sources/ProcessRunner.swift` | Process / Admin-Shell |
| `apps/HomePodDFUTool/Sources/DFULogic.swift` | ACK-Parser, Verify, Logs |
| `apps/HomePodDFUTool/Resources/Info.plist` | Bundle-Metadaten |
| `apps/HomePodDFUTool/build.sh` | Build → `.app` |
| `docs/REPORT_HOMEPOD_DFU_ONECLICK_001.md` | dieser Bericht |

Unverändert belassen: `macvdmtool` Spezialbefehl `dfu` (kein Eingriff nötig).

---

## 3. Build-Anleitung

```bash
cd /Users/<USER>/Desktop/HomePod_Recovery_Research/apps/HomePodDFUTool
./build.sh "/Users/<USER>/Desktop/HomePod DFU Tool.app"
```

Voraussetzungen: Xcode (oder CLT mit SwiftUI), Apple Silicon, macOS 14+ (getestet unter **macOS 26.2**).

---

## 4. Installationsanleitung

1. Sicherstellen: `/Users/<USER>/Desktop/macvdmtool/macvdmtool` ist ausführbar.  
2. Homebrew-Tools: `idevice_id`, `ideviceinfo`, `irecovery` unter `/opt/homebrew/bin/`.  
3. App starten: Doppelklick auf `/Users/<USER>/Desktop/HomePod DFU Tool.app` (ggf. Gatekeeper: Rechtsklick → Öffnen).  
4. **Zuerst** „Dry-Test (ohne DFU)“ ausführen.  
5. Erst danach „HOMEPOD IN DFU VERSETZEN“ → Bestätigungsdialog → macOS-Passwort.

---

## 5. Rechte- / Sudo-Konzept

| Aspekt | Umsetzung |
|--------|-----------|
| Kein gespeichertes Passwort | ja |
| AuthorizationServices / Helper | nicht im Prototyp |
| Admin-Dialog | AppleScript `with administrator privileges` |
| Logging von Secrets | nein |

---

## 6. Erfolgsbedingungen

1. Vorprüfung: `macvdmtool` vorhanden; nicht mehrere konkurrierende UDIDs.  
2. Genau **ein** Aufruf: `…/macvdmtool dfu`.  
3. VDM-Seite: Ausgabe enthält Perform-**ACK** (`Reply type: ACK`, typisch Header `0x05ac8052` / Command `0x12`).  
4. **„DFU erfolgreich“ nur wenn** `irecovery -q` innerhalb 20 s liefert:
   - `MODE: DFU`
   - `PRODUCT: AudioAccessory5,1`
   - `MODEL: b520ap` (case-insensitive)

VDM-ACK allein → **nicht** als Gesamterfolg (Fehlerklasse `ack_aber_kein_dfu`).

---

## 7. Fehlerfälle (UI / `result.json`)

| Code | Bedeutung |
|------|-----------|
| `macvdmtool_fehlt` | Binary fehlt / nicht executable |
| `kein_hpm_port` | HPM/Matching fehlgeschlagen (aus Tool-Text) |
| `keine_source_verbindung` | No connection detected |
| `dbma_fehlgeschlagen` | Unlock/DBMa |
| `vdm_nak` / `vdm_busy` | Reply type |
| `keine_vdm_antwort` | Timeout/leer / kein ACK |
| `ack_aber_kein_dfu` | ACK, irecovery nicht bestätigt |
| `mehrere_geraete` | >1 UDID / >1 AudioAccessory |
| `benutzerabbruch` | Confirm oder Passwort-Dialog abgebrochen |

Kein automatischer Retry.

---

## 8. Oberfläche

- Titel: **HomePod DFU Tool**  
- Statuszeile (u. a. Kein Gerät / BootedOS / AppleUVDM / DFU wird angefordert / erfolgreich / fehlgeschlagen)  
- Hauptknopf: **HOMEPOD IN DFU VERSETZEN**  
- **Status aktualisieren**, **Dry-Test (ohne DFU)**, **Log kopieren/speichern**, **Apple Configurator öffnen**  
- Anzeige des geplanten Befehls (nur `macvdmtool dfu`)

Screenshots: beim ersten Operator-Lauf unter `~/Desktop/HomePod_DFU_Logs/…` bzw. manuell ergänzen — Build-Smoke 2026-08-05: App-Prozess startete (`pgrep` OK); kein echter DFU in dieser Session.

---

## 9. Logging

Pro Lauf (Dry oder Live):

`~/Desktop/HomePod_DFU_Logs/YYYYMMDD_HHMMSS/`

- `pre_idevice_id.txt`
- `pre_ioreg.txt`
- `macvdmtool_dfu.txt`
- `irecovery_verify.txt`
- `result.json`
- `app_console.txt`

---

## 10. Testprotokoll (diese Session)

| Schritt | Ergebnis |
|---------|----------|
| Build `HomePod DFU Tool.app` arm64 | **OK** |
| App launch (`open -g`) | Prozess sichtbar |
| `macvdmtool` Pfad executable | **OK** |
| Echter DFU-Lauf | **nicht** ausgeführt (Auftrag: zuerst Dry-Test / Bestätigung durch Nutzer) |
| Dry-Test in UI | vom Nutzer nach Start auszuführen („Dry-Test (ohne DFU)“) |

---

## 11. Bekannte Einschränkungen

- Hardcodierte Pfade zu `macvdmtool` und Homebrew-`idevice*`/`irecovery`.  
- Ad-hoc `codesign -`; Gatekeeper kann warnen.  
- Admin via AppleScript (kein SMJobBless-Helper).  
- Wenn nur UVDM ohne BootedOS: Warnung, DFU-Button erlaubt (HPM kann trotzdem greifen) — Erfolg weiter nur via irecovery.  
- `system_profiler` wird nicht genutzt (`idevice`/`ioreg`/`irecovery` reichen).  
- Lizenz `macvdmtool`: Apache-2.0 Upstream; App **embeddet** das Binary nicht, ruft Desktop-Pfad auf.

---

## 12. Sicherheit (Checkliste)

- [x] Nur `dfu` / 0x0106  
- [x] Kein generisches Perform in UI  
- [x] Kein Freitext-Terminal  
- [x] Kein Retry  
- [x] Kein automatisches IPSW / Löschen  
- [x] Kein `0x0606`

---

*Ende REPORT_HOMEPOD_DFU_ONECLICK_001*
