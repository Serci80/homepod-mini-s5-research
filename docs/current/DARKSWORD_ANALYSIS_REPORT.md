# DarkSword-Analysis — Repository-Bericht (HomePod-/HRT-Relevanz)

**Quelle:** https://github.com/AntonioCiolino/DarkSword-Analysis  
**Lokaler Clone:** `vendor/DarkSword-Analysis/`  
**Stand der Analyse:** 2026-07-22  
**Git-Commit:** `fd6b7b3` (`Update print statement from 'Hello' to 'Goodbye'`)  
**Scope:** Reverse Engineering / Apple-Architektur / Übertragbarkeit auf HomePod mini & HRT  
**Explizit nicht:** Exploit-Anleitung, Nachbau, Payload-Nutzung

### Label

| Symbol | Bedeutung |
|--------|-----------|
| ✓ | Im Repo belegt (Datei + Zeile) |
| ⚠ | Indirekt / nur konzeptionell übertragbar |
| ✗ | Im Repo **nicht** vorhanden / für HRT irrelevant |

---

## 0. Repo-Inventar (Faktenlage)

| Kategorie | Ergebnis | Beleg |
|-----------|----------|--------|
| Markdown/Text im Repo | nur `README.md` (+ erzeugte Inventar-`.txt`) | `PROJECT_TREE.txt`, `DOCS.txt` |
| `.js` / `.py` / `.c`/`.cpp`/`.h` | **0 Dateien** | `JS_FILES.txt`, `PY_FILES.txt`, `NATIVE_FILES.txt` (je leer) |
| Inhalt | eine Analyse-Dokumentation (~1179 Zeilen) | `README.md:1–1179` |
| Branches | nur `main` | `git branch -a` |

**Wichtig:** Alle Dateinamen wie `rce_worker.js`, `RemoteCall.js` usw. sind **Zitate** der analysierten Chain im README — sie liegen **nicht** in diesem Repository.

Inventar-Artefakte (lokal erzeugt):

```
vendor/DarkSword-Analysis/PROJECT_TREE.txt
vendor/DarkSword-Analysis/DOCS.txt
vendor/DarkSword-Analysis/HRT_KEYWORDS.txt
vendor/DarkSword-Analysis/JS_FILES.txt
vendor/DarkSword-Analysis/PY_FILES.txt
vendor/DarkSword-Analysis/NATIVE_FILES.txt
```

---

## 1. Projektübersicht

DarkSword-Analysis ist eine **technische Rekonstruktions-/Analyse-Dokumentation** einer in-the-wild **iOS-Full-Chain** („DarkSword“ / „DarKSward“ in der Schreibweise des Texts), die laut Dokument:

- aus webpack-gebündeltem Quellcode rekonstruiert wurde (`README.md:40`),
- Remote-Code-Execution ab einer Webseite erreicht (`README.md:42`),
- zu Kernel-R/W, Sandbox-Escape und Datenexfiltration eskaliert (`README.md:42`),
- **iOS 17.x–18.x** und **iPhone XS bis iPhone 17** abdeckt (`README.md:44`).

**Kill-Chain-Stufen** (Tabelle):

| Stage | Technik | Mitigations | Beleg |
|-------|---------|-------------|--------|
| WebContent RCE | JSC Type Confusion → addrof/fakeobj → R/W | ASLR, W^X, PAC, JIT Cage | `README.md:50` |
| Kernel R/W | ICMPv6 setsockopt/getsockopt | KASLR, Zone | `README.md:51` |
| Sandbox Escape | Extension-Corruption + launchd Tokens | App Sandbox | `README.md:52` |
| MIG Filter Bypass | Kernel-Lock + Stack-Return-Overwrite | MIG (iOS 18.4+) | `README.md:53` |
| Cross-Process | EXC_GUARD + NSInvocation | Process isolation, PAC | `README.md:54` |
| Exfiltration | JS in SpringBoard, securityd, wifid, … | Keychain/File controls | `README.md:55` |

Ziel-Daten (SMS, Keychain, WiFi, iCloud, Wallets, …): `README.md:57–66`.

**Für unser HomePod-Projekt:** Das Repo beschreibt **kein** HomePod-/audioOS-/USB-Boot-Thema. Es ist iPhone-WebKit→XNU-Post-Exploitation.

---

## 2. Architektur

### 2.1 Dreistufige Chain (Mermaid im Repo)

```
Stage 1 WebContent RCE → Stage 2 Kernel Exploit → Stage 3 Post-Exploitation → Payloads/C2
```

Beleg: Architekturdiagramm `README.md:72–113`.

Kurzfluss laut Diagramm:

1. Malicious Webpage → JSC Type Confusion → addrof/fakeobj → Arbitrary R/W → GC disable → CFBundle/`dlopen` → dyld Interpose → PAC via `signPointer` → JOP → Arbitrary fcall (`README.md:74–84`).
2. Kernel R/W via ICMPv6 → KASLR Defeat → Self-Task (`README.md:86–90`).
3. Sandbox Escape / launchd RemoteCall → MIG Bypass → EXC_GUARD Hijacking → RemoteCall in Systemprozesse → NSInvocation/JSContext → Payloads (`README.md:92–112`).

### 2.2 Referenzierte Modulnamen (nicht im Repo vorhanden)

| Modul (nur im Text genannt) | Rolle laut Analyse | Beleg |
|-----------------------------|--------------------|--------|
| `rce_worker.js` | WebContent RCE, Primitives | `README.md:121`, `126`, `139` |
| `rce_module.js` | Offset-Tabellen Userspace | `README.md:939` |
| `DriverNewThread.js` | Kernel R/W ICMPv6 | `README.md:374–377` |
| `Task.js` | IPC Space / Port → Kernel-Objekt | `README.md:452–465` |
| `Sandbox.js` | Sandbox Escape / Tokens | `README.md:498`, `532` |
| `MigFilterBypassThread.js` | MIG Filter Bypass | `README.md:563`, `570` |
| `RemoteCall.js` | Cross-Process via Mach Exceptions | `README.md:647`, `654` |
| `InjectJS.js` | JSContext in Fremdprozesse | `README.md:762`, `769` |
| `VM.js` | Cross-Process Memory Map | `README.md:828`, `835` |
| `OffsetsTable.js` | Kernel-Offsets pro Gerät/Version | `README.md:965–985` |
| `PortRightInserter.js` | Port-Rechte / Refcounts | `README.md:1118` |
| `main.js` + Payload-JS | Injection-Orchestrierung / Diebstahl | `README.md:816–824` |

### 2.3 Offset-/Geräte-Modell

- Per-Device/per-Build Offset-Tabellen; `Offsets.getByDeviceAndVersion()` via `uname()` + Device-Model (`README.md:987`).
- `T1SZ_BOOT` 17 (neuere iPhones) vs. 25 (ältere) beeinflusst `KALLOC_ARRAY_TYPE_SHIFT` (`README.md:987`).

---

## 3. Welche Apple-Komponenten werden analysiert?

Alles ✓ belegt im README; Fokus **Userspace + XNU auf iPhone**, nicht Boot-ROM.

| Komponente / Subsystem | Kontext | Beleg |
|------------------------|---------|--------|
| **JavaScriptCore (JSC)** | Type Confusion, Heap, GC (`m_isSafeToCollect`) | `README.md:121`, `183–186`, `1063–1067` |
| **WebContent / WebKit** | Renderer-RCE-Einstieg | `README.md:50`, `117–121` |
| **dyld** | Interposing, `signPointer`, RuntimeState | `README.md:191–268`, `913–921` |
| **CFBundle / ImageBitmap** | Framework-Load-Trigger | `README.md:197–198` |
| **CMPhoto / ImageIO** | Interpose-Ziele für PAC-Oracle | `README.md:232–251` |
| **AVFAudio / TextToSpeech / PerfPowerServicesReader** | erzwungenes Framework-Loading | `README.md:197`, `1035` |
| **CFNetwork** | String-Table-Corruption für Load-Pfad | `README.md:207–208` |
| **libdyld (`dlopen`/`dlsym`)** | Sandbox/`dlopen` in WebContent | `README.md:233–235`, `272` |
| **XNU Kernel** | Task-Liste, KASLR, Zones, MIG | `README.md:368–483`, `959–987` |
| **Mach / IPC** | Ports, IPC Space, Exceptions | `README.md:447–483`, `645–713` |
| **Sandbox / MAC** | Extension-Corruption, Tokens | `README.md:489–557`, `989–1022` |
| **launchd (PID 1)** | `sandbox_extension_issue_file` | `README.md:529–544`, `1004–1006` |
| **SpringBoard, configd, wifid, securityd, UserEventAgent** | Injection-Ziele | `README.md:816–824`, `1164` |
| **Keychain / SecItemCopyMatching** | Credential-Diebstahl | `README.md:61`, `822–823`, `1167` |
| **PAC (ARM64e, A12+)** | Signing-Oracle + Thread-State | `README.md:193`, `905–931` |
| **ASLR / KASLR / W^X / JIT Cage / MIG Filter / Zone Allocator** | Mitigation-Deep-Dives | `README.md:903–1137` |

**Nicht erwähnt (0 Treffer in `README.md`):** HomePod, AudioAccessory, MobileDevice.framework, Lockdown, usbmuxd, SecureROM, iBoot, DFU, IMG4, RestoreOS, BootedOS, USB-Host-Stack.

---

## 4. Welche Boot-Komponenten werden erwähnt?

| Begriff | Treffer | Bewertung |
|---------|---------|-----------|
| SecureROM | **0** | ✗ |
| iBoot / LLB | **0** | ✗ |
| DFU / `0x1227` | **0** (nur „DFG/FTL“ in Refs: `README.md:1177`) | ✗ |
| Recovery / RestoreOS / BootedOS | **0** | ✗ |
| IMG4 / iBSS / iBEC | **0** | ✗ |
| `T1SZ_BOOT` | **1** | XNU-ASR-Parameter, **kein** Bootloader | `README.md:987` |

**Fazit:** Das Dokument behandelt **keine** Apple-Bootkette. „Boot“ erscheint nur als Kernel-Konstante `T1SZ_BOOT` (`README.md:987`).

---

## 5. Welche USB-Komponenten werden erwähnt?

| Begriff | Treffer | Bewertung |
|---------|---------|-----------|
| USB / USB-C / VID/PID | **0** | ✗ |
| usbmuxd | **0** | ✗ |
| Apple Mobile Device / Product IDs | **0** | ✗ |
| DFU/Recovery USB-Modes | **0** | ✗ |

**Fazit:** Keine USB-Analyse. Für HRT (PIO-USB Host, PID-Watch `0x12B0`/`0x1281`/`0x12AC`/`0x1227`) liefert dieses Repo **keine** direkten Daten.

Keyword-Suche: `HRT_KEYWORDS.txt` enthält praktisch nur **Mach**- und **PAC**-Treffer (sowie Mitigation-/Stage-Text), keine USB-/HomePod-Treffer.

---

## 6. Welche MobileDevice-/Lockdown-Komponenten werden erwähnt?

| Begriff | Treffer | Bewertung |
|---------|---------|-----------|
| MobileDevice.framework | **0** | ✗ |
| `AMDevice*` / `AMRestore*` / `AMRecovery*` | **0** | ✗ |
| Lockdown | **0** | ✗ |
| Pairing / usbmux | **0** | ✗ |
| irecovery / idevicerestore | **0** | ✗ |

**Fazit:** Host-seitige Apple-Device-Stacks (unser Software-Track) kommen **nicht** vor. DarkSword operiert **auf dem Gerät** (WebContent→Kernel→Daemons), nicht über Mac↔Gerät-Protokolle.

---

## 7. Welche Recovery-/Restore-Komponenten werden erwähnt?

| Begriff | Treffer | Bewertung |
|---------|---------|-----------|
| iBoot Recovery Mode | **0** | ✗ |
| Finder Restore / RestoreOS | **0** | ✗ |
| `restored_external` / ASR / Ramrod | **0** | ✗ |
| Soft EnterRecovery | **0** | ✗ |

Verwandte, aber **andere** Bedeutung:

- „return value“ / Exception-Return-Loops in RemoteCall (`README.md:724–730`) — Prozess-Injection, kein Boot-Recovery.
- IoC-Pfade unter `/private/var/...` (`README.md:1152–1160`) — Post-Exploitation-Staging, kein Restore.

---

## 8. Übertragbarkeit auf HomePod mini (S5 / `b520ap` / `t8006`)

### 8.1 Was **nicht** übertragbar ist (✗)

| DarkSword-Element | Warum nicht für mini | Beleg DarkSword | Kontrast HomePod-Research |
|-------------------|----------------------|-----------------|---------------------------|
| WebContent/Safari-RCE | HomePod mini hat keinen vergleichbaren WebContent-Einstieg | `README.md:42`, `117–121` | USB/Boot-Observation |
| iPhone Offset-Tabellen XS–17 | andere SoC/Board/Builds | `README.md:44`, `939`, `969–983` | CPID `0x8006`, BDID `0x22`, Build `23L471` |
| SpringBoard/wifid/securityd-Payloads | andere Daemon-Landschaft (audioOS) | `README.md:816–824` | — |
| C2/Exfiltration | irrelevant + policy | `README.md:108–111`, `1147–1150` | Observation-only HRT |
| USB-DFU/`0x1227` | hier gar nicht Thema | (0 Treffer) | Kernfrage unseres Projekts |

### 8.2 Was **konzeptionell** relevant sein *könnte* (⚠ — nicht belegt am mini)

Nur als **Architektur-Hintergrund**, falls jemals Kernel-/Userspace-RE auf audioOS relevant wird — **nicht** als Hinweis, DarkSword anzuwenden:

| Konzept | Warum evtl. interessant | Beleg | Caveat |
|---------|-------------------------|--------|--------|
| **PAC / ARM64e** | Apple-SoCs mit PAC (A12+); S5-Klasse oft PAC-fähig ⚠ | `README.md:193`, `905–931` | Ob/wie audioOS WebContent/PAC-Oracle nutzt: **?** im HomePod-Projekt |
| **Mach Ports / IPC Space** | XNU-IPC-Modell ist Darwin-weit | `README.md:447–483` | Kein Beleg für HomePod-Offsets |
| **Task/proc_ro Traversal** | generisches XNU-Muster | `README.md:419–445` | Offsets geräte-/build-spezifisch (`README.md:987`) |
| **Sandbox Extension Modell** | Darwin Sandbox existiert auf audioOS ⚠ | `README.md:489–557` | Kein HomePod-Evidence in diesem Repo |
| **Per-Build Offset-Disziplin** | Methodik: feste Tabellen vs. Runtime-Scan | `README.md:939–957` | Übertragbar als **Methodik**, nicht Inhalt |

### 8.3 Kurzurteil Übertragbarkeit

| Domäne | Übertragbar? |
|--------|----------------|
| USB-Bootzustände / DFU | ✗ keine Daten |
| MobileDevice/Lockdown | ✗ keine Daten |
| SecureROM/iBoot | ✗ keine Daten |
| XNU/PAC/Mach-Konzepte | ⚠ nur abstrakt |
| Fertige Offsets/Module | ✗ iPhone-only; Quellcode fehlt im Repo |

---

## 9. Welche Erkenntnisse sind für HRT (HomePod Research Tool) nützlich?

HRT-Policy (unser Repo): Observation-only, PID/Timing/USB-Host — **kein** Exploit.

| Erkenntnis aus DarkSword | Nutzen für HRT | Priorität |
|--------------------------|----------------|-----------|
| Repo beweist: Full-Chain-iOS ≠ USB-Boot-Forschung | Scope-Trennung; keine Integration geplant | hoch (Abgrenzung) |
| PAC/Mach/XNU Deep-Dive | optionale **Hintergrundlektüre** für spätere Darwin-RE | niedrig |
| Offset-Tabellen-Methodik | Erinnerung: Geräte/Build-Spezifität | niedrig |
| IoCs / C2 / Keychain-Diebstahl | **kein** HRT-Nutzen | ✗ |
| ICMPv6 Kernel-R/W, MIG-Bypass, RemoteCall | **kein** HRT-Nutzen; policy-widrig | ✗ |
| Referenzen auf XNU/WebKit/P0 Mach-Research (`README.md:1174–1179`) | ggf. weiterführende **öffentliche** Quellenliste | mittel (nur Refs) |

**Empfehlung:** DarkSword **nicht** in `research_tool/` einbinden. Bei Bedarf nur dieses Analyse-README als externe Literatur referenzieren — ohne Code-Übernahme.

---

## 10. Welche Dateien/Teile sind für unser Projekt irrelevant?

### 10.1 Gesamtrepo relativ zu HRT/USB/Boot

Da das Clone **nur** `README.md` enthält, gilt:

| Teil von `README.md` | Relevanz HomePod/HRT |
|----------------------|----------------------|
| §1 Executive Summary / Targeted Data | ✗ (Threat-Intel, Exfil) |
| §2 Architecture Diagram (Payloads/C2) | ✗ für HRT; ⚠ Kontext |
| §3 WebContent RCE (3.1–3.6) | ✗ |
| §4 Kernel Exploit (ICMP, KASLR, Mach) | ✗ für USB; ⚠ XNU-Hintergrund |
| §5 Post-Exploitation (Sandbox, MIG, RemoteCall, InjectJS, VM) | ✗ |
| §6 Mitigation Deep-Dives | ⚠ nur PAC/Mach-Konzepte |
| §7 Indicators of Compromise | ✗ |
| §8 References | ⚠ selektiv (XNU, P0) |

### 10.2 Im README genannte, aber **fehlende** Artefakte

Alle `*.js` Payload-/Exploit-Module (Liste Abschnitt 2.2) — **nicht im Repo**, für HRT ohnehin ✗ / policy-widrig.

### 10.3 Lokal erzeugte Inventar-Dateien

`PROJECT_TREE.txt`, `DOCS.txt`, `HRT_KEYWORDS.txt`, `JS_FILES.txt`, `PY_FILES.txt`, `NATIVE_FILES.txt` — nur Analysehilfen, kein Produktcode.

---

## Anhang A — Keyword-Negativliste (HomePod-kritisch)

Suche in `README.md` (Case-insensitive), Stand Clone:

| Term | Matches |
|------|---------|
| HomePod | 0 |
| AudioAccessory | 0 |
| SecureROM | 0 |
| iBoot | 0 |
| DFU | 0 |
| Recovery | 0 |
| Restore / RestoreOS / BootedOS | 0 |
| USB | 0 |
| MobileDevice | 0 |
| Lockdown | 0 |
| usbmuxd | 0 |
| IMG4 | 0 |
| Mach | 16 |
| PAC | 82 |

Beleg: `vendor/DarkSword-Analysis/HRT_KEYWORDS.txt` (nur Mach/PAC-relevante Zeilen).

---

## Anhang B — Quellen / Clone-Befehle

```bash
git clone https://github.com/AntonioCiolino/DarkSword-Analysis.git vendor/DarkSword-Analysis
# Inhalt: praktisch nur README.md
```

Referenzen laut Dokument (`README.md:1172–1179`): Google Cloud Threat Intelligence „DarkSword“, Apple Security Updates, XNU, WebKit, Ian Beer / Project Zero (Mach), Brandon Azad (task_for_pid).

---

## Schlussurteil

1. **DarkSword-Analysis ist eine iPhone-iOS-Full-Chain-Analyse**, kein HomePod-/USB-/Boot-Research-Repo.  
2. **Boot-, USB-, MobileDevice-, Lockdown-, Recovery-/Restore-Komponenten: nicht vorhanden** (0 Treffer).  
3. Für **HRT** ist der Nutzen fast ausschließlich **Abgrenzung + optionale XNU/PAC-Hintergrundlektüre**.  
4. **Keine Exploit-Anleitung** und keine Übernahme von Chain-Techniken in das HomePod-Projekt — widerspricht `research_tool/POLICY.md` und dem SecureROM-DFU-Forschungsziel.

---

*Ende · `docs/DARKSWORD_ANALYSIS_REPORT.md` · 2026-07-22*
