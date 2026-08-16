# Phase 4 — Luna Hardware Research

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Status:** **Aktive Priorität** — ersetzt DDI-/CoreDevice-Jagd

---

## Leitfrage

**Nicht mehr:** „Wie bekommen wir ein DDI?“

**Sondern:** „Wie können wir die vorhandene HomePod-Hardware für Luna nutzen?“

**Langfristiges Ziel:** Luna soll die Mikrofone, Lautsprecher und — wenn technisch möglich — weitere Hardware des HomePod mini nutzen.

---

## Abschluss Phase 1–3 (DDI / CoreDevice)

Der öffentliche Apple-DDI-/CoreDevice-Pfad ist **ausreichend untersucht und dokumentiert**. Weitere Zeit ohne **neue, belegbare Hinweise** bringt voraussichtlich keinen Erkenntnisgewinn.

### Belegt — funktioniert

| Ebene | Befund |
|-------|--------|
| USBMux | OK |
| Lockdown | OK |
| `mobile_image_mounter` | Queries OK (DeveloperMode, LookupImage, Nonce, Personalization) |
| `installation_proxy` | Browse/Lookup OK |
| DeveloperModeStatus | `true` |
| Kommunikation generell | Möglich über klassische Mux-Dienste |

### Belegt — fehlt öffentlich

| Artefakt | Befund |
|----------|--------|
| `audioOS_DDI` | nicht vorhanden (Xcode 26.1.1, CoreDevice 477.39) |
| DDI-BuildIdentity `AudioAccessory5,1` | nicht gefunden |
| Board `0x22` + Chip `0x8006` in DDI-Manifest | nicht gefunden |
| CandidateDDI für HomePod | nicht gefunden |
| CoreDevice mit DDI | `12040` / `0xE800010F` — konsistent mit fehlender Variante |

**Referenzen:** `docs/ddi_service_map.md`, `docs/mux_services_praxis.md`, `logs/phase2/host_ddi_hunt_*`, öffentliche DDI-Recherche (2026-07-10).

### Vorläufig nicht weiter verfolgen

- Weitere Xcode-Versionen ohne neue Hinweise
- CandidateDDI-Suche, DDI-Hunts mit identischem Stand
- Selbst gebaute / manipulierte DDIs oder BuildManifeste
- `devicectl manage ddis update` ohne verifiziertes Apple-Bundle

---

## Vier Tracks (Phase 4)

```
Track 1  Mux & Lockdown (read-only)     ──► erreichbare Dienste, Domains, Events
Track 2  Firmware verstehen             ──► Daemons, Frameworks, XPC, Architektur
Track 3  Audio-Hardware verstehen       ──► Signalfluss Mikrofon → DSP → A8 → Lautsprecher
Track 4  Hardware dokumentieren         ──► Platinen, Chips, Pads — noch nicht invasiv
```

**Querschnitt:** Kein Restore, kein Flashen, kein Patchen, kein Pairing-Change, kein erzwungenes DFU — außer explizit freigegeben.

---

## Track 1 — Mux & Lockdown (read-only)

**Ziel:** Vollständige Karte dessen, was **ohne DDI** über USB/Lockdown erreichbar ist.

### Deliverables

| # | Deliverable | Status |
|---|-------------|--------|
| 1.1 | Vollständiger Lockdown-Domain-Sweep | **offen** (bisher 6/13+ Domains, `docs/homepod_lockdown_domains.md`) |
| 1.2 | Service-Katalog (SecureStart + Protokolltiefe) | **teilweise** (`docs/service_catalog.md`, `docs/mux_services_praxis.md`) |
| 1.3 | Notification bei echten Geräteereignissen | **offen** (60 s Observe → 0 Events; bei Trigger wiederholen) |
| 1.4 | `image_mounter`-Query-Inventar | **teilweise** (Phase 2/3 Probes) |
| 1.5 | Dokument „Erreichbare Dienste ohne DDI“ | **teilweise** (`docs/ddi_service_map.md` § Jetzt erreichbar) |

### Werkzeuge (vorhanden)

- `tools/lockdown_domains_probe.c` — erweitern auf alle Host-String-Domains
- `tools/lockdown_getvalue_live.c`
- `tools/image_mounter_query_probe.c`
- `tools/notification_observe_extended_probe.c`
- `tools/installation_proxy_extended_probe.c`
- `tools/secure_start_service_sweep.c`

### Erfolgskriterium

Jeder Mux-Dienst mit RC 0 hat dokumentiertes Protokoll-Verhalten (Handshake, Queries, Grenzen). Keine offenen „RC 0 aber unbekannt“-Einträge.

### Abgrenzung

Kein CoreDevice, kein `devicectl device …` mit DDI-Bedarf, kein Mount/Upload.

---

## Track 2 — Firmware verstehen

**Ziel:** Betriebssystem- und Dienstarchitektur aus **öffentlichen Restore-IPSWs** rekonstruieren — ohne Gerät zu verändern.

### Constraints

| Erlaubt | Nicht erlaubt |
|---------|---------------|
| IPSW herunterladen / entpacken (Host) | Flashen, Patchen, Restore am Gerät |
| `BuildManifest.plist`, Ramdisk, Root-FS analysieren | Pairing- oder Zustandsänderung |

### Deliverables

| # | Deliverable |
|---|-------------|
| 2.1 | LaunchDaemons-Liste (audioOS / HomePod mini) |
| 2.2 | Framework-Inventar (Audio, Media, Siri, HomeKit) |
| 2.3 | XPC-Service-Karte (aus plist + binaries) |
| 2.4 | `DiagnosticsService` — Binaries, Entitlements, Pfade |
| 2.5 | Siri-/Voice-Komponenten (`assistantd`, `audioaccessoryd`, …) |
| 2.6 | Boot- und Servicearchitektur (Diagramm) |

### Grundlage

- Öffentliche Restore-IPSW: `AudioAccessory5,1` (z. B. Build `23L471` — Gerät <REDACTED_NAME>)
- Quellen: [ipsw.me/AudioAccessory5,1](https://ipsw.me/AudioAccessory5,1/), Restore-`BuildManifest` ( **Firmware**, nicht DDI)
- Host-Tools: `ipsw` (blacktop), `plutil`, `strings`, ggf. `jtool2`/`otool`

### Erfolgskriterium

Nachvollziehbare Karte: welche Daemons für Audio, Diagnose und Lockdown zuständig sind — mit Dateipfaden aus extrahiertem FS.

### Abgrenzung zu Track 1

Track 1 = **live** am gepairten Gerät. Track 2 = **statisch** aus Firmware-Artefakten.

---

## Track 3 — Audio-Hardware verstehen

**Ziel:** Technischer Signalfluss für Luna — **das eigentliche Produktziel**.

### Ziel-Diagramm

```
Mikrofone
    ↓
DSP
    ↓
A8 (Apple S5 / t8006 — SoC im HomePod mini)
    ↓
DSP
    ↓
Verstärker
    ↓
Lautsprecher
```

**Hinweis:** HomePod mini nutzt **Apple S5 (t8006)**, nicht A8. Das Diagramm oben spiegelt die Nutzer-Vorgabe; Track 3 klärt die **tatsächliche** SoC-/DSP-Zuordnung aus Teardown + Firmware.

### Zu kartieren

| Bereich | Inhalt |
|---------|--------|
| Mikrofon-Array | Anzahl, Anordnung, Beamforming-Bezug |
| Audio-DSP | Dedizierte DSP-Chips vs. SoC-intern |
| Verstärker / Codec | Typ, Hersteller, Datenblatt |
| Lautsprecher-Ansteuerung | Woofer + Tweeter, Crossover |
| Busse | I²S, I²C, SPI, Clocking |
| Firmware-Seite | IOKit-Audio, CoreAudio-Pfade, Treiber-Bundles |

### Quellen (priorisiert)

1. Öffentliche Teardowns / Board-Fotos (Track 4)
2. Firmware: IOKitPersonalities, Audio-Kexts/DriverKit, `audioaccessoryd`
3. Apple S5 / t8006 — Watch-SoC-Familie (gemeinsamer Chip, anderes Board)
4. Chip-Datenblätter (wo öffentlich)

### Deliverable

`docs/luna_audio_signal_flow.md` — belegter Signalfluss mit Unsicherheiten markiert, keine Spekulation als Fakt.

---

## Track 4 — Hardware (nur dokumentieren)

**Ziel:** Vollständige **nicht-invasive** Hardware-Dokumentation, bevor invasive Schritte diskutiert werden.

### Constraints

- **Noch nicht** löten, modifizieren, öffnen (außer bereits vorhandenes Material)
- **Noch nicht** DFU/RP2350/usbliter8 als aktive Spur (siehe `docs/homepod_four_tracks.md` Spur 3 — **zurückgestellt**)

### Deliverables

| # | Deliverable |
|---|-------------|
| 4.1 | Platinenfotos / Teardown-Referenzen (Quellen + Markierungen) |
| 4.2 | Chip-Identifikation (SoC, RAM, NAND, PMIC, Audio-ICs) |
| 4.3 | Testpads, UART, USB, Recovery-Pads |
| 4.4 | Spannungsversorgung / Power-Rails (aus Docs + Fotos) |
| 4.5 | Abgleich mit `irecovery`-Tabelle (`b520ap`, `0x22`, `0x8006`) |

### Erfolgskriterium

Ein Entwickler ohne Gerät in der Hand versteht die Board-Topologie und weiß, **welche invasive Option** welchen Nutzen hätte — ohne dass invasive Schritte nötig sind.

---

## Bezug zu älteren „vier Spuren“

| Alt (`homepod_four_tracks.md`) | Phase 4 |
|--------------------------------|---------|
| Spur 1 Service-Test | → **Track 1** (vertiefen) |
| Spur 2 Diagnose/Logs | → **Track 1** + **Track 2** (`DiagnosticsService` in FS) |
| Spur 3 RP2350/usbliter8 | → **zurückgestellt** (Track 4 erst dokumentieren) |
| Spur 4 DFU-Einstieg | → **zurückgestellt** (kein erzwungenes DFU) |

---

## Nächste konkrete Schritte (empfohlene Reihenfolge)

1. **Track 1:** `lockdown_domains_probe.c` — alle bekannten Domains + Host-Strings; Lauf auf <REDACTED_NAME>; Update `docs/homepod_lockdown_domains.md`.
2. **Track 2:** IPSW `AudioAccessory5,1` / passender Build auf Host extrahieren; LaunchDaemons + `System/Library/LaunchDaemons` inventarisieren.
3. **Track 3:** Parallel Audio-relevante Binaries aus IPSW (`audioaccessoryd`, IOKit-Audio) — erste Signalfluss-Hypothesen **nur mit Quellen**.
4. **Track 4:** Teardown-/Board-Quellen sammeln; `docs/luna_board_inventory.md` anlegen.

---

## Dokumenten-Index (Phase 4)

| Track | Bestehend | Neu / zu erweitern |
|-------|-----------|-------------------|
| 1 | `homepod_lockdown_domains.md`, `mux_services_praxis.md`, `service_catalog.md` | Domain-Sweep vollständig |
| 2 | — | `firmware_inventory.md`, `launchdaemons_map.md` |
| 3 | `t8006_verification.md` | `luna_audio_signal_flow.md` |
| 4 | `hardware/usbliter8/` (Referenz) | `luna_board_inventory.md` |

---

## Archiv-Hinweis

DDI-/CoreDevice-Dokumentation bleibt als Referenz erhalten, ist aber **keine aktive Arbeitspriorität**:

- `docs/ddi_service_map.md`
- `tools/host_ddi_asset_hunt.sh`
- `logs/phase2/host_ddi_hunt_*`
