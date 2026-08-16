# Phase 3.2 – Recovery Transition Hunt

**Host:** macOS 26.2 (25C56)  
**Datum:** 2026-08-02  
**Policy:** Statische Analyse + Abgleich mit belegten EnterRecovery-/Restore-Läufen; **keine** UVDM-Live-Schreibaufrufe

## Kurzantwort

Der belegte Softwarepfad **BootedOS (`0x12B0`) → USB-Recovery (`0x1281`)** ist **MobileDevice/Lockdown**, nicht AppleUVDM.

| Frage | Antwort | Label |
|-------|---------|--------|
| Ist `mUFC` nur UVDM enable/disable? | **Ja** (`setUVDMMode` → FourCC `mUFC`) | **BELEGT** |
| Löst `resetAccess` nur Endpoint-Reset aus? | **Ja** (`aUFC` mit Reset-Flag `\|2`) | **BELEGT** |
| Separates Reboot-to-Recovery-Kommando? | **Ja** — Lockdown `EnterRecovery` (+ optional `AMRestorableDeviceRebootToRecovery`) | **BELEGT** |
| Läuft Recovery-Wechsel über AppleUVDM? | **Nein** | **BELEGT** |

---

## 1. Aufrufer von setUVDMMode / resetAccess / mUFC / aUFC-Reset

### Kernel (AppleUVDMDriver)

| Symbol | FourCC | Rolle |
|--------|--------|--------|
| `AppleUVDMAceInterface::setUVDMMode(bool, …)` | `mUFC` (`0x4346556d`) | UVDM-Mode enable/disable auf dem PD/UVDM-Pfad |
| `AppleUVDMAceInterface::resetAccess(…)` | `aUFC` + EP-Packing `\|2` | Access-Kanal-Reset am Endpoint |

**Keine** Userspace-Exports in `AppleUVDMLib` für Mode/Reset:

```
AppleUVDMLibPriv: open/close, read/write Access, read/write Stream,
                  getTransportParameters, lockBus/unlockBus
```

Scoped Host-Scan (MobileDevice, AMPDevices, Configurator, libexec, Extensions):  
`setUVDMMode` / `resetAccess` / `mUFC` = **0** Hits außerhalb des Kernel-Ace-Pfads.

→ Diese Calls ändern **nicht** die USB-Product-ID und sind **kein** Recovery-Hebel.

---

## 2. Referenzen AudioAccessory / 0x1281 / Restore / UVDM-UUIDs

| Needle | Treffer (relevant) |
|--------|-------------------|
| `AudioAccessory` / `AudioAccessory5,1` | `MobileDevice`, Configurator, `sharingd`/`rapportd`/`nearbyd` |
| `Apple Mobile Device (Recovery Mode)` | **nur** `MobileDevice.framework` |
| `0x1281` als String | **0** in gescannten Host-Binaries (PID kommt vom Gerät) |
| `AppleUVDMLib` / UUID `10903A4F-…` | **nur** UVDMLib Plugin (+ Info.plist) |
| `USBXDCI` / `AppleEmbeddedUSB*` | Host-Kext-Plists (Device-/Host-Stack); **nicht** in Restore-Agenten |
| `AMDeviceEnterRecovery` | MobileDevice (Def), **AMPDevicesAgent**, **MobileDeviceKit** (Configurator) |

---

## 3. Finder-/Configurator-Wiederherstellung — Ablauf

### 3.1 Soft EnterRecovery (belegt → `0x1281`)

```
[Host Tool / Finder-UI / Configurator]
        │
        ▼
AMPDevicesAgent   (LaunchAgent com.apple.AMPDevicesAgent
                   Program: …/AMPDevicesAgent --launchd
                   Mach: com.apple.amp.devicesd)
   oder MobileDeviceKit / cfgutil enter-recovery
        │
        ▼
MobileDevice.framework
  AMDeviceConnect → AMDeviceStartSession
  → AMDeviceEnterRecovery
        │
        ▼
_send_enter_recovery
  __CreateMessageDict(CFSTR("EnterRecovery"))
  lockconn_send_message  (usbmux ↔ lockdown)
  lockconn_receive_message → CFDict key "Error"
        │
        ▼
Gerät: Darwin/audioOS → iBoot Recovery
USB Re-Enumeration: idProduct 0x12B0 → 0x1281
Product String: "Apple Mobile Device (Recovery Mode)"
```

**Unmittelbar vor USB-Re-Enumeration:** Lockdown-Request **`EnterRecovery`** (über usbmux), nicht UVDM, nicht IOKit-AppleUVDMUserClient.

**Disasm-Beleg:** `_AMDeviceEnterRecovery` @ `0x12354c` → `bl _send_enter_recovery`; CFString-Länge 13 → `"EnterRecovery"`.

**Experimentell belegt** (Projekt): `docs/RECOVERY_CONFIRMED.md`, `docs/RECOVERY_CALL_GRAPH.md`, `evidence/recovery_success_redacted.txt`.

### 3.2 Finder Update/Restore (BootedOS → Recovery → RestoreOS)

```
Finder (Locations / Geräte-UI)
  → XPC/Mach an AMPDevicesAgent (com.apple.amp.devicesd)
      Logs: "Entering recovery mode"
            "AMDeviceEnterRecovery failed (0x…)"
            "Using MobileRestore state machine"
            "HomePod Software Updates" / HomePodUpdater
  → AMDeviceEnterRecovery          → wartet auf 0x1281
  → AMRestorableDeviceRestore*     → iBEC/Ramdisk → 0x12AC
  → Abschluss → wieder 0x12B0
```

**Agent:**  
`/System/Library/PrivateFrameworks/AMPDevices.framework/Versions/A/Support/AMPDevicesAgent`  
Identifier `com.apple.AMPDevicesAgent`, Apple Software Signing.

**Imports (Auszug):** `_AMDeviceEnterRecovery`, `_AMRestorableDeviceRestore`, `_AMRestorableDeviceCopyRecoveryModeDevice`, …  
**Nicht importiert:** `AMRestorableDeviceRebootToRecovery` (existiert in MobileDevice, aber Agent nutzt primär `AMDeviceEnterRecovery`).

### 3.3 Alternativer Reboot-Pfad (separates Kommando)

```
AMRestorableDeviceRebootToRecovery
  → dispatch_sync → MDRemoteServiceRebootToRecoveryWithError
  → objc: rebootDeviceToRecoveryForUUID:type:
```

Das ist ein **zweites**, XPC/MDRemote-basiertes Reboot-to-Recovery — ebenfalls **ohne** UVDM. Für den klassischen Finder-Soft-Pfad ist `AMDeviceEnterRecovery` der belegte Primärbefehl.

### 3.4 Configurator

- `cfgutil` / UI: `enter-recovery`, `ACUEnterRecoveryCLICommand`
- `MobileDeviceKit` importiert `_AMDeviceEnterRecovery`
- DeviceService: `ACUEnterRecoveryServiceRequest`

Gleicher MobileDevice-Lockdown-Pfad.

---

## 4. Explizite Prüfungen

### Ist `mUFC` nur UVDM enable/disable?

**Ja.** Ace packt Bool + Target-Nibble und sendet FourCC `mUFC`. Kein PID-Wechsel, kein iBoot-Entry. Userspace-Lib exponiert die API **nicht**.

### Löst `resetAccess` nur Endpoint-Reset aus?

**Ja.** `aUFC` mit Reset-Bit in EP-Packing; Access-Zustand am UVDM-Endpoint. Kein Recovery.

### Separates Reboot-to-Recovery?

**Ja, und das ist der echte Übergang:**

1. **Primär (belegt):** Lockdown `EnterRecovery` via `AMDeviceEnterRecovery`
2. **Alternativ:** `AMRestorableDeviceRebootToRecovery` / `rebootDeviceToRecoveryForUUID:type:`

### Läuft der Recovery-Wechsel über AppleUVDM?

**Nein.**

- Kein Restore-/EnterRecovery-Binary referenziert AppleUVDMLib oder die Interface-UUID.
- Phase 3.1: kein Client mit UVDM-Entitlement auf Consumer-macOS.
- UVDM-Live bleibt Observational/Access-Pfad; Recovery ist Lockdown über usbmux IF0.

---

## 5. Was USBXDCI / AppleEmbeddedUSBDevice hier bedeuten

Auf dem **Mac-Host** liegen USBXDCI-/EmbeddedUSB-Kexts als generischer USB-Device-/Host-Stack. Sie sind **nicht** der Trigger für HomePod `0x12B0→0x1281`. Der PID-Wechsel geschieht **gerätseitig** nach Empfang von `EnterRecovery` (iBoot exposiert Recovery-USB). Host-seitig beobachtet man nur Re-Enumeration.

---

## Artefakte

```
artifacts/uvdm_recovery_transition/
  REPORT.md
  transition_actors.csv
  disasm/   AMDeviceEnterRecovery.s, send_enter_recovery.s, …
  strings/  MobileDevice_*, AMPDevicesAgent_*, cfgutil_*
  logs/     caller_hits, broad_needle_hits, LaunchAgent plists, codesign
docs/UVDM_RECOVERY_TRANSITION.md
```
