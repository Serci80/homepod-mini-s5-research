# Host-Übergangs-APIs — PutIntoDFU / RebootToRecovery / EnterRecovery

**Ziel:** Klären, wer die drei Übergangs-APIs aufruft, ob sie für `AudioAccessory5,1` vorgesehen sind, welche Voraussetzungen (Rechte, Session, Factory) gelten, und ob es echte Übergänge oder nur generische Wrapper sind.  
**Methode:** nur Lesen (nm/otool/strings/codesign + vorhandene Trace-/Lockdown-Befunde). Keine API-Aufrufe am Gerät.  
**Quellen:** MobileDevice 1827.100.17.100.1, AMPDevicesAgent, AMPDeviceDiscoveryAgent, CoreDevice; Trace `homepod_trace_20260711_124904`; `docs/HOST_STATE_MACHINE_ANALYSIS.md`.  
**Artefakte:** `exports/host_transition_api/`.

Vertrauensstufen: **`[OK]`** · **`[~]`** · **`[?]`**

---

## Kurzantwort

| Frage | Antwort |
|-------|---------|
| Wer ruft auf? | `EnterRecovery` → **AMPDevicesAgent**; `PutIntoDFU` → **CoreDevice**; `RebootToRecovery` → **kein externer Importer** auf diesem Host gefunden |
| Funktioniert mit AudioAccessory5,1? | In der Geräte-Map **ja vorgesehen** **[OK]**; Lauf am HomePod **nicht beobachtet** **[?]** |
| Rechte / Session / Factory? | Klassische Lockdown-**Session** für EnterRecovery **[OK]**; PutIntoDFU hat zusätzliche **AppleInternal/MRE**-Spur **[OK]**; Factory-Modus am Gerät (`OSInstallEnvironment`) **nicht** nötig für die API-Namen, und lokal `false` **[OK]** |
| Echt oder nur Wrapper? | **Echte Übergangs-APIs** im generischen Multi-Produkt-Stack; Finder-Restore orchestriert eher über `AMRestorableDeviceRestore` + `AMRestorePerform*`, nicht über alle drei APIs gleichermaßen |

---

## 1. Die drei APIs

| API | Export in MobileDevice | Rolle |
|-----|------------------------|-------|
| `AMDeviceEnterRecovery` | ja (`T`) | Lockdown-Request `EnterRecovery` nach Connect/StartSession → BootedOS→Recovery |
| `AMRestorableDeviceRebootToRecovery` | ja (`T`) | Restorable-Wrapper; intern `MDRemoteServiceRebootToRecovery*`; braucht `mdrsDevice` |
| `AMRestorableDevicePutIntoDFU` | ja (`T`) | Restorable → DFU; CoreDevice-Action `EnterDFU`; weak-Import `_MREPutIntoDFU` (AppleInternal) |

Verwandte, aber andere APIs (nicht Gegenstand, aber Kontext):

| API | Caller | Rolle |
|-----|--------|-------|
| `AMRestorableDeviceRestore` | AMPDevicesAgent | High-Level-Orchestrator Restore |
| `AMRestorePerformDFURestore` / `…RecoveryModeRestore` / `…RestoreModeRestore` | AMPDevicesAgent | Stufen **nach** Mode-Erscheinen |
| `AMRecoveryModeDeviceSetAutoBoot` + `Reboot` | AMPDevicesAgent | Recovery→…, wenn Gerät **schon** in Recovery |

---

## 2. Wer ruft auf?

### 2.1 `AMDeviceEnterRecovery`

| Caller | Beleg | Stufe |
|--------|-------|-------|
| **AMPDevicesAgent** | `nm -u` importiert `_AMDeviceEnterRecovery`; Log `AMDeviceEnterRecovery failed (0x%08X)` direkt neben `AMDeviceConnectAndStartSession failed` | **[OK]** |
| AMPDeviceDiscoveryAgent | importiert **nicht**; hat nur Text `switching to recovery mode for device` | **[OK]** Discovery, kein Enter |
| CoreDevice / MobileDeviceUpdater | importieren **nicht** | **[OK]** |

Zusätzlicher Recovery-Pfad im Agent (anderer Code):

```
AMPDevicesAgent: Entering recovery mode, device %p
  → AMRecoveryModeDeviceSetAutoBoot(..., false)
  → AMRecoveryModeDeviceReboot(...)
```

Das ist **kein** `EnterRecovery`, sondern Steuerung eines bereits vorhandenen `mRecoveryDeviceRef` (State-Machine-Wartezustände wie `kRestoringWaitingForRecoveryModeAppearance`). **[OK]**

### 2.2 `AMRestorableDevicePutIntoDFU`

| Caller | Beleg | Stufe |
|--------|-------|-------|
| **CoreDevice.framework** | Import `_AMRestorableDevicePutIntoDFU`; Strings `EnterDFUAction`, `EnterDFUCapability`, `com.apple.coredevice.action.enterdfu`, `Failed to put the device into DFU mode.` | **[OK]** |
| CoreDeviceService.xpc | Strings `EnterDFUAction` / Action-ID; importiert PutIntoDFU **nicht** direkt (läuft über Framework) | **[~]** |
| AMPDevicesAgent | importiert PutIntoDFU **nicht** | **[OK]** Negativ |

Weak-Link in MobileDevice:

```
/Library/Apple/usr/appleinternal/lib/libMobileRestoreInternalExtensions.dylib  (weak)
  → _MREPutIntoDFU (+ Astris/Serial-Panic-Symbole)
```

Auf diesem Host: **Datei fehlt** **[OK]**. PutIntoDFU ist also an eine **interne Factory/Astris-Erweiterung** gekoppelt (zumindest als optionale Implementierung); der öffentliche Export bleibt trotzdem stehen.

### 2.3 `AMRestorableDeviceRebootToRecovery`

| Caller | Beleg | Stufe |
|--------|-------|-------|
| Externe Importer (AMPDevicesAgent, Discovery, CoreDevice, MobileDeviceUpdater, `devicectl`) | **keine** gefunden | **[OK]** Negativ auf diesem Host |
| MobileDevice intern | Export + `__thr_AMRestorableDeviceRebootToRecovery`; Fehler: `Can't reboot to recovery with NULL mdrsDevice`; Proxy-Fehler `[MDRemoteServiceRebootToRecovery] …` | **[OK]** Implementierung vorhanden |

**Bewertung:** Auf Consumer-macOS ist `RebootToRecovery` eher **SPI ohne sichtbaren Apple-UI-Caller** (oder nur indirekt/dynamisch). Der Finder-/AMP-Pfad nutzt nachweislich `EnterRecovery` + Recovery-Device-Reboot, nicht diesen Symbol-Import. **[~]**

### 2.4 Aufrufgraph (Host)

```
Finder / Apple Devices / Music
        │
        ▼
 AMPDevicesAgent
   ├─ AMDeviceConnectAndStartSession ──► AMDeviceEnterRecovery     [BootedOS→Recovery]
   ├─ AMRestorableDeviceRestore        ──► (intern MobileDevice-SM)
   ├─ AMRestorePerformDFURestore       ──► wenn DFU-Device da
   ├─ AMRestorePerformRecoveryModeRestore
   └─ AMRecoveryModeDeviceSetAutoBoot/Reboot  [schon in Recovery]

 CoreDevice (devicectl / Xcode-Pfad)
   └─ EnterDFUAction ──► AMRestorableDevicePutIntoDFU

 MobileDevice (intern / SPI)
   └─ AMRestorableDeviceRebootToRecovery ──► MDRemoteServiceRebootToRecovery
         (braucht mdrsDevice; kein externer Importer gefunden)

 Optional AppleInternal (fehlt hier)
   └─ MREPutIntoDFU / Astris
```

---

## 3. AudioAccessory5,1 — vorgesehen oder fremd?

### 3.1 Was belegt ist

| Befund | Stufe |
|--------|-------|
| DeviceMap-Eintrag `BoardID 0x22` / `ChipID 0x8006` / `ProductType AudioAccessory5,1` / `SDKPlatform appletvos` in MobileDevice | **[OK]** |
| Restorable-Attach: `ATTACHED BootedOS AudioAccessory` + `product ID = 0x12b0` | **[OK]** Trace |
| Sync-`AMDevice`-Pfad: `unsupported device class "AudioAccessory"` (ignoriert) | **[OK]** — betrifft Sync, nicht Restorable |
| IPSW `SupportedProductTypeIDs.DFU/Recovery = 0x22008006` | **[OK]** |
| Keine String-Gating-Regel „AudioAccessory → skip EnterRecovery/PutIntoDFU“ gefunden | **[~]** Abwesenheit ≠ Beweis |

### 3.2 Was gegen „einfach funktioniert“ spricht

| Befund | Stufe |
|--------|-------|
| Trace: kein `EnterRecovery` / `PutIntoDFU` / `RebootToRecovery` / PID-Wechsel | **[OK]** Negativ |
| CoreDevice kennt Produktstrings `AudioAccessory1,2` / `99,1`, **nicht** `5,1` | **[~]** EnterDFU-Capability kann geräteweise fehlen (`Capability … is not currently supported by this device`) |
| HomePod-DFU-USB-PID öffentlich/lokal unbekannt; Discovery pollt generische `0x12xx` | **[?]** / **[OK]** Discovery |
| `OSInstallEnvironment = false` (Normalbetrieb) | **[OK]** |

### 3.3 Fazit Kompatibilität

Die APIs sind **nicht iPhone-only-Stubs**: AudioAccessory5,1 steckt in derselben Restorable-/DeviceMap-Welt. Ob ein Aufruf am gekoppelten HomePod mini den USB-Zustand wirklich wechselt, ist **ohne Live-Aufruf offen** **[?]**.  
Für den offiziellen Finder-Restore ist der relevante Orchestrator **`AMRestorableDeviceRestore`**, nicht zwingend alle drei Einzel-APIs.

---

## 4. Rechte, Session, Factory-Modus

### 4.1 `AMDeviceEnterRecovery`

| Voraussetzung | Beleg | Stufe |
|---------------|-------|-------|
| **Lockdown-Session** | String-Cluster `StartSession` / `SessionID` / `EnterRecovery`; Agent: ConnectAndStartSession → EnterRecovery | **[OK]** |
| Pairing | Agent-Pfad setzt Session voraus; HomePod ist gepaart und Session für GetValue möglich | **[OK]** Inventar |
| BootedOS-AMDevice | `Can't get AMDeviceRef since device is not in state kAMRestorableDeviceStateBootedOS` | **[OK]** |
| Spezielle „EnterRecovery“-Entitlement | In AMPDevicesAgent-Entitlements **nicht** als eigener Key; Agent ist Apple-signiert mit u. a. `com.apple.amp.devices.client` | **[~]** Prozess-Privileg, kein sichtbares Recovery-Entitlement |
| Factory-Modus am Gerät | API-Name verlangt ihn nicht; Gerät hat `OSInstallEnvironment=false` | **[OK]** |

### 4.2 `AMRestorableDeviceRebootToRecovery`

| Voraussetzung | Beleg | Stufe |
|---------------|-------|-------|
| **`mdrsDevice` (MDRemoteServiceDevice)** | `Can't reboot to recovery with NULL mdrsDevice` | **[OK]** |
| Remote/RSD-Pfad | `MDRemoteServiceRebootToRecovery`, Frameworks RemoteServiceDiscovery/RemoteXPC (weak) | **[~]** |
| Restore läuft | Proxy-Credentials-Callback während Restore blockiert (`You can't set the proxy credentials callback while a restore is in progress`) — benachbart, nicht identisch | **[~]** |
| Factory | kein direkter Factory-Gate-String an dieser API | **[?]** |

HomePod hat NCM/RSD — ein `mdrsDevice` ist **plausibel**, aber nicht aus dem Trace belegt. **[~]** / **[?]**

### 4.3 `AMRestorableDevicePutIntoDFU`

| Voraussetzung | Beleg | Stufe |
|---------------|-------|-------|
| CoreDevice **EnterDFUCapability** | Capability-Modell; Fehlertext bei Fehlschlag | **[OK]** Framework |
| Optional **AppleInternal MRE** | weak `libMobileRestoreInternalExtensions.dylib` / `_MREPutIntoDFU` / Astris — **fehlt** auf Consumer-Mac | **[OK]** |
| Factory-Debug (andere Pfade) | z. B. Baseband „Factory Debug entitlement“ — **nicht** an PutIntoDFU gebunden | **[~]** verwandt, anderer Kontext |
| Restore-Session | AMPDevicesAgent ruft PutIntoDFU nicht; wartet auf DFU-Appearance in der SM | **[OK]** |

### 4.4 Kurz: was braucht <REDACTED_NAME>?

```
EnterRecovery:     Pairing + Lockdown-Session + BootedOS-AMDevice     [Voraussetzungen OK am Gerät]
RebootToRecovery:  Restorable + mdrsDevice                             [mdrs ?]
PutIntoDFU:        CoreDevice-Capability (+ ggf. MRE nur Internal)     [Capability für 5,1 ?]
Factory-Modus:     für diese drei API-Namen nicht als Pflicht belegt; lokal false
```

---

## 5. Echte Übergänge oder nur Wrapper?

| Aussage | Bewertung |
|---------|-----------|
| Leere Stubs nur für andere Geräte? | **Nein** — volle Implementierung, Fehlerpfade, Threads (`__thr_…`), Mode-Proxies | **[OK]** |
| HomePod-spezifische dedizierte APIs? | **Nein** — generischer Multi-Produkt-Stack; Auswahl über DeviceMap / ProductTypeID | **[OK]** |
| Finder-Restore = direkter PutIntoDFU-Call? | **Unwahrscheinlich** — Agent importiert PutIntoDFU nicht; nutzt Restore + Perform* + EnterRecovery / Recovery-Reboot | **[OK]** / **[~]** |
| Alle drei gleich „der“ HomePod-Weg? | **Nein** — unterschiedliche Caller und Transportwege (Lockdown vs MDRemoteService vs CoreDevice/MRE) | **[OK]** |

Damit: **echte Zustandsübergangs-APIs**, aber als **gemeinsame Wrapper** über viele Apple-Geräteklassen. Ob AudioAccessory5,1 jeden Wrapper erfolgreich durchläuft, ist die offene Runtime-Frage (T1/T2), nicht die Existenzfrage.

---

## 6. Bezug Trace / T1–T2

| Lücke | API-Analyse |
|-------|-------------|
| **T1** BootedOS→DFU | PutIntoDFU existiert; Caller = CoreDevice, nicht AMPDevicesAgent; MRE-Internal fehlt; HomePod-Lauf **[?]** |
| **T2** BootedOS→Recovery | EnterRecovery = AMP-Pfad mit Session; RebootToRecovery = SPI/mdrs ohne sichtbaren Caller; Trace ohne Ausführung **[OK]** Negativ |

---

## 7. Grenzen

- Kein Disassembly der Funktionskörper (nur Symbole/Strings/Imports/Entitlements).
- Kein Live-Aufruf der drei APIs (Projektconstraint).
- Dynamisches `dlsym` / XPC-indirekte Calls können Caller verbergen — deshalb „kein Importer gefunden“ ≠ „nie genutzt“.
- Ob `AMRestorableDeviceRestore` intern PutIntoDFU/RebootToRecovery aufruft, ist ohne Reverse Engineering **[?]**.

---

## 8. Artefakte

| Datei | Inhalt |
|-------|--------|
| `exports/host_transition_api/summary_callers.txt` | Caller-Kurzliste |
| `exports/host_transition_api/focused_transitions.txt` | Imports/Strings/Entitlements |
| `exports/host_transition_api/context_windows.txt` | String-Nachbarschaft EnterRecovery / PutIntoDFU / MRE |
| `exports/host_transition_api/internal_mre.txt` | AppleInternal-MRE-Abwesenheit |
| `docs/HOST_STATE_MACHINE_ANALYSIS.md` | übergeordnete SM |
