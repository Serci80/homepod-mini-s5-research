# Technische Machbarkeitsentscheidung (2026-11-26)

**FIRST CODE EXECUTION:** weiter **NEIN**  
**Entscheidung dieser Runde:** Kein weiterer Hebel auf **InstallRoot / IX-Schema / Profil-Tweaks**; nächste Stufe-C-Versuche nur nach **neuer externer Voraussetzung** (siehe unten).

---

## 1. Ist `installroot` auf diesem HomePod nutzbar?

| Kriterium | Befund |
|-----------|--------|
| Feature sichtbar? | **Ja** — `installroot`, `listroots`, `uninstallroot` in RSD/`appservice` |
| Erfolgreicher Aufruf jemals? | **Nein** — in allen Artefakten `any_ok: false` |
| `listroots` | **ActionError 5** — „This operation cannot be performed“ (Policy, nicht Client-Bug) |
| `installroot` | Scheitert an **Pflichtfeld `configuration` (NSDictionary)**; String-Configs → Cocoa „dictionary required“; ohne gültiges Xcode-Root-Format **kein** Eintritt in „Root registriert“ |
| DDI-Strings (`dtappserviced`) | Zweck = **signiertes Xcode-/DarwinUp-Projekt**, nicht ad-hoc Mach-O aus TEMPORARY |

**Entscheidung:** `installroot` ist hier **kein nutzbarer Ausführungskanal**, sondern eine **sichtbare, aber policy- und schema-gesperrte API**. **Weg zurückgestellt.** Weitere Schema-Extraktion bringt ohne Apple-signiertes Root-Artefakt **keine entscheidbare neue Voraussetzung**.

---

## 2. Welche konkrete Voraussetzung fehlt für akzeptierte App-Installation?

**Einheitliche Blockerstufe (frische Bundle-ID, heute):**

`devicectl install` → **MIInstaller / embedded profile** → **`0xe800800d`** (`ApplicationVerificationFailed`).

**Nachgewiesen dabei:**

- Host-Provisioning: **0** `.mobileprovision` mit Plattform **tvOS/appletvos/AudioAccessory**; eingebettet ist **iOS-Team-Wildcard** (`platforms`: iOS, xrOS, visionOS).
- Durch IX bis **Verifier** (nicht nur Socket-Stuck): `com.luna.exec.bridge01`.
- Gerät: `AudioAccessory5,1`, Runtime **tvOS**, Developer Mode **an**, DDI-Services **erreichbar**.

**Fehlende Voraussetzung (präzise):** Ein von **MobileInstallation akzeptiertes** Signing/Provisioning-Paket für **diese Geräteklasse** (tvOS/AudioAccessory), nicht nur iOS-Wildcard + tvOS-Metadaten im Bundle.

**Sekundär (nicht primär für 0xe800800d):** `Unactivated` / `BrickState` — **offen**, erklärt laut `e800800d_20261126_140030.json` **allein nicht** den iOS/tvOS-Profil-Mismatch; Install scheitert **vor** LS.

---

## 3. Realistischer lokaler Weg ohne Portal-Schleife, Hardware, Irreversibles?

| Ansatz | Lokal testbar? | Ergebnis |
|--------|----------------|----------|
| Profilvarianten / erneutes Signieren mit vorhandenem iOS-Wildcard | Ja | **Bereits erschöpft** — immer `0xe800800d` |
| `installroot` + TEMPORARY-Staging | Ja | **Kein Erfolg**; `listroots` policy |
| `spawn_executable` + Staging | Ja | **ActionError 5** (heute bestätigt) |
| DYLD-Inject in SoundBoard | Ja | Launch ok, **kein** Code-Nachweis |
| App-Container `FileService` (SoundBoard / Luna) | **Neu geprüft** | **ContainerLookupErrorDomain** — kein Container-Zugriff |
| AudioAccessory-DDI per tvOS-Rebadge + TSS | Ja | Apple: **„not eligible for requested build“** |
| LLDB / testmanagerd.remote | Ja | **Handshake-Timeout** |

**Entscheidung:** Es gibt **keinen** realistischen rein lokalen Weg zur **akzeptierten Installation eigener Apps** auf diesem Bench **ohne** neue Vertrauenswurzel (Apple-Profil für tvOS/AA **oder** von Apple personalisierter AudioAccessory-Cryptex-DDI). **Keine weiteren Profil-Loops.**

Portal-Neuklassifizierung bleibt **mögliche** Voraussetzung, aber **bewusste Nutzer-Freigabe**, nicht Agent-Default-Schleife.

---

## 4. Andere Dienste: neue ausführbare Inhalte registrieren oder starten?

| Dienst | Registrieren (LS/Installd) | Start fremden Codes |
|--------|----------------------------|----------------------|
| `InstallCoordination` + IX | Transfer hostseitig ok; **kein** Luna-LS | — |
| `devicectl install` / `installapp` | **Nein** (MI-Profil) | — |
| `installroot` | **Nein** (s.o.) | — |
| `spawn_executable` | — | **Nein** |
| `launch_application` | — | Nur **`com.apple.SoundBoard`** (Apple-Binary) |
| `FileService` TEMPORARY | Daten, **kein** Exec-Register | — |
| `FileService` APP_DATA_CONTAINER | **Nein** (Lookup-Fehler) | — |
| `debugserverproxy` / `testmanagerd` | — | **Nein** (kein Kanal) |
| DVT ProcessControl | — | **Nein** |

**Einzige stabile Exec-Fähigkeit:** **Apple-Prozess** SoundBoard über CoreDevice — **kein** Einstieg für eigenen Code.

---

## 5. Gewählter Weg für Stufe C / D

**Aktuell kein priorisierter Implementierungsstrang** mit Aussicht auf Stufe C auf dem Gerät unter den genannten Constraints.

| Strang | Status |
|--------|--------|
| InstallRoot-Schema | **Zurückgestellt** |
| IX-Messungen / Handler-Fixes | **Zurückgestellt** (ohne neue IX-Grundlage) |
| iOS-Profil-Varianten | **Zurückgestellt** |
| Spawn / Dyld / Container | **Grenze nachgewiesen** (heute Container-Test) |

**Stufe C/D nur möglich nach einer dieser neuen Voraussetzungen** (jeweils entscheidbar, nicht raten):

1. **TvOS-taugliches Developer-Provisioning** für UDID `00008006-…` (typisch Portal-Klassifikation, **Nutzer-Freigabe**).
2. **Echte AudioAccessory-/audioOS-DDI-Cryptex-Quelle** mit **TSS-Ticket** (nicht tvOS-Rebadge).
3. **Völlig neuer Mechanismus** außerhalb Installd — nur wenn **neue Belege** (z. B. neuer RSD-Dienst, neue OS-Version, DFU mit neuer Hypothese **mit Freigabe**).

Bis dahin: **keine** weiteren Fehlermeldungs-Sammlungen; Arbeit an **FIRST CODE** pausiert am Bench **ohne** neue Voraussetzung.

**Präzisierung (Nutzer):** Das betrifft **Pfade unter aktuellen Bedingungen**, nicht die Aussage „FIRST CODE grundsätzlich unmöglich“. Siehe `NON_INSTALL_EXEC_ARCHITECTURE_DECISION_20261126.md`.

---

## Anhang: Heutiger Kurztest

`FileService` `APP_DATA_CONTAINER` für `com.apple.SoundBoard`, `com.apple.HomePodCannedDemo`, `com.luna.exec.bridge01` → `ContainerLookupErrorDomain` (SoundBoard/Demo: Code 2; Luna: -1). **Keine** neue Stufe C.