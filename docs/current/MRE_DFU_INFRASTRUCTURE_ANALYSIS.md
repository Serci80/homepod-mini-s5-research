# MRE / DFU-Infrastruktur — statische Analyse (Consumer-Mac)

**Datum:** 2026-07-11  
**Methode:** `otool`, `nm`, `strings`, vorhandene Export-Artefakte — **keine** Live-API, **keine** Gerätebefehle  
**Runtime-Bestätigung:** `docs/DFU_PUTINTO_RUNTIME_TEST.md` → **`confirmed_noop_without_MRE`**

**Referenzgerät:** HomePod mini · `AudioAccessory5,1` · `B520AP` · CPID `0x8006` · BDID `0x22` · IPSW ProductTypeID `0x22008006`

**Vertrauensstufen:** **[OK]** belegt · **[~]** plausibel · **[?]** offen

---

## 1. Kurzfazit

| Komponente | Auf Consumer-Mac | Rolle für PutIntoDFU |
|------------|------------------|----------------------|
| `AMRestorableDevicePutIntoDFU` | exportiert in MobileDevice | **Einstieg** — prüft MRE-Zeiger, sonst `return 0` |
| `libMobileRestoreInternalExtensions.dylib` | **fehlt** | **Zwingend** für echte DFU-Aktion |
| `_MREPutIntoDFU` | weak import, **NULL** | Einzige implementierte Geräteaktion im Stub |
| `AMRestorableDeviceCopySerialDeviceSWDName` | exportiert | Nur aufgerufen **wenn** MRE geladen |
| Astris / SWD-Fixture-Namen | Strings in MobileDevice | **Factory-/Service-Hardware**, nicht USB-Recovery |
| `Mercury.framework` | **Binary vorhanden** | XPC/IPC-Hilfsframework; **nicht** PutIntoDFU-Backend |
| `AMDFUModeDevice*` | exportiert | **Passiv** — Gerät muss **bereits** als DFU-USB erscheinen |
| AudioAccessory5,1 / T8006 | DeviceMap + IPSW | Unterstützt als Restorable; **kein** Consumer-DFU-Pfad ohne MRE |

---

## 2. Runtime-Bestätigung (Consumer-Host-No-Op)

Aus `phase2_put_into_dfu.txt` (2026-07-11T19:25:09Z):

```
SENDING    AMRestorableDevicePutIntoDFU
AMRestorableDevicePutIntoDFU    0x00000000    kAMDSuccess
PUT_INTO_DFU_SENT    yes
```

| Beobachtung | Wert |
|-------------|------|
| Aufrufe | **1×** |
| RC | `kAMDSuccess` |
| MRE | NULL |
| PID | `0x1281` → `0x1281` |
| AMDFUModeDevice | nein |
| Verdict | **`confirmed_noop_without_MRE`** |

---

## 3. `libMobileRestoreInternalExtensions`

### 3.1 Pfad und Abwesenheit

| Pfad | Status |
|------|--------|
| `/Library/Apple/usr/appleinternal/lib/libMobileRestoreInternalExtensions.dylib` | **nicht vorhanden** **[OK]** |
| `/Library/Apple/usr/appleinternal/lib/` | Verzeichnis **fehlt** |
| Weak-Link in MobileDevice | `@loader_path/…/libMobileRestoreInternalExtensions.dylib` **[OK]** |

Quelle: `exports/host_transition_api/internal_mre.txt`, Host-`ls`.

### 3.2 Erwartete Symbole (weak, aus MobileDevice-Import)

| Symbol | Kontext |
|--------|---------|
| `_MREPutIntoDFU` | DFU-Übergang via Serial/SWD |
| `_MREAstrisCreateConnection` | Apple Astris Debug-Probe |
| `_MREAstrisGetConnectionStatus` | Verbindungsstatus |
| `_MREAstrisReleaseConnection` | Teardown |
| `_MRESerialDeviceDidPanic` | Panic-Erkennung über Serial |
| `_MRESerialDeviceCopyPanicDump` | Panic-Dump |

Quelle: `exports/host_transition_api/mre_and_targeted_callers.txt`, `nm -u MobileDevice`.

---

## 4. `_AMRestorableDevicePutIntoDFU` — Disassembly

**MobileDevice 1827.100.17, arm64e @ `0x1524ac`:**

```asm
_AMRestorableDevicePutIntoDFU:
    ldr  x8, [_MREPutIntoDFU]      ; Funktionszeiger
    cbz  x8, return_zero           ; NULL → sofort RC=0
    bl   AMRestorableDeviceCopySerialDeviceSWDName   ; x0 = SWD-Name
    bl   MREPutIntoDFU             ; x0 = SWD-Name
    CFRelease(swdName)
return_zero:
    return x0                        ; 0 wenn MRE fehlt
```

| Eigenschaft | Bewertung |
|-------------|-----------|
| Lockdown `{Request: PutIntoDFU}` | **Nicht** im Funktionskörper **[OK]** |
| USB/taDFU direkt | **Nicht** im Funktionskörper **[OK]** |
| `CopySerialDeviceSWDName` bei NULL-MRE | **Wird nicht aufgerufen** **[OK]** |
| Consumer-Verhalten | **`return 0`** ohne Fehlercode **[OK]** — runtime bestätigt |

---

## 5. `AMRestorableDeviceCopySerialDeviceSWDName`

**Kette (arm64e @ `0x14803c`):**

```
AMRestorableDeviceCopySerialDeviceSWDName(restorable)
  → AMRestorableDeviceCopyPSDProbe(restorable)
  → PSDProbeCopySWDName(probe)
  → CFRelease(probe)
```

| Aspekt | Befund |
|--------|--------|
| „SWD“ | **Serial Wire Debug** — Factory-/Lab-Fixture-Identität, nicht USB-Produktname |
| „PSDProbe“ | Purple Service Debug / Probe-Kontext (Apple-intern) |
| Consumer ohne Fixture | Liefert vermutlich NULL/leer — **irrelevant**, da MRE-Pfad ohnehin nicht betreten wird |
| Export | `_AMRestorableDeviceCopySerialDeviceSWDName`, `_AMRestorableDeviceCopySerialDevicePath` **[OK]** |

### 5.1 SWD-Fixture-Codenames in MobileDevice-Strings

| String | Interpretation |
|--------|----------------|
| `GorillaSWD` / `Gorilla` | Factory-Debug-Plattform-Codename |
| `KongSWD` / `Kong` | „ |
| `KanziSWD` / `Kanzi` | „ |
| `ChimpSWD` / `Chimp` | „ |
| `PoodleSWD` / `Poodle` | „ |
| `KobaSWD` / `Koba` | „ |
| `ParrotSWD` / `Parrot` | „ |
| `HIDBridgeSWD` / `HIDBridge` | SWD-over-HID-Brücke |
| `SWD update failure` | Firmware-Update der Debug-Bridge |
| `Updating SWDHID` | HID-SWD-Update-Pfad |

**Schluss:** PutIntoDFU adressiert **physische Service-/Manufacturing-Hardware** (SWD-Name → MRE), nicht den normalen USB-Recovery-Proxy des HomePod.

### 5.2 Verbindungs-Topologie: SWDName → MRE → Fixture (statisch)

#### Direkte Kette (PutIntoDFU)

```
AMRestorableDevicePutIntoDFU(restorable)
  │ cbz _MREPutIntoDFU → return 0          ← Consumer stoppt hier
  ├─ AMRestorableDeviceCopySerialDeviceSWDName
  │    └─ AMRestorableDeviceCopyPSDProbe
  │         └─ USB LocationID (vom Restorable-Ref)
  │         └─ PSDProbeCopyProbeForUSBLocationID
  │              └─ PSProbeCopySWDName
  │                   └─ IOKit PSIORegistryEntry → _probeSWDType → "GorillaSWD" …
  └─ MREPutIntoDFU(swdName)                ← libMobileRestoreInternalExtensions
       └─ [fehlende Dylib] physische SWD/UART-Aktion am Fixture
```

| Stufe | Komponente | Verbindung | Beleg |
|-------|------------|------------|-------|
| 1 | **Restorable-Ref** | liefert USB-LocationID | `CopyPSDProbe` @ `0x148078` → `GetLocationID` |
| 2 | **PSDProbe / PSProbe** | mappt USB → IOKit-Registry | `PSDProbeCopyProbeForUSBLocationID` |
| 3 | **SerialDeviceSWDName** | CFString, z. B. `GorillaSWD` | `PSProbeCopySWDName` → `_probeSWDType`, IOKit `parentInPlane:` |
| 4 | **MREPutIntoDFU** | **einziger** PutIntoDFU-Backend-Aufruf | Stub @ `0x1524ac`, `bl MREPutIntoDFU` mit x0=swdName |
| 5 | **Fixture (physisch)** | SWD-Debug-Bridge am Mac/Fixture | Codenames in Strings; **nicht** USB-Recovery-PID |

**Parallele Serial-Pfade (gleiche PSDProbe-Basis, andere Export-API):**

| API | MRE-Aufruf | Zweck |
|-----|------------|-------|
| `CopySerialDeviceSWDName` | `MREPutIntoDFU` | DFU-Übergang |
| `CopySerialDevicePath` | — | BSD-Serial-Pfad (`PSDProbeCopyBSDSerialPath`) |
| Restore-Aktivität @ `0x1468a8` | `MREAstrisCreateConnection(swdName)` | Astris-Debug-Session (offset `0x130` am Restorable) |
| Panic-Handler @ `0x142390` | `MRESerialDeviceDidPanic*` | Panic über Serial/Astris |

**Wichtig:** `MREAstrisCreateConnection` ist **Geschwister** von `MREPutIntoDFU`, **nicht** downstream davon. Beide konsumieren denselben SWD-Namen; Astris hängt an Restore-Lifecycle, PutIntoDFU an der expliziten DFU-API.

#### Mercury — **nicht** in der PutIntoDFU-Kette

```
__AMDRemotePairingSupportedOnHost @ 0x156484
  → RemoteServiceDiscovery dlopen OK?
  → Mercury dlopen OK?          ← ___MercuryLibrary_block_invoke @ 0x15669c
  → macOS ≥ 13?
  → RemotePairing dlopen OK?
  → RemoteXPC / Netz-Pairing freigeben
```

| Prüfung | Ergebnis |
|----------|----------|
| `Mercury` in `PutIntoDFU`-Disassembly | **Nein** **[OK]** |
| `Mercury` in `CopySerialDeviceSWDName` | **Nein** **[OK]** |
| `Mercury` in `MREAstrisCreateConnection`-Pfad | **Nein** **[OK]** |
| Mercury-Symbole (`RemoteDeviceBrowser`, XPC) | IPC für **Remote Pairing**, nicht SWD/DFU |
| String „Mercury.framework is not available.“ | Fehlerpfad in `__AMDRemotePairingSupportedOnHost`, wenn `dlopen` fehlschlägt |

**Einordnung:** Mercury steht **parallel** zur MRE/Fixture-Welt — gemeinsamer Kontext „MobileDevice optional dlopen“, aber **keine statische Kante** SWDName → Mercury → Fixture.

#### Physische Schnittstelle (Fixture-Schicht)

| Ebene | Mechanismus | MobileDevice-Beleg |
|-------|-------------|-------------------|
| USB-Gerät (HomePod Recovery `0x1281`) | normale Restorable-Enumeration | `CopyPSDProbe` sucht **Fixture-Probe** zur LocationID |
| IOKit / Dock-Channel | `IOUserDockChannelSerialPortLocation`, `IOUserDockChannelSerialNexusLocation` | Strings + `PSDProbeCopyBSDSerialPathForDockChannel` |
| UART HPM | `uart-hpm-rids`, `UART HPM interface is NULL` | Factory bring-up, non-fatal |
| SWD-Bridge | `GorillaSWD`, `KongSWD`, `HIDBridgeSWD`, … | `_probeSWDType` → formatierter SWD-Name |
| Astris (Service-Probe) | `MREAstrisCreateConnection` | JTAG/SWD-Backend in MRE-Dylib **[~]** |

Auf Consumer-Mac **ohne** angeschlossenes Apple-Service-Fixture liefert `CopyPSDProbe` typischerweise **keinen** Probe-Treffer — relevant aber erst, wenn `_MREPutIntoDFU ≠ NULL` (dann würde PutIntoDFU trotzdem scheitern oder no-op sein).

### 5.3 Astris-Strings (MobileDevice)

```
Astris connection status: %d
Astris connection established - status: %d
Astris connection kicked
Astris detected a device panic after a failed restore.
```

Astris = Apples internes JTAG/SWD-Debug-Backendsystem in Restore-/Factory-Umgebungen **[~]** (Strings + Symbol-Nachbarschaft).

---

## 6. `Mercury.framework`

### 6.1 Präsenz auf Consumer-Mac

| Prüfung | Ergebnis |
|---------|----------|
| Pfad | `/Library/Apple/System/Library/PrivateFrameworks/Mercury.framework` — **vorhanden** |
| Binary | Universal (x86_64 + arm64e), ~1.6 MB |
| In MobileDevice-Crash-Stacks | Geladen (Dependency) |

### 6.2 Funktion (statisch)

| Befund | Details |
|--------|---------|
| Swift/XPC-Framework | Symbole: `XPCEndpoint`, `RemoteDeviceBrowser`, `XPCObjectEncoder/Decoder` |
| Bundle-ID-Strings | `com.apple.Mercury.RemoteDeviceBrowser`, `com.apple.dt.mercury` |
| **Kein** `MREPutIntoDFU | **Nicht** in Mercury `nm` |
| MobileDevice-Log | `Mercury.framework is not available.` — Laufzeit-Gating/Entitlement-Pfad, nicht „Datei fehlt“ |

**Schluss:** Mercury ist **IPC/Infrastruktur** (Remote-Device-Browser, XPC-Codierung), **kein** Ersatz für `libMobileRestoreInternalExtensions`. Der String „not available“ bezieht sich auf einen **optionalen Lade-/Entitlement-Pfad** innerhalb MobileDevice/MRE, nicht auf Abwesenheit der Framework-Datei.

---

## 7. SWD / UART / Service-Fixture / Manufacturing

| Mechanismus | Wo | Consumer-Relevanz |
|-------------|-----|-------------------|
| **SWD** (Serial Wire Debug) | `CopySerialDeviceSWDName`, `*SWD`-Codenames | Nur mit MRE + Fixture **[OK]** N/A |
| **UART HPM** | Strings: `uart-hpm-rids`, `UART HPMs not found`, `Invalid UART RID` | Factory/Bring-up; non-fatal wenn fehlt **[~]** |
| **Astris** | MRE-Symbole + Log-Strings | Apple-Service-Hardware **[~]** |
| **PurpleReverseProxy / Socks5** | BuildRoot-Pfade in Strings | Internes Apple-Netz/Proxy **[OK]** Kontext only |
| **Manufacturing** (generisch) | HTML-Artefakte in binären Strings | **Kein** AudioAccessory-spezifischer PutIntoDFU-Hinweis |
| **`S5L8900X` / `WTF.s5l8900xall.RELEASE.dfu`** | MobileDevice-String | **Altes** SoC-DFU-Paket (iPhone-Ära), **nicht** HomePod mini **[OK]** Negativ für AA5,1 |

### 7.1 Externe Apple-Servicehardware (inferiert)

PutIntoDFU-Pipeline (nur mit MRE):

```
RestorableDeviceRef
  → USB LocationID → PSDProbe (IOKit)
  → CopySerialDeviceSWDName  (Fixture-ID: GorillaSWD/KongSWD/…)
  → MREPutIntoDFU(swdName)
  → [MRE-Dylib] physische SWD/UART-Aktion am Fixture
  → Gerät in hardware-DFU (USB-PID ≠ Recovery)
```

Parallele Astris-Session (Restore-Lifecycle, **nicht** PutIntoDFU-Nachfolger):

```
CopySerialDeviceSWDName → MREAstrisCreateConnection → MREAstrisGetConnectionStatus
```

Mercury (Remote Pairing, **separate** Spur):

```
Mercury dlopen → RemotePairing/XPC — kein Bezug zu SWDName oder MREPutIntoDFU
```

Auf Consumer-Mac **ohne** MRE-Dylib endet PutIntoDFU **vor** SWD-Auflösung (NULL-Check @ `0x1524c4`).

---

## 8. Bezug zu `AudioAccessory5,1` und S5 / T8006

### 8.1 Geräte-Identität

| Feld | Wert | Quelle |
|------|------|--------|
| ProductType | `AudioAccessory5,1` | DeviceMap, Lockdown, Runtime |
| HardwareModel | `B520AP` / `b520ap` | Lockdown, IPSW |
| CPID (ChipID) | `0x8006` (32774) | irecovery, Lockdown |
| BDID (BoardID) | `0x22` (34) | irecovery, Lockdown |
| IPSW Platform | `t8006` | `Restore.plist` |
| ProductTypeID | `0x22008006` = `(BDID<<24)\|CPID` | IPSW Manifest |

### 8.2 S5 vs. T8006 vs. S5L8900X

| Bezeichnung | Bedeutung | Bezug PutIntoDFU |
|-------------|-----------|------------------|
| **Apple S5** (Marketing) | SoC-Familie HomePod mini | CPID **`0x8006`**, Platform **`t8006`** **[OK]** |
| **T8006** | Technische Platform-ID in IPSW | `Firmware/dfu/iBSS.b520.RELEASE.im4p` **[OK]** |
| **S5L8900X** | Älterer Chip-String in MobileDevice | Separater DFU-Pfad `%@/dfu/WTF.s5l8900xall.RELEASE.dfu` — **nicht** AA5,1 **[OK]** |
| **b520** | Board-/Image-Suffix | DFU-iBSS/iBEC vorhanden **[OK]** — Payload, kein Host-Einstieg |

**Schluss:** HomePod mini (`AudioAccessory5,1`) ist in **Restorable/DeviceMap** und **IPSW-DFU-Manifesten** abgedeckt, aber der **Consumer-PutIntoDFU-Pfad** nutzt **kein** chip-spezifisches Lockdown — er hängt ausschließlich an **MRE + SWD-Fixture**, die auf diesem Mac fehlen.

### 8.3 AudioAccessory in DeviceMap

MobileDevice-Strings (Auszug):

```
AudioAccessory5,1
AudioAccessory6,1
AudioAccessory1,2
AudioAccessory99,1
AudioAccessory
```

Kein String „skip PutIntoDFU for AudioAccessory“ gefunden **[~]**.

CoreDevice EnterDFU-Produktliste enthält `AudioAccessory1,2`, `99,1` — **nicht** `5,1` **[~]** (Capability-Gate möglich, unabhängig vom No-Op).

---

## 9. Abgrenzung: Passive vs. aktive DFU-Pfade

| Pfad | Aktiv? | AudioAccessory5,1 |
|------|--------|-------------------|
| `AMRestorableDevicePutIntoDFU` → MRE | **Ja** (wenn MRE da) | Generisch; Consumer **No-Op** **[OK]** runtime |
| `AMDeviceEnterRecovery` | **Ja** (Lockdown) | **Bestätigt** Recovery `0x1281` **[OK]** |
| `AMRestorePerformDFURestore` | **Ja** (wenn schon DFU) | Finder nutzt Recovery-Pfad, nicht DFU **[OK]** |
| `taDFU` / `deviceinterfaced` | **Nein** (Discovery) | Lauscht USB; kein Mode-Poke **[OK]** |
| `AMDFUModeDeviceGet*` | **Nein** (lesend) | Erst nach DFU-USB **[OK]** |

---

## 10. Caller-Übersicht (statisch)

| Binary | Importiert `_AMRestorableDevicePutIntoDFU`? |
|--------|---------------------------------------------|
| CoreDevice.framework | **Ja** |
| AMPDevicesAgent | **Nein** |
| devicectl | indirekt via CoreDevice |

Quelle: `exports/host_transition_api/internal_mre.txt`, `callers_imports.txt`.

---

## 11. Offene Punkte

| ID | Frage | Stufe |
|----|-------|-------|
| U1 | Ob `CopySerialDeviceSWDName` für Recovery-only HomePod ohne Fixture jemals sinnvollen SWD-Namen liefert | **[?]** (Pfad auf Consumer unerreicht) |
| U2 | Ob AppleInternal-Mac mit MRE + Fixture AA5,1 in DFU bringt | **[?]** (kein Internal-Hardware-Zugang) |
| U3 | Exakter USB-PID für AA5,1-DFU (`0x1227` generisch vs. anderer PID) | **[?]** — nie beobachtet |
| U4 | CoreDevice `EnterDFUCapability` für `AudioAccessory5,1` | **[?]** |

---

## 12. Artefakt-Verweise

| Pfad | Inhalt |
|------|--------|
| `docs/DFU_PUTINTO_RUNTIME_TEST.md` | Runtime No-Op-Bestätigung |
| `docs/DFU_PATH_PREFLIGHT_ANALYSIS.md` | Preflight vor Runtime |
| `docs/RESTORABLE_CALLBACK_ABI.md` | Callback-Signatur |
| `exports/host_transition_api/internal_mre.txt` | MRE-Abwesenheit |
| `exports/host_transition_api/mre_and_targeted_callers.txt` | Caller + MRE-Symbole |
| `exports/ipsw_AudioAccessory5,1_23L471/` | DFU-iBSS/iBEC, ProductTypeID |
| `exports/put_into_dfu_runtime_20260711_181047/phase2_put_into_dfu.txt` | Send-Log |
| `exports/put_into_dfu_runtime_20260711_181047/evaluation.txt` | Verdict |

---

## 13. Gesamtbewertung

Auf diesem **Consumer-Mac** ist die DFU-Infrastruktur für `AMRestorableDevicePutIntoDFU` **architektonisch vorhanden** (Symbol, CoreDevice-Wiring, IPSW-DFU-Payloads für `AudioAccessory5,1` / T8006 / b520), aber **funktional deaktiviert**:

1. **`libMobileRestoreInternalExtensions.dylib` fehlt** → `_MREPutIntoDFU == NULL`
2. **Stub gibt `kAMDSuccess` zurück** ohne Gerätewirkung — **runtime bestätigt**
3. **Echter DFU-Einstieg** erfordert **AppleInternal MRE + SWD/Astris-Service-Fixture**, nicht USB-Recovery allein
4. **`Mercury.framework`** ist vorhanden, aber **nicht** der MRE-DFU-Backend-Pfad
5. **HomePod mini** bleibt über **EnterRecovery** (`0x1281`) erreichbar; **DFU (`0x1227`)** wurde weder statisch auf Consumer noch in diesem Runtime-Lauf beobachtet

**Verdict:** **`confirmed_noop_without_MRE`**
