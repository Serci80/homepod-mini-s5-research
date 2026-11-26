# Architektur — Ausführung ohne reguläre App-Installation (2026-11-26)

**Ergebnis dieser Prüfung:** Kein neuer Stufe-C/D-Nachweis. **FIRST CODE EXECUTION:** **NEIN** (unverändert).

**Epistemik (Nutzer-Korrektur):** Wir haben gezeigt, dass **mehrere konkrete Pfade unter aktuellen Randbedingungen scheitern**. Das ist **nicht** ein Beweis, dass FIRST CODE **grundsätzlich unmöglich** ist.

---

## Zwei getrennte Welten

| Welt | Bedeutung | Stand auf dem Bench |
|------|-----------|---------------------|
| **A — Apple-Vertrauenskette** | Installd/MIS, LS, Developer-App, XCTest nach Install | Blockiert an **tvOS/AudioAccessory-Provisioning** (`0xe800800d`); Portal-Schleife **nicht** wiederholt |
| **B — Andere Mechanismen** | Alles ohne erfolgreiche Luna-App in LS | **Kein** nachgewiesener Pfad zu **eigenem** Mach-O; **ein** Apple-Prozess-Start (SoundBoard) |

Fortschritt zu FIRST CODE kann in **A** oder **B** entstehen; sie sind technisch unabhängig.

---

## Klasse B — geprüfte Mechanismen (Beleg im Repo / heute)

### B1 — CoreDevice „Exec-APIs“ (laufendes OS)

| Mechanismus | Technischer Anker | Befund | Eigener Code |
|-------------|-------------------|--------|--------------|
| `spawn_executable` | RSD-Feature + TEMPORARY-Staging | ActionError 5 (auch gestaged) | **Nein** |
| `installroot` / `listroots` | Feature advertised | Nur Schema/Policy-Fehler, **0× Erfolg**; `listroots` ActionError 5 | **Nein** — **API sichtbar, nicht nutzbar** ohne signiertes Xcode-Root |
| `launch_application` | Live + IPSW Entitlements | Nur **SoundBoard** (FrontBoard + System-Shell) | **Nein** |
| DYLD-Inject in SoundBoard | `com.apple.canneddemo` + Launch OK | Marker leer | **Nein** |
| App-Container FileService | Bundle-ID Session | ContainerLookupErrorDomain | **Nein** |
| `debugserverproxy` / testmanagerd | RSD-Dienste | Handshake-Timeout / ServiceProhibited | **Nein** |
| Accessibility | `axAuditDaemon` | **ServiceProhibited** (heute live) | **Nein** |

### B2 — Staging ohne ausführenden Consumer

| Mechanismus | Anker | Befund |
|-------------|-------|--------|
| CoreDevice TEMPORARY | Roundtrip bewiesen | Kein Exec-Register |
| AFC Consumer `/Downloads` | phase3 Listing | Upload sichtbar, **kein** verifizierbarer Pull/Exec-Consumer |

### B3 — In-System-Erweiterung (IPSW 24K157)

| Mechanismus | Anker | Befund |
|-------------|-------|--------|
| HomePodCannedDemo / DemoKit | `static_demokit` + Runtime | Demo = **Apple** .m4p; SB startet **kein** Demo-Prozess; Launch Demo = 10002 |
| NSExtension/Plugin-Strings | Teil-Extrakt | **Kein** Host-Ladehaken für fremde Payloads dokumentiert |

### B4 — Diagnose (kein Code-Register)

| Mechanismus | Anker | Befund |
|-------------|-------|--------|
| `com.apple.coredevice.diagnosticsservice` | Feature `capturesysdiagnose` | **Dry-Run OK** (heute) — **Sammlung**, kein eigener Prozess |

### B5 — Andere Trust-Domain (BootROM / DFU)

| Mechanismus | Anker | Status |
|-------------|-------|--------|
| USB DFU `0x1227` / CPID `0x8006` | `dfu_gate_20261126` | **Gesehen**, Reboot reversibel — **kein** Luna-Code auf laufendem OS |
| usbliter8 `t8006`-Exploit-Pfad | Repo + Master-Report | **Code vorhanden**; am Mac **ohne Pico** architektonisch blockiert (`raw_token_data`) |
| Pongo/checkm8 klassisch | `pongo_t8006_feasibility` | **Nicht** als S5-Userland-Ersatz belegt |

**Hinweis:** B5 kann theoretisch FIRST CODE in einer **anderen Sicherheitswelt** ermöglichen (unsigned Ramdisk/Shell). Das ist **nicht** widerlegt, aber **nicht** mit heutigen Randbedingen (kein Pico am USB, kein irreversibler Flash) in dieser Runde geprüft.

---

## Klasse A — fehlende Voraussetzung (präzise)

**Nicht** „Install unmöglich“, sondern: **kein akzeptiertes Developer-Provisioning für AudioAccessory/tvOS auf dem Host** → MIS stoppt vor LS.

**Lokal ohne neue Credentials:** kein valider Pfad (bereits mit frischer Bundle-ID und `devicectl` gezeigt).

---

## `installroot` — Nutzbarkeit

| Frage | Antwort |
|-------|---------|
| Schnittstelle vorhanden? | **Ja** |
| Operation jemals erfolgreich? | **Nein** (alle JSON-Läufe) |
| Scheitern vor oder hinter Policy? | Mischung: **Pflicht-`configuration` (NSDictionary)** nicht erfüllt; `listroots` = **Policy 5** |
| Shortcut ohne Apple-signiertes Root? | **Nein** (DDI-Strings + Messungen) |

**Entscheidung:** `installroot` **zurückstellen** als Install-Ersatz — kein belastbarer Stufe-C-Kandidat ohne **neues** Root-Artefakt von Apple/Xcode, nicht durch Schema-Raten.

---

## Belastbare Kandidaten für Stufe C (priorisiert, ohne Install-Wiederholung)

| Prio | Kandidat | Entscheidbare Hypothese | Voraussetzung für Test | Diese Runde |
|------|----------|-------------------------|-------------------------|-------------|
| **1** | **DFU + usbliter8 (bestehendes Pico)** | Nach PWN läuft Vendor-/Lab-Ramdisk mit Shell **ohne** Installd | Pico **bereits vorhanden** am USB, reversibler DFU-Einstieg | **Nicht** ausgeführt (kein Pico am Bench) |
| **2** | **TvOS-Proving / AA-Cryptex-Ticket** | Welt A: LS + Launch Luna | Neue Apple-Credential (Portal oder echte DDI-Quelle) | Bewusst **nicht** Portal-Schleife |
| **3** | **Restoreserviced / Recovery-RAM** | Andere Policy in Recovery-OS | Recovery-Modus + klar reversibler Exit | **Nicht** gestartet (irreversibilitäts-Risiko ungeklärt) |

Kein weiterer Kandidat mit **konkretem Repo-Anker + lokalem Test ohne neue Credentials** identifiziert.

---

## Entscheidung Forschungsdurchlauf

1. **Kein** neuer Prototyp für FIRST CODE in dieser Runde (außer **negativer** Kurztest Accessibility; **positiver** Sysdiagnose-Dry-Run = **Beobachtung**, kein Exec).
2. **Installationsdienste** (IX, installroot-Schema, Profil-Varianten) **nicht** fortgesetzt.
3. **Nächster sinnvoller Schritt** nur bei **neuer Voraussetzung:** Pico an DFU **oder** Nutzer liefert tvOS-Profil **oder** freigegebenes, reversibles Recovery-Experiment mit klarer Exit-Strategie.

---

## Artefakte

- Heute: Accessibility `ServiceProhibited`; `diagnosticsservice` dry-run OK
- Bestehend: `FIRST_EXECUTION_STATUS.md`, `BUNDLE_CODESIGN_VERDICT_24K157.md`, `exec_bridge_*.json`, `phase3` AFC/Differentiation, `dfu_gate_20261126`