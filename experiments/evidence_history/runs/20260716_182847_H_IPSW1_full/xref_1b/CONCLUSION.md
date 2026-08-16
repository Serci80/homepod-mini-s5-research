# H-IPSW-1b — Xrefs: `isUsingWiredEthernet` / `homepodDemoMode`

**Basis:** Extrakte aus `20260716_182847_H_IPSW1_full`  
**Artefakte:** `xref_1b/`  
**Gerätetest:** `xref_1b/device_corr_20260716_184449/` (Korrelation, kein neues A/B)

---

## 1. `isUsingWiredEthernet`

### ✔ bestätigt (Ownership & Mechanik)

| Element | Befund |
|---------|--------|
| Klasse | `MRDNetworkMonitor` in **`mediaremoted`** |
| API | `@property (readonly) isUsingWifi` / `isUsingWiredEthernet` |
| Owner | `MRDGroupSessionServer._networkMonitor` |
| Implementierung | **Network.framework**: `NWPathMonitor` + `NWPath.usesInterfaceType(.wiredEthernet)` / `.wifi` (undefined Swift-Symbole in `mediaremoted`) |

Das ist **kein** Lockdown-`HostAttached`-Check und **kein** direkter USB-PID-Test. Es ist ein **Netzwerk-Pfad-Typ** (wired ethernet vs wifi).

### ⚠ wahrscheinlich (Bezug USB-Gate)

Unter Mac-USB existieren Geräte-seitig USB-**NCM**-Interfaces → für `NWPath` typischerweise **wiredEthernet**.  
Power-only: NCM weg → nur WiFi → `isUsingWiredEthernet` ⚠ false.

**Wichtig vs. altem Negativbefund:** Host-`ifconfig` NCM-Flicker (#11) ändert den **Geräte**-NWPath nicht → erklärt, warum Flicker das Gate nicht öffnete, ohne die Wired-Hypothese zu töten.

### ❓ unbekannt

- Welche Methoden **lesen** `-[MRDNetworkMonitor isUsingWiredEthernet]` und steuern AirPlay/RTSP (ObjC-Stub-Xrefs unvollständig; Selector nicht im Symtab).
- Ob `MRDGroupSessionServer` der einzige Consumer ist (Name legt Group-Session nahe, nicht zwingend RTSP-Listener).

### ❌ widerlegt

- Gleichsetzung `isUsingWiredEthernet` ≡ `HostAttached` (unterschiedliche Schichten).

---

## 2. `homepodDemoMode`

### ✔ bestätigt

| Symbol | Ort | Verhalten |
|--------|-----|-----------|
| `-[MRUserSettings homepodDemoMode]` | `MediaRemote.framework` @ `0x189d1e4d4` | `ldrb w0,[x0,#0x2d]` — **nur Ivar-Byte**, kein IOKit/USB |
| `-[MRUserSettings setHomepodDemoMode:]` | @ `0x189d1e4dc` | `strb w2,[x0,#0x2d]` — reiner Setter |
| Ivar | `OBJC_IVAR_$_MRUserSettings._homepodDemoMode` | Offset konsistent mit `#0x2d` |
| `-[MRPlayerPath isHomepodDemoApplication]` | MediaRemote | Bundle-ID-Vergleich gegen Demo-Apps |
| `_MRProcessIsHomePodCannedDemo` | MediaRemote | `processName containsString:` → `HomePodCannedDemo` / `ChannelDemoCap` |
| Strings | `com.apple.HomePodCannedDemo`, `com.apple.ChannelDemoCap`, `homepodDemoApplication` | Store-/Channel-Demo, nicht USB-Host |

### ⚠ wahrscheinlich

`homepodDemoMode` steuert **Retail/Canned-Demo**, nicht das Mac-USB-Consumer-Gate. Kein USB/NCM in der Getter/Setter-Disassembly.

### ❌ widerlegt (als USB-Gate-Ursache)

Direktkausalität `Mac-USB → setHomepodDemoMode:` aus dem Code der Accessor-Methoden — **nicht** vorhanden (nur Speicherbyte).

---

## 3. Brücke zu AirPlayReceiver

### ✔ bestätigt

In `AirPlayReceiver` existieren UI-Controller-Property-Keys:

- `_kAPReceiverUIControllerProperty_IsWiredLink` (`IsWiredLink`)
- `_kAPReceiverUIControllerProperty_DemoDeviceInfo` (`DemoDeviceInfo`)
- plus `screenDemoMode` / `ScreenDemoMode` (Screen-Pfad)

`IsWiredLink` kommt in **MediaRemote-Strings nicht** vor → Property lebt im Receiver; Setter-Pfad ❓ (arm64e Fixups, keine einfachen Pointer-Xrefs).

---

## 4. Gerätetest (Korrelation)

Probe `H_IPSW1b_device_corr` @ 2026-07-16T16:44:49Z:

| Messwert | Wert |
|----------|------|
| USB | `0x12B0` sink 500 |
| NCM | 2 ifaces |
| RTSP :7000 | 0 |
| AirPlay Browse/Resolve | 0/0 |

✔ Korreliert mit Hypothese „Mac-USB + NCM ⇒ wired path verfügbar + Gate zu“.  
Nicht neu gegenüber G5b — dient nur der **Bindung** an die Code-Hypothese.

`IsWiredLink` / `isUsingWiredEthernet` sind **ohne Pod-Shell nicht auslesbar** → direkter Live-Proof der Property ❓ BLOCKED ohne Device-Log/Shell.

---

## 5. Leitfrage — Update

| Eigenschaft für Gate-Zustand | Status |
|------------------------------|--------|
| USB-Datenhost-Enum + NCM (Live) | ✔ |
| Device: NWPath `wiredEthernet` (`MRDNetworkMonitor`) | ⚠ starker Kandidat |
| Device: `homepodDemoMode` | ❌ unwahrscheinlich für Mac-USB-Gate |
| AirPlayReceiver `IsWiredLink` Property | ⚠ semantische Brücke; Verdrahtung ❓ |
| Fremdhost ohne NCM/Apple-Stack | H-PROP-1 BLOCKED |

---

## 6. Nächster Gain (ohne Repeat)

1. **H-IPSW-1c:** Caller von `isUsingWiredEthernet` / Writer von `IsWiredLink` (tiefere arm64e-Ref-Auflösung oder `ipsw` xref-Cache).  
2. Optional: Host-`log stream` während Unplug (Operator) auf `mediaremote`/`airplay` — nur wenn neue Log-Hypothese.
