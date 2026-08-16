# MISSING FOR REPRODUCTION

Verglichen wurden die ursprünglichen Forschungsordner mit `HOMEPOD_PUBLIC_RESEARCH`.
Zusätzlich eingeflossen sind die Audit-Ergebnisse von:

- [VDM-Kette vergleichen](d1dd5f87-68d5-49df-a85f-5a106da6c270)
- [Restore-Kette vergleichen](99938f16-78d4-40fc-bf61-13ab4d56e43c)
- [Logs Vollständigkeit prüfen](b2dae0da-70c5-401f-8c61-4dd4330df034)
- Pico-/Hardware-Audit: **fehlgeschlagen** ([Pico Hardware vergleichen](bca830aa-a192-4c03-8a5e-df65b0fea0fe), Provider-Safety-Block) — Hardware-Lücken daher nur aus bestehenden Docs/Inventaren geführt

Private Werte werden nicht wiederhergestellt. Technische Informationen werden, soweit historisch vorhanden, anonymisiert ergänzt.

## Seit dem Audit geschlossen / entschärft

| Fund | Maßnahme |
|---|---|
| ungültig redigierte `ECID = <REDACTED…>`-Skripte | auf `HOMEPOD_ECID` / Platzhalter umgestellt; aktueller Syntax-Check grün |
| iBSS-/iBEC-Metadaten (`tss_meta`, `personalized_meta`, irecovery pre/post) | in Public vorhanden |
| DFU-`pre_ioreg.txt` | 14 Läufe unter `measurements/dfu_logs/*/pre_ioreg.txt` |
| fehlende IPSW-`Info.Path` für ACIBT/…/SIO | `firmware/BuildManifest_26.6_metadata_projection.json` + Update in `COMPONENT_IDENTIFICATION.md` |
| LunaPod Phase-2/4 Primärlogs | redigiert unter `measurements/lunapod_logs_full/…` (Installation-Proxy, Protocol-/RSD-/Instproxy-Probes, Lockdown-Sweeps + Auswahl JSON) |
| Coldboot-Lauf ohne Unplug | `console.txt` + `STATUS.md` = **INVALID** |
| Descriptor `625 B` vs `329 B` | in `STATUS.md` als Inkonsistenz markiert |
| DFUUSB-002 Vorabbericht | als **PRE-RUN** markiert, Nachfolger verlinkt |
| fremde usbliter8-Source-Trees | entfernt, Hash-Inventare belassen |

## Noch offen

### 1. Exakter idevicerestore-Stand

- **Was fehlt:** Version bzw. Git-Commit.
- **Originalquelle:** lokale Installation; kein Versionsdump im Archiv.
- **Warum relevant:** Host-Reihenfolge und Recovery-Kommandos ändern sich zwischen Versionen.
- **Typ:** technisch.
- **Empfehlung:** `idevicerestore --version` + `git rev-parse HEAD` bei der nächsten Messung archivieren.

### 2. Compiler-/Xcode-Stand und Binary-Bindung für macvdmtool

- **Was fehlt:** `xcodebuild -version`, `clang --version`, SDK, Binary-SHA-256, Source-Hash pro erfolgreichem Lauf.
- **Originalquelle:** Buildumgebung 2026-08-05; Commit `b22ae51…` und Patch sind öffentlich, Lauf↔Binary nicht kryptografisch gebunden.
- **Warum relevant:** Reproduktion braucht identische Toolchain und Nachweis, welches Binary den DFU-Übergang erzeugte.
- **Typ:** technisch.
- **Empfehlung:** Pro Lauf Commit, Patch-SHA256, `main.cpp`-SHA256, Binary-SHA256 und Buildzeit protokollieren.

### 3. Exakte Kabel-/Port-/Hub-Topologie je VDM-Lauf

- **Was fehlt:** Hersteller/Modell, Länge, USB-Generation, E-Marker, Steckerorientierung, Hubmodell und gepaarte Direkt/Hub-Rohlogs.
- **Originalquelle:** Laboraufbau; in Run-Ordnern nur „direkt USB-C“ / `Port-USB-C@1`.
- **Warum relevant:** Apple-VDM über CC; Hubs blockierten UVDM.
- **Typ:** technisch.
- **Empfehlung:** Preflight-Felder Host-Port, Kabel-ID, Orientierung A/B, Adapter, Stromversorgung, `TransportsActive`.

### 4. Belastbare Rohlogs für `actions` / `0x10` / `0x11` / `0x0606`-Perform / `0x4606`-NAK

- **Was fehlt:** vollständige anonymisierte Tool-Outputs; vorhandenes `macvdm_probe_001_actions.txt` enthält nur `sudo: a password is required`.
- **Originalquelle:** Operator-Berichte + Screenshot-Verweis `screenshot_perform_ack_185841.png` (fehlt).
- **Warum relevant:** Action-List und Perform-ACKs sind sonst nur sekundär belegt.
- **Typ:** technisch.
- **Empfehlung:** Neue Query-/Perform-Läufe als Text loggen; BUSY ausdrücklich als „Parser implementiert, nie beobachtet“ führen.

### 5. VDM-Timing und Ausgangszustand nicht maschinenlesbar vereinheitlicht

- **Was fehlt:** monotone Zeitstempel, Pollanzahl/-dauer, Preflight mit Power-Cycle/LED/`TransportsActive`/USB-PID/DBMa-Restzustand; kontrollierter A/B zu ACK-ohne-DFU.
- **Originalquelle:** `DoVDMEx`-Implementierung und `result.json`-Läufe.
- **Warum relevant:** Timeout und Erfolgsklasse sind hostabhängig; ACK≠DFU muss getrennt klassifiziert werden.
- **Typ:** technisch.
- **Empfehlung:** Pre-/Postflight-JSON + Klassifikation DFU / ACK-ohne-DFU / NAK / BUSY / Sendefehler / Timeout.

### 6. Vollständiger Fixture-Schaltplan mit gemessener PD-Sequenz

- **Was fehlt:** verifizierter Schaltplan/BOM und PD-Trace für getrennten CC/PD/VBUS-/D+/D−-Injector; gemessene 9-V-PDO-Daten.
- **Originalquelle:** Hardware-Docs; Aufbau nicht vollständig gemessen.
- **Warum relevant:** RP2350-Enumeration und BootedOS-Versorgung.
- **Typ:** technisch; noch nicht erzeugt.
- **Empfehlung:** BOM, Messpunkte, PD-Analyzer-Trace, Stromgrenzen.

### 7. Redigierter struktureller TSS-Request/Response-Dump

- **Was fehlt:** vollständige Key-Struktur eines gesendeten TSS-Requests (Feldnamen/Typen/Digests) mit Platzhaltern; vorhanden sind nur Ticketlänge/`has_ApImg4Ticket`.
- **Originalquelle:** pymobiledevice3 9.36.0 / Handoff-Skripte.
- **Warum relevant:** Chip-/Board-/Security-/Nonce-Felder müssen nachvollziehbar sein.
- **Typ:** technisch + privat.
- **Empfehlung:** Dry-Lauf strukturieren; `ApECID`/`ApNonce`/`SepNonce`/Ticket als `<YOUR_…>`/`<BINARY_TICKET>`.

### 8. SHA-256 der historischen personalisierten iBSS-/iBEC-Dateien

- **Was fehlt:** SHA-256 der temporären `*.personalized.img4`.
- **Typ:** technisch; nicht rekonstruierbar.
- **Empfehlung:** Beim nächsten Lauf sofort hashen; sessiongebunden erwarten.

### 9. Raw-Trace eines erfolgreichen Finder-Übergangs zu `0x12AC`

- **Was fehlt:** korrelierter Host-/USB-Trace `0x12B0 → 0x1281 → 0x12AC`.
- **Typ:** technisch.
- **Empfehlung:** Parallel USB-Watch + anonymisierte MobileDevice-/ASR-Ereignisse.

### 10. Sitzungskorrelation / kanonische Runbook-Kette

- **Was fehlt:** `CHAIN_RUN_ID`, stabiler Geräte-Alias (HMAC), UTC-Timeline, zulässige Pause zwischen Stufen, Same-cable/Same-host-Aussage; Supersession-Matrix für ältere „kein Live-DFU“-Claims.
- **Originalquelle:** getrennte Docs/Artefakte über mehrere Sitzungen.
- **Warum relevant:** BootedOS-Baseline, Soft-DFU und iBSS/iBEC/bootx sind nicht kausal in einer Sitzung belegt.
- **Typ:** technisch.
- **Empfehlung:** Kanonische Schrittfolge in `docs/REPRODUCTION_CHAIN.md` um Session-IDs und Claim-`superseded_by` erweitern.

### 11. Normative Restore-Komponentenreihenfolge und `bootx`-Transport

- **Was fehlt:** Entscheidung „Finder order“ vs Attempt-11; kanonischer `bootx`-Transport (CLI vs `b_request=1`) inkl. Handle-Lebensdauer.
- **Originalquelle:** `t8006_restore_prepare_finder_order_26_6_current` vs Attempt-11.
- **Warum relevant:** Sonst konkurrierende Reproduktionspfade.
- **Typ:** technisch.
- **Empfehlung:** Eine normative Sequenz; Alternativen als Experiment markieren. Host-ACK strikt von Geräteakzeptanz/`0x12AC` trennen.

### 12. Watch-Dauer und stufenspezifische Erfolgsmatrix

- **Was fehlt:** maschinenlesbare `watch_started/stopped/duration_ms`; einheitliche Erfolgskriterien BootedOS→…→RestoreOS.
- **Typ:** technisch.
- **Empfehlung:** Attempt-Watcher erweitern; öffentliche Formulierung „Teilkette bis bootx-Transfer“, Erfolg erst bei `0x12AC`.

### 13. Physischer RP2350-HomePod-Enumerationslauf / PWND / Pongo

- **Was fehlt:** Live-CDC-Log am Pod; PWND-Serial; Pongo-Konsole.
- **Typ:** technisch; noch nicht erreicht. Pico-Audit konnte 2026-08-16 nicht neu geprüft werden (Provider-Block).
- **Empfehlung:** Erst nach PD-/VBUS-Trennung; Pico-Audit bei Bedarf mit rein dokumentationsbezogenem Prompt wiederholen.

### 14. LunaPod USB-Reconnect- / Home-App-Rohzeitlinien und LUNA-HW-001-Provenienz

- **Was fehlt:** vollständige Before/After-Ereignislogs (~700 KiB je Szenario); direkte Zuordnung ausgewählter `devicectl`/`ioreg`-Snippets zu HW-001-Aussagen (nicht das gesamte 20-MiB-Hostinventar).
- **Originalquelle:** `LunaPod_Export/logs/phase4/usb_reconnect_*`, `home_app_*`, `LUNA-HW-001_live/raw`.
- **Typ:** technisch + privat.
- **Empfehlung:** Nur HomePod-Subtree und Ereignistypen/RCs redigiert nachziehen.

### 15. Descriptor-Rohartefakt

- **Was fehlt:** `raw_descriptors.bin` und nachprüfbarer Hash; Länge 329 vs älter 625.
- **Typ:** technisch; im Originalordner derzeit ebenfalls fehlend.
- **Empfehlung:** Capture wiederholen; Meta + Hash + redigierte Hex publizieren.

## Absichtlich nicht wiederherstellen

- echte ECID, UDID, Serien, Nonces, Pairing-Secrets
- Apple-Firmware-Binaries / personalisierte Tickets
- fremde Source-Trees (macvdmtool, usbliter8, PongoOS, Tamarin, Pico-SDK, Pico-PIO-USB)
- unredigierte UI-Screenshots mit privaten Werten
- hostweite Ioreg-/Inventory-Vollbäume ohne HomePod-Filter

## Leitdokumente

- `docs/REPRODUCTION_CHAIN.md`
- `docs/TOOL_BUILD_AND_PATCH_GUIDE.md`
- `firmware/COMPONENT_IDENTIFICATION.md`
- `firmware/BuildManifest_26.6_metadata_projection.json`
- `THIRD_PARTY.md`
- `EXCLUDED_FILES.md`
