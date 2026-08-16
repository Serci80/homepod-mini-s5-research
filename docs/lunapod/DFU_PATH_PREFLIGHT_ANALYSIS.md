# DFU-Pfad — Preflight-Analyse (statisch, read-only)

**Ziel:** Prüfen, ob `AMRestorableDevicePutIntoDFU` / `EnterDFUAction` auf diesem **Consumer-Mac** für HomePod mini (`AudioAccessory5,1`) **grundsätzlich erreichbar** ist — **ohne** API-Aufruf oder Gerätebefehl.  
**Gerät (Referenz):** HomePod mini · `AudioAccessory5,1` · `B520AP` · CPID `0x8006` · BDID `0x22` · BootedOS-PID `0x12B0`  
**Methode:** `nm`, `otool`, `strings`, `codesign`, vorhandene Trace-/Analyse-Artefakte. Keine Live-API, kein Lockdown-Request, kein Mode-Wechsel.  
**Vertrauensstufen:** **[OK]** belegt · **[~]** plausibel/rekonstruiert · **[?]** offen ohne Runtime

**Artefakte:** `exports/host_transition_api/`, `docs/HOST_TRANSITION_API_ANALYSIS.md`, `docs/HOMEPOD_MINI_RECOVERY_CONFIRMED.md`, `exports/recovery_trace_20260711_142207/`

---

## Kurzantwort (Preflight)

| Frage | Antwort | Stufe |
|-------|---------|-------|
| Ist `AMRestorableDevicePutIntoDFU` als Symbol vorhanden? | **Ja** — exportiert in `MobileDevice.framework` | **[OK]** |
| Gibt es einen Caller bis `CoreDevice`? | **Ja** — `CoreDevice.framework` importiert `_AMRestorableDevicePutIntoDFU`; `EnterDFUAction` / `EnterDFUCapability` in CoreDevice + CoreDeviceService | **[OK]** |
| Sendet der Consumer-Mac-Pfad einen **echten Geräte-DFU-Request**? | **Nein** — `AMRestorableDevicePutIntoDFU` ruft **ausschließlich** `_MREPutIntoDFU` auf; ohne AppleInternal-Dylib **No-Op** (Rückgabe `0`) | **[OK]** |
| Ist `MREPutIntoDFU` optional? | **Für tatsächlichen DFU-Übergang: zwingend.** Ohne MRE bleibt nur ein leerer Stub; kein Lockdown-Fallback wie bei `EnterRecovery` | **[OK]** |
| Bricht CoreDevice vorher ab? | **Möglich** — per-Device-Capability (`Capability … is not currently supported`); `AudioAccessory5,1` nicht in CoreDevice-Produktstrings | **[~]** |
| Finder-/AMP-Pfad nutzt PutIntoDFU? | **Nein** — `AMPDevicesAgent` importiert PutIntoDFU **nicht**; offizieller Restore: BootedOS → Recovery (ohne DFU) | **[OK]** |

**Preflight-Fazit:** Auf diesem Consumer-Mac ist der DFU-**API-Name** erreichbar (CoreDevice → MobileDevice), aber **kein vollständiger aktiver DFU-Einstieg** bis zum Gerät belegt. Der einzige implementierte Übergang in `AMRestorableDevicePutIntoDFU` hängt an **AppleInternal** `libMobileRestoreInternalExtensions.dylib` / `_MREPutIntoDFU`, die hier **fehlt**.

---

## 1. Symbol- und Caller-Pfade

### 1.1 Übersicht

```
[UI / Xcode / CoreDevice-Client]
        │
        ▼
CoreDevice.framework
  EnterDFUCapability / EnterDFUAction
  RestorableDeviceRef.putIntoDFU()
  com.apple.coredevice.action.enterdfu
        │
        ▼
CoreDeviceService.xpc (Action-Routing, keine direkte MD-Import)
        │
        ▼
MobileDevice.framework
  AMRestorableDevicePutIntoDFU
        │
        ├─ [Consumer Mac] _MREPutIntoDFU == NULL → return 0 (No-Op)
        │
        └─ [AppleInternal Mac] _MREPutIntoDFU → Astris/Serial-Factory-Pfad

Parallel (passiv, kein Mode-Poke):
  AMPDeviceDiscoveryAgent → taDFU / deviceinterfaced (USB VID 0x05ac, viele PIDs)
  MobileDevice → AMDFUModeDevice* (wenn Gerät **schon** in DFU)

Finder / AMPDevicesAgent (aktiver Restore):
  AMDeviceEnterRecovery (Lockdown) → Recovery
  AMRestorePerformDFURestore (nur wenn DFU-Proxy **bereits** da)
  — PutIntoDFU wird **nicht** importiert
```

### 1.2 Pfad-Tabelle

| Pfad | Binary / Datei | Symbol / String / Call-Site | Erwarteter Eingabezustand | Rechte / Komponenten | Fehlerpfade | AudioAccessory5,1 | Stufe |
|------|----------------|----------------------------|---------------------------|----------------------|-------------|-------------------|-------|
| **P1 — CoreDevice EnterDFU** | `/Library/Developer/PrivateFrameworks/CoreDevice.framework/Versions/A/CoreDevice` | `_AMRestorableDevicePutIntoDFU` (import); `$s10CoreDevice010RestorableB3RefC10putIntoDFUyyKF`; `EnterDFUAction`, `EnterDFUCapability`, `com.apple.coredevice.action.enterdfu` | Restorable-Gerät referenzierbar; Capability erlaubt | CoreDeviceService-Entitlements (`com.apple.private.CoreDevice.devicecontrol` u. a.) | `Failed to put the device into DFU mode.`; `Capability (…) is not currently supported by this device` | **Nicht** in `AudioAccessory1,2` / `99,1`-Stringliste; kein explizites Skip, Capability **[?]** | **[OK]** Pfad; **[~]** Geräte-Gating |
| **P2 — CoreDeviceService** | `…/CoreDevice.framework/…/CoreDeviceService.xpc/Contents/MacOS/CoreDeviceService` | `EnterDFUAction`, `com.apple.coredevice.action.enterdfu` | XPC-Action von CoreDevice-Client | wie P1 | Action-Fehler über CoreDevice | indirekt über P1 | **[~]** |
| **P3 — MobileDevice PutIntoDFU** | `/Library/Apple/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/MobileDevice` | `_AMRestorableDevicePutIntoDFU` @ `0x1524ac` (arm64e) | `AMRestorableDeviceRef` gültig | Framework geladen | NULL-Restorable-Checks (generisch) | DeviceMap enthält `AudioAccessory5,1` **[OK]** — kein Familien-Ausschluss-String | **[OK]** |
| **P4 — MREPutIntoDFU (AppleInternal)** | `/Library/Apple/usr/appleinternal/lib/libMobileRestoreInternalExtensions.dylib` (**fehlt**) | weak `_MREPutIntoDFU`, `_MREAstris*`, `_MRESerialDevice*` | Serial/SWD-Name via `AMRestorableDeviceCopySerialDeviceSWDName` | AppleInternal-Installation, Factory-Hardware (Astris) | Dylib absent → **kein Aufruf** | generisch (Factory) | **[OK]** absent |
| **P5 — Lockdown EnterDFU** | MobileDevice Lockdown-Cluster | **Kein** `PutIntoDFU` / `EnterDFU` neben `EnterRecovery` in Request-Strings | — | — | — | `EnterRecovery` existiert **[OK]**; DFU-Analog **nicht** gefunden | **[OK]** Negativ |
| **P6 — AMPDevicesAgent** | `/System/Library/PrivateFrameworks/AMPDevices.framework/…/AMPDevicesAgent` | importiert `_AMRestorePerformDFURestore`, `_AMDFUModeDevice*`, `_AMDeviceEnterRecovery`; **nicht** `_AMRestorableDevicePutIntoDFU` | DFU-Restore: Gerät **bereits** AMDFUModeDevice; Recovery: BootedOS + EnterRecovery | `com.apple.amp.devices.client` | `AMDeviceEnterRecovery failed`; `Failed to restore device in DFU mode` | `AudioAccessory` in Strings; kein Skip für EnterRecovery | **[OK]** |
| **P7 — Passive DFU-Discovery** | MobileDevice + DiscoveryAgent | `taDFU_deviceinterfaced_startDeviceDiscoveryForVIDPID`; `AMRestoreEnableExtraDFUDevices`; `iPod DFU discovered` | USB-Gerät erscheint **bereits** als DFU (VID `0x05ac`, PIDs `0x122x`/`0x128x` …) | `deviceinterfaced` XPC (`com.apple.deviceinterfaced.tadfu-transport-server`) | `ignoring DFU device event; update/restore in progress` | generische Discovery, kein AudioAccessory-Filter | **[OK]** |
| **P8 — devicectl** | `…/CoreDevice.framework/…/Resources/bin/devicectl` | nutzt CoreDevice; **kein** `enter-dfu`-Subcommand in `manage`/`device --help` | — | CLI → CoreDeviceService | Capability/Action-Fehler | wie P1 | **[OK]** |
| **P9 — AMDFUModeDevice-APIs** | MobileDevice | `_AMDFUModeDeviceGet*`, `_AMDFUModeDeviceCopyAPNonce`, … | Gerät **schon** in DFU (USB-Enumeration) | Restorable/Restore-Session | `Can't return DFU device since device is not in DFU mode` | ProductTypeID `0x22008006` in IPSW für DFU+Recovery **[OK]** | **[OK]** lesend/staging |

---

## 2. Disassembly-Befund: `AMRestorableDevicePutIntoDFU` = reiner MRE-Stub

**Quelle:** `otool -arch arm64e -tV MobileDevice` und `otool -arch x86_64 -tV MobileDevice` (identische Logik)

```asm
_AMRestorableDevicePutIntoDFU:
    load _MREPutIntoDFU function pointer
    if (pointer == NULL) goto return_0;
    AMRestorableDeviceCopySerialDeviceSWDName(restorable)
    rc = MREPutIntoDFU(swdName)
    CFRelease(swdName)
return_0:
    return rc   // 0 wenn MRE fehlt
```

| Eigenschaft | Bewertung |
|-------------|-----------|
| Lockdown-Request an Gerät | **Nicht** im Funktionskörper **[OK]** |
| USB/taDFU-Poke | **Nicht** im Funktionskörper **[OK]** |
| Verhalten ohne MRE | **Rückgabe `0`** (kein Fehlercode für „Internal fehlt“) **[OK]** |
| Vergleich `EnterRecovery` | Separater Pfad mit Lockdown `{Request: EnterRecovery}` — auf HomePod mini **runtime bestätigt** (`docs/HOMEPOD_MINI_RECOVERY_CONFIRMED.md`) **[OK]** |

**Schluss:** `AMRestorableDevicePutIntoDFU` ist auf Consumer-Macs **symbolisch erreichbar**, aber **funktional leer**, solange `libMobileRestoreInternalExtensions.dylib` fehlt.

---

## 3. Gating / Voraussetzungen

### 3.1 AppleInternal & MRE

| Prüfpunkt | Befund | Stufe |
|-----------|--------|-------|
| `libMobileRestoreInternalExtensions.dylib` | **Nicht vorhanden** (`/Library/Apple/usr/appleinternal/lib/`) | **[OK]** |
| Weak-Link in MobileDevice | `@loader_path/…/libMobileRestoreInternalExtensions.dylib` + `_MREPutIntoDFU` | **[OK]** |
| CoreDevice `AppleInternal/PlugIns` | Pfad in Strings, Verzeichnis **fehlt** auf Host | **[OK]** |
| Astris / Serial-Panic-Symbole | in MobileDevice-Strings (MRE-Kontext) | **[OK]** |
| `Mercury.framework is not available.` | Host-String | **[OK]** |

### 3.2 Entitlements

| Komponente | Relevante Entitlements | DFU-spezifisch? | Stufe |
|------------|------------------------|-----------------|-------|
| AMPDevicesAgent | `com.apple.amp.devices.client`, IOKit USB-Port-Zugriff | **Kein** EnterDFU-Entitlement; nutzt PutIntoDFU ohnehin nicht | **[OK]** |
| CoreDeviceService | `com.apple.private.CoreDevice.devicecontrol`, `canModifyInternalConfiguration`, … | generisches Device-Control, kein DFU-Key | **[~]** |
| MobileDevice (Framework) | keine extrahierten Entitlements | — | **[OK]** |
| Factory Debug (Baseband) | `BasebandEnableFactoryDebug` / „Factory Debug entitlement“ | **Anderer** Kontext, nicht PutIntoDFU-Gate | **[~]** |

### 3.3 API Availability / Blacklist / Unsupported

| Mechanismus | Befund für DFU-Pfad | Stufe |
|-------------|---------------------|-------|
| `AMRestorableDeviceCopyAPIAvailability` | existiert; Keys u. a. `Available`, `Not Available`, `AMRestorableDeviceRebootToRecovery` in String-Nachbarschaft — **`PutIntoDFU` als Key in aktuellem strings-Dump nicht separat sichtbar** | **[~]** |
| `Unsupported API` | generischer MobileDevice-String | **[OK]** |
| `SPI not supported on this OS.` | generisch | **[OK]** |
| `Blacklist` / `kAMDAppBlacklistedError` | **App-Install**, nicht Mode-Transition | **[OK]** |
| `kAMDDeviceFamilyNotSupported` | generischer AMD-Code | **[OK]** |
| `kAMDRemoteServicesUnsupportedByHostError` | Remote/RSD-Pfad | **[OK]** |
| CoreDevice Capability-Gate | `RemoteDevice: Capability (…) is not currently supported by this device` | **[OK]** |

### 3.4 Produkt- und Geräte-Identität

| Feld | Wert / Befund | Stufe |
|------|---------------|-------|
| ProductType | `AudioAccessory5,1` in MobileDevice DeviceMap | **[OK]** |
| DeviceClass | `AudioAccessory` | **[OK]** |
| HardwareModel | `B520AP` | **[OK]** |
| CPID / BDID | `0x8006` / `0x22` (Lockdown + IPSW) | **[OK]** |
| IPSW ProductTypeID DFU+Recovery | `0x22008006` | **[OK]** |
| CoreDevice Produktstrings | `AudioAccessory1,2`, `AudioAccessory99,1` — **kein** `5,1` | **[~]** |
| `unsupported device class "AudioAccessory"` | betrifft **Sync-AMDevice**, nicht Restorable-Pfad | **[OK]** |
| Explizites „skip PutIntoDFU for AudioAccessory“ | **nicht** gefunden | **[~]** Abwesenheit |

### 3.5 ProductionFused / InternalBuild / Factory / Session

| Prüfpunkt | Befund | Stufe |
|-----------|--------|-------|
| `Production Fused` / `production fused device` | MobileDevice-Checks für Signing — **nicht** an PutIntoDFU gebunden | **[OK]** |
| `local signing is not available for production fused devices` | Restore/Signing | **[~]** |
| `FactoryActivated` | AMPDevicesAgent-String | **[OK]** Kontext Restore |
| `OSInstallEnvironment` / Factory-Modus am Gerät | lokal `false` (Normalbetrieb) — für API-Namen **nicht** als Pflicht belegt | **[OK]** |
| Lockdown Pairing + Session | für **EnterRecovery** nötig und bestätigt; für **PutIntoDFU** kein Lockdown-Pfad | **[OK]** |
| Restore-Session | `You can't set the proxy credentials callback while a restore is in progress` — parallele Restore-Blockade | **[~]** |

---

## 4. Beantwortung der Schlüsselfragen

### 4.1 Ist `MREPutIntoDFU` zwingend oder nur optional?

| Aspekt | Antwort |
|--------|---------|
| Für **tatsächlichen** DFU-Moduswechsel über `AMRestorableDevicePutIntoDFU` | **Zwingend** — einzige implementierte Aktion im Funktionskörper **[OK]** |
| Als weak import | **Optional** im Linker-Sinne — fehlt auf Consumer-Mac → **stilles No-Op** **[OK]** |
| Alternativer Lockdown-Request | **Nicht** statisch belegt (im Gegensatz zu `EnterRecovery`) **[OK]** |

### 4.2 Gibt es auf diesem Mac einen vollständigen Aufrufpfad bis MobileDevice?

| Stufe | Status |
|-------|--------|
| CoreDevice → `AMRestorableDevicePutIntoDFU` | **[OK]** Symbol-Link vorhanden |
| MobileDevice → Gerät | **[OK]** Negativ — endet an NULL-MRE-Stub |
| devicectl CLI → expliziter DFU-Befehl | **[OK]** Negativ — kein Subcommand |
| AMPDevicesAgent → PutIntoDFU | **[OK]** Negativ |

**Ergebnis:** Pfad bis **MobileDevice-Export ja**, Pfad bis **Geräte-DFU-Request nein**.

### 4.3 Bricht CoreDevice bereits hostseitig ab?

| Gate | Wahrscheinlichkeit | Stufe |
|------|-------------------|-------|
| `EnterDFUCapability` nicht unterstützt | möglich für `AudioAccessory5,1` (fehlender Produktstring, Capability-Fehlertext) | **[~]** |
| Action `EnterDFUAction` registriert | Strings in Framework + Service vorhanden | **[OK]** |
| AppleInternal-Plugin-Pfad | fehlt | **[OK]** |

CoreDevice kann **vor** MobileDevice ablehnen; selbst bei Durchlass wäre MobileDevice auf diesem Host ein No-Op.

### 4.4 Echter Geräte-Request vs. Host-intern?

| Pfad | Geräte-Request? | Stufe |
|------|-----------------|-------|
| `AMRestorableDevicePutIntoDFU` (Consumer) | **Nein** — nur Host-interner NULL-Check | **[OK]** |
| `MREPutIntoDFU` (AppleInternal) | **Ja** — Serial/SWD + Astris (Factory) **[~]** | **[~]** |
| `taDFU` / `deviceinterfaced` | **Nein** — passive USB-Enumeration | **[OK]** |
| `AMRestorePerformDFURestore` | **Ja**, aber nur wenn Gerät **bereits** `AMDFUModeDevice` | **[OK]** |
| `AMDeviceEnterRecovery` | **Ja** — Lockdown; Recovery **bestätigt**, DFU **nicht** | **[OK]** |

### 4.5 Bekannte Rückgabecodes bei fehlenden AppleInternal-Komponenten

| Situation | Beobachtetes / statisches Verhalten | Code / String | Stufe |
|-----------|-------------------------------------|---------------|-------|
| MRE-Dylib fehlt | `AMRestorableDevicePutIntoDFU` → **`return 0`** | kein `kAMD*`-Fehler | **[OK]** |
| Mercury nicht verfügbar | Log-String | `Mercury.framework is not available.` | **[OK]** |
| SPI auf OS | | `SPI not supported on this OS.` | **[OK]** |
| API generisch unsupported | | `Unsupported API` | **[OK]** |
| Remote-Services Host | | `kAMDRemoteServicesUnsupportedByHostError` | **[OK]** |
| CoreDevice Capability | | `Capability (…) is not currently supported by this device` | **[OK]** |
| PutIntoDFU-Fehlertext (wenn MRE da, aber scheitert) | | `Failed to put the device into DFU mode.` (CoreDevice) | **[OK]** |

**Warnung:** Stilles `0` bei fehlendem MRE kann als Erfolg missinterpretiert werden — **ohne** USB-/AMDFUModeDevice-Änderung.

---

## 5. AudioAccessory5,1 — Unterstützung, Ausschluss, Generik

| Aussage | Bewertung | Stufe |
|---------|-----------|-------|
| In MobileDevice DeviceMap / Restorable-Welt | **Ja** — `AudioAccessory5,1`, Board `0x22`, Chip `0x8006` | **[OK]** |
| IPSW DFU-Manifest / `iBSS`/`iBEC` `b520` | **Ja** — Payload vorhanden | **[OK]** |
| Explizit aus PutIntoDFU ausgeschlossen | **Nein** belegt | **[~]** |
| Explizit in CoreDevice EnterDFU-Produktliste | **Nein** — nur `AudioAccessory1,2`, `99,1` | **[~]** |
| Generischer Multi-Produkt-Stack | **Ja** — wie iPhone/iPad, ohne dedizierte HomePod-DFU-API | **[OK]** |
| DFU-USB am HomePod beobachtet | **Nein** — Traces/Sweeps: durchgängig `0x12B0`; Restore ohne DFU | **[OK]** |
| Recovery per Lockdown erreichbar | **Ja** — `AMDeviceEnterRecovery` = `kAMDSuccess` | **[OK]** |

---

## 6. Abgrenzung: DFU vs. Recovery (Runtime-Kontext, read-only)

| Pfad | Beobachtete Sequenz | PutIntoDFU / MRE | Stufe |
|------|---------------------|------------------|-------|
| **Direkter EnterRecovery-Test** | BootedOS `0x12B0` → Recovery | nicht beteiligt | **[OK]** |
| **Finder-Restore-Trace** (`recovery_trace_20260711_142207`) | BootedOS → Recovery → RestoreOS `0x12AC` → BootedOS | **kein** DFU, kein `AMDFUModeDevice` | **[OK]** |
| **PutIntoDFU (hypothetisch)** | BootedOS → DFU-USB (PID **[?]**) | MRE-only; auf Consumer **inaktiv** | **[OK]** / **[?]** |

Recovery und DFU teilen dieselbe IPSW-ProductTypeID `0x22008006`, werden vom Host aber über **unterschiedliche Proxies** und **unterschiedliche aktive APIs** getrennt.

---

## 7. Aussagen-Tabelle

| Aussage | Status | Beweisquelle |
|---------|--------|--------------|
| `AMRestorableDevicePutIntoDFU` exportiert | **[OK]** | `nm -gU MobileDevice` |
| `CoreDevice` importiert PutIntoDFU | **[OK]** | `nm -u CoreDevice` |
| `AMPDevicesAgent` importiert PutIntoDFU **nicht** | **[OK]** | `exports/host_transition_api/callers_imports.txt` |
| `EnterDFUAction` / `EnterDFUCapability` in CoreDevice | **[OK]** | `strings CoreDevice` |
| `libMobileRestoreInternalExtensions.dylib` fehlt | **[OK]** | `exports/host_transition_api/internal_mre.txt` |
| PutIntoDFU ruft nur `MREPutIntoDFU` auf | **[OK]** | `otool -arch arm64e -tV MobileDevice` @ `_AMRestorableDevicePutIntoDFU` |
| Ohne MRE: Rückgabe `0`, kein Geräte-Request | **[OK]** | Disassembly + fehlende Dylib |
| Kein Lockdown-`PutIntoDFU`-Request | **[OK]** | Lockdown-Cluster: `EnterRecovery` ja, `PutIntoDFU` nein |
| `AMDFUModeDevice*` für **bereits** sichtbares DFU | **[OK]** | `exports/restore_orchestrator/mobiledevice_symbols.txt` |
| Passive DFU-Discovery (`taDFU`) | **[OK]** | MobileDevice-Strings, Trace PID-Liste |
| `AudioAccessory5,1` in DeviceMap | **[OK]** | `strings MobileDevice` |
| `AudioAccessory5,1` nicht in CoreDevice DFU-Produktstrings | **[~]** | `strings CoreDevice` |
| DFU am HomePod mini nicht beobachtet | **[OK]** | `recovery_trace_20260711_142207/summary.md`, DFU-Sweeps |
| EnterRecovery funktioniert (Recovery ≠ DFU) | **[OK]** | `docs/HOMEPOD_MINI_RECOVERY_CONFIRMED.md` |
| devicectl ohne `enter-dfu`-Subcommand | **[OK]** | `devicectl manage --help` |
| Stilles `0` bei fehlendem MRE | **[OK]** | Disassembly |
| Ob CoreDevice EnterDFU für 5,1 freigibt | **[?]** | Capability-Modell; kein Live-Call |

---

## 8. Preflight-Empfehlung (keine Aktion)

| Aktion | Preflight-Bewertung |
|--------|---------------------|
| `AMRestorableDevicePutIntoDFU` / `EnterDFUAction` auf Consumer-Mac testen | **Wenig Aussagekraft** — erwartet No-Op oder Capability-Ablehnung; **kein** belastbarer DFU-Nachweis |
| DFU über offiziellen Finder-Restore erwarten | **Nicht** belegt — beobachteter Pfad nutzt Recovery, nicht DFU |
| DFU-USB erzwingen ohne AppleInternal/MRE | **Statisch nicht unterstützt** auf diesem Host |
| Nächster sinnvoller read-only Schritt | USB/Host-Logs **falls** Gerät **extern** in DFU erscheint (`AMDFUModeDevice`, `taDFU`-Callbacks) |

---

## 9. Grenzen

- Kein Disassembly von CoreDevice-Swift (`putIntoDFU`) — Routing über Symbol-Import belegt, Capability-Logik nur über Strings.
- Kein Live-Aufruf (Projektconstraint eingehalten).
- Dynamisches `dlsym`/XPC kann zusätzliche Caller verbergen.
- Ob ein zukünftiges AppleInternal-System MRE lädt und DFU für `AudioAccessory5,1` ausführt, ist **ohne Internal-Hardware [?]**.

---

## 10. Artefakt-Verweise

| Pfad | Inhalt |
|------|--------|
| `exports/host_transition_api/summary_callers.txt` | Caller-Kurzliste |
| `exports/host_transition_api/focused_transitions.txt` | EnterDFU / PutIntoDFU Strings |
| `exports/host_transition_api/internal_mre.txt` | MRE-Dylib-Abwesenheit |
| `exports/host_transition_api/context_windows.txt` | String-Nachbarschaft API-Availability |
| `docs/HOST_TRANSITION_API_ANALYSIS.md` | Übergeordnete Übergangs-API-Analyse |
| `docs/HOMEPOD_MINI_RECOVERY_CONFIRMED.md` | Recovery runtime (Kontrast zu DFU) |
| `exports/recovery_trace_20260711_142207/summary.md` | Restore ohne DFU |
