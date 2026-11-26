# IX-Installationskette — Messurteil (2026-11-26)

Tool: `ix_install_chain_meter.py`  
Rohdaten: `ix_chain_meter_20261126_140908.json`, `ix_chain_meter_post_reboot_primary_20261126_141252.json`, `ix_chain_meter_post_reboot_alt02_20261126_141416.json`

## Epistemische Korrekturen (Nutzer)

| Frühere Behauptung | Status nach Messung |
|--------------------|---------------------|
| Reboot „heilt“ hängende IX-Session | **Nicht bewiesen** — Reboot **ändert beobachtetes Verhalten** (siehe Gegenprobe unten) |
| Stille Phase = Transfer fertig + Engpass Provisioning | **Nicht bewiesen** — Stille betrifft nur **fehlende XPC-Antworten auf dem Install-Channel** |

## Nachgewiesene Pipeline-Stufen

| Stufe | Methode | Befund |
|-------|---------|--------|
| IX Query (Kontrolle) | `query(SoundBoard)` | **ok**, Pfad bekannt — LS-Query funktioniert grundsätzlich |
| IX Query (Luna) | `query(com.luna.*)` | kein LS-Record — **erwartbar**, solange kein erfolgreicher Install |
| HTTP/2 Asset-Stream (Host) | `send_file_transfer` ohne Exception, `bytes_sent` = `AssetSize` bei korrekter Ankündigung | **Host meldet Übertragung abgeschlossen** (~1–3 ms) |
| HTTP/2 bei falscher `AssetSize` | Ankündigung +4096, gesendet nur `blob_len` | Host beendet Stream früh; **45 s keine IX-XPC** — Stopp **nicht vergleichbar** mit korrekter Größe (offenes Restbyte-Problem) |
| IX XPC nach korrektem Transfer | Events auf derselben Verbindung | **0 Events** bis Client-Timeout (45–75 s) bei frischen Bundle-IDs |
| IX XPC `com.luna.processwatch01` nach Historie | Gleicher Transfer | oft **sofort** `IXSRemoteMessageHandler _setHandlerIfNotExisting…` (~70 ms) |
| Uninstall `processwatch01` | Vor Messbatterie | **Success: false** (Handler) |
| Uninstall nach Reboot (frisch) | `post_reboot_primary` Baseline | **Success: true** |
| Uninstall nach Reboot + stiller Install | `post_reboot_alt02` Baseline (gleiche Bundle-ID) | wieder **Success: false** |
| CoreDevice `list_processes` (grob) | Snapshots alle ~15 s | installd-Kette **immer sichtbar**, **kein** nachweisbarer PID-/Count-Sprung während stiller Phase |

## Lokalisation: Wo bleibt es stehen?

**Typ A — frische Bundle-ID, korrekte AssetSize (z. B. `com.luna.meter.alt01`):**

1. Request geht raus  
2. Host-Transfer **ohne Fehler**  
3. **Keine** IX-Fortschritts-/Fehler-XPC bis Client gibt auf  
4. LS-Record **fehlt** danach  

→ **Belegt:** Mindestens nach Host-Transferende fehlt jeder messbare IX-Fortschritt auf diesem Socket.  
→ **Offen:** Ob Gerät den Asset-Payload vollständig verarbeitet hat (device-seitig nicht instrumentiert).

**Typ B — `com.luna.processwatch01` nach früheren Versuchen:**

1. Transfer oft weiterhin „ok“ auf Host  
2. IX meldet **sofort** Handler-Kollision (~70 ms)  

→ **Belegt:** Für diese Bundle-ID scheitert die Koordination **vor** einem erfolgreichen LS-Abschluss an einem **IX-internen Handler-Zustand**, nicht an fehlendem Query-Endpunkt.

**Typ C — Reboot-Vergleich (nur Symptom, nicht Heilung):**

| | Pre-Battery (ohne frischen Reboot) | Post-Reboot |
|--|-----------------------------------|-------------|
| Uninstall `processwatch01` | false | **true** (einmalig) |
| Install `processwatch01` | error_xpc ~71 ms (nach Alt-Tests) | **listen_timeout**, 0 XPC |

→ Reboot **koppelt** an andere IX-Symptome; **Gegenprobe:** nach erneutem Install-Versuch ist Uninstall wieder false → **kein** dauerhafter „Session-Reset“-Beweis.

## Was diese Runde **nicht** zeigt

- Kein Nachweis, dass `installd` den Luna-Asset **parsiert** hat  
- Kein Zuordnung zu Provisioning ohne IX-Terminal oder Syslog (Tunnel-Syslog weiterhin schwach)  
- Prozess-Snapshots zu grob für CPU/Phase-Korrelation  

## Nächste **Mess**-Hypothesen (keine Reparatur-Rush)

1. Paralleles `list_processes` **unter Last** (kürzeres Poll-Intervall) nur wenn neuer Vergleich (z. B. Install vs. reiner Query)  
2. Geräteseitige Indikatoren außer IX-XPC (z. B. Disk-Usage / Container-Pfade) — nur wenn API vorhanden  
3. Handler-Fehler vs. Bundle-Historie: kontrolliert **eine** frische ID bis LS oder expliziter IX-Error, dann erst zweite ID  