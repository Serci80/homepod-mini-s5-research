# Phase 4.0 – AppleUVDM Host Capability (Consumer Mac)

**Host:** Mac16,12 · arm64 · macOS 26.2 (25C56)  
**Security:** Secure Boot *Volle Sicherheit* · SIP an · SSV an · keine `boot-args`  
**Datum:** 2026-08-02  
**Policy:** Nur lesen/observieren; **kein** Entitlement-Bypass; Reduced Security **nicht** aktiviert

## Kurzentscheidung

| # | Frage | Antwort | Label |
|---|-------|---------|--------|
| 1 | Kann dieser Mac die AppleUVDM-Hostfunktion grundsätzlich ausführen? | **Ja auf Kernel-/Link-Ebene** (Kexts geladen, Lib vorhanden, Endpoint live). **Nein als berechtigter Userspace-Host** ohne Apple-signierten Client. | **BELEGT** |
| 2 | Fehlt nur Client oder auch Kernel/Restore? | **Nur der berechtigte Client** (+ dessen Apple-Signatur). Kernel, Lib, Provider sind da. | **BELEGT** |
| 3 | Client in RecoveryOS / RestoreOS / Configurator / IPSW? | **Nicht gefunden** in Cryptex, Configurator, AMP/MobileDevice, HomePod-IPSW-Userspace. Recovery-Root offline **nicht** scannbar (leer/nur Tickets). | **BELEGT** / Recovery-Root: **UNBEKANNT** |
| 4 | Offiziell nachinstallierbar / Apple-Workflow? | **Nein** auf Consumer-Pfaden (kein Configurator-/Cryptex-/App-Store-Holder). | **STARKE INFERENZ** |
| 5 | Ist AppleUVDM der Weg zu Recovery/DFU? | **Nein.** Recovery = Lockdown `EnterRecovery` → `0x1281`. DFU `0x1227` = SecureROM/MRE, nicht UVDM. | **BELEGT** |
| 6 | Kleinster legitime nächste Test | Observational: UVDM-IOReg + paralleler **Finder/AMP EnterRecovery**-Lauf (usbmux), PID-Watch — **kein** UVDM-Write, kein Entitlement-Hack. | — |
| 7 | Was am Mac ändern? | Für Recovery: nichts UVDM-spezifisches. Für UVDM-Host: nichts Erreichbares unter Full Security. | — |
| 8 | Was ist unerreichbar? | Private Entitlement-Signatur; Factory-/ASE-UVDM-Tools; MRE+SWD für `PutIntoDFU`. | **STARKE INFERENZ** |

---

## A. Consumer-macOS

| Komponente | Status | Label |
|------------|--------|--------|
| `AppleUVDM` / `AppleUVDMDriver` geladen | ja (`kmutil`) | **BELEGT** |
| Live `AppleUVDMEndpoint` Protocol ID **4**, UC-Class gesetzt, PlugIn-UUID | ja (ioreg) | **BELEGT** |
| `AppleUVDMLib.plugin` | ja, **ohne** UVDM-Entitlement | **BELEGT** |
| Holder `com.apple.private.AppleUVDMUserClient.access` | **0** (Phase 3.1) | **BELEGT** |
| Feature Flag / LaunchCondition UVDM-Client | keine | **BELEGT** |
| On-demand / deaktiviert nur | nein — Client **fehlt**, nicht nur aus | **STARKE INFERENZ** |

Root reicht nicht (`0xe00002c1`) — Entitlement-Gate. **BELEGT**

---

## B. RecoveryOS / 1TR / Preboot

| Quelle | Befund | Label |
|--------|--------|--------|
| `/System/Volumes/Recovery`, `BaseSystem` | leer (Mount-Stubs) | **BELEGT** |
| `iSCPreboot/SystemRecovery/*` | nur `SystemVersion`/`apticket` (15.5/15.6) — **kein** browsable OS-Root | **BELEGT** |
| FieldService* | leer | **BELEGT** |
| Cryptex `os.dmg` / `app.dmg` (25.3.56) | **kein** ENT, kein `AppleUVDMLib`/`UserClient`/UUID; `AudioAccessory`/`IECS`-Strings in os.dmg ohne UVDM-Host-Kontext | **BELEGT** |
| RecoveryOS nach 1TR-Boot | nicht gescannt (müsste Recovery gebootet werden) | **UNBEKANNT** |

**STARKE INFERENZ:** Auch RecoveryOS für Consumer-Macs liefert keinen HomePod-UVDM-Factory-Client; Cryptex ist die größte „Zusatz-OS“-Payload und enthält ihn nicht.

---

## C. Configurator / Restore-Stack

| Akteur | UVDM-Client? | Rolle |
|--------|--------------|--------|
| `AMPDevicesAgent` | **nein** | Finder HomePod Update/Restore; `AMDeviceEnterRecovery` |
| `MobileDevice.framework` | **nein** | Lockdown EnterRecovery; `AMRestorableDeviceRebootToRecovery`; `AMRestorableDevicePutIntoDFU` |
| Apple Configurator / MobileDeviceKit | **nein** (0 Hits) | `enter-recovery` über MobileDevice |
| DeviceRecoveryBuiltinBrain | **nein** | Mac-DeviceRecovery, nicht UVDM |

Dynamisches Nachladen eines UVDM-Clients aus IPSW/Cryptex: **kein** Beleg; Cryptex/Configurator negativ. **BELEGT** Negativ / **STARKE INFERENZ** „kommt nicht von dort“.

---

## D. HomePod IPSW / RestoreOS

| Artefakt | ENT-String | Deutung |
|----------|-----------|---------|
| `kernelcache.release.AudioAccessory5,1` | **1×** | Kernel-Gate wie auf dem Mac — **kein** Mac-Host-Client |
| IPSW userspace FS | 0 Datei-Hits | **STARKE INFERENZ** kein Userspace-Holder |
| DSC `.01`–`.03` | count 0 | Stichprobe **BELEGT** |

HomePod-IPSW kann den **Mac** nicht zum UVDM-Host machen; sie beschreibt das **Gerät**.

---

## E. Alternative Mechanismen (drei Ebenen)

```
1) UVDM (CC/PD)     = Identität / IECS-Managementkanal     ≠ Recovery-Trigger
2) Software-Recovery = Lockdown EnterRecovery / Restore     → USB 0x1281 / 0x12AC
3) SecureROM-DFU     = Hardware/MRE/SWD                     → USB 0x1227 (hier nie)
```

| Mechanismus | PID | Über UVDM? | Auf diesem Mac |
|-------------|-----|------------|----------------|
| EnterRecovery | `0x1281` | **nein** | **ja** (MobileDevice/AMP) |
| Finder Restore mid | `0x12AC` | **nein** | **ja** |
| BootedOS | `0x12B0` | parallel usbmux | **ja** |
| SecureROM DFU | `0x1227` | **nein** | API ja, Wirkung **ohne MRE nein** |
| `mUFC` / `resetAccess` | — | ja (UVDM) | **kein** Recovery |

---

## F. Voraussetzungen

| Voraussetzung | Für UVDM-Host? | Für Recovery `0x1281`? | Erreichbar? |
|---------------|----------------|------------------------|-------------|
| RecoveryOS statt macOS | unwahrscheinlich nötig | nein | — |
| Restore-Bundle / IPSW | nein für UVDM-Host | ja für RestoreOS-Phase | ja (HomePod IPSW lokal) |
| Apple Configurator | nein (kein UVDM-Client) | optional für EnterRecovery | ja |
| Reduced Security | ändert private Entitlements **nicht** | unnötig | **nicht aktiviert** (nur doku) |
| Boot-Argument | keines gefunden | unnötig | keine gesetzt |
| Apple private Entitlement-Signatur | **ja, zwingend** | nein | **nein** (Consumer) |
| Internes SDK / Factory-Tool | **HYPOTHESE** Client-Ort | nein | **nein** |

---

## Entscheidungsmatrix

| Weg | Auf diesem Mac möglich? | Voraussetzung | Risiko | Nutzen Recovery | Nutzen DFU |
|-----|-------------------------|---------------|--------|-----------------|------------|
| **A. UVDM Userspace Access/Stream (legitim)** | **Nein** (kein entitled Client) | Apple-signierter Holder mit `…AppleUVDMUserClient.access` | gering wenn nur lesen | keiner direkt | keiner |
| **B. UVDM Kernel/Lib/Endpoint (Infrastruktur)** | **Ja** | HomePod an USB-C; Kexts | gering (Beobachtung) | indirekt (Forschung) | keiner |
| **C. Lockdown EnterRecovery** | **Ja** | usbmux/`0x12B0`, Pairing/Session | mittel (Gerät bleibt ggf. in Recovery) | **hoch** → `0x1281` | keiner |
| **D. Finder/AMPDevices Restore** | **Ja** | C + IPSW | mittel–hoch | **hoch** (`0x1281`→`0x12AC`→`0x12B0`) | keiner |
| **E. Configurator enter-recovery** | **Ja** | wie C | mittel | **hoch** | keiner |
| **F. AMRestorableDevicePutIntoDFU** | API ja, Wirkung **nein** ohne MRE | MRE + SWD-Serial | hoch / Factory | keiner | Ziel `0x1227` — **unerreichbar** Consumer |
| **G. UVDM mUFC / resetAccess als Recovery** | technisch blockiert + falsch | entitled Client | — | **kein** | **kein** |
| **H. Entitlement-/AMFI-Bypass** | außerhalb Scope | — | **Policy-Verstoß** | — | — |
| **I. Reduced Security / 1TR umsignieren** | möglich aber **nutzlos** für private Apple-Ent | 1TR | hoch (Sicherheit) | 0 für UVDM-Ent | 0 |

---

## Kleinster legitime nächste Test

1. Sicherstellen: HomePod BootedOS `0x12B0` + usbmux.  
2. PID-Watch starten.  
3. **Ein** `AMDeviceEnterRecovery` (oder Finder „Wiederherstellen“) — **kein** UVDM-Write.  
4. Erwartung: `0x1281`.  
5. Parallel optional: ioreg `AppleUVDMEndpoint` vor/nach (Observational) — UVDM-Node kann während USB-Re-Enum verschwinden; das ist **kein** Beweis für UVDM-Trigger.

---

## Artefakte

```
artifacts/uvdm_host_capability_phase40/
  REPORT.md
  candidates.csv
  entitlements/
  restore_components/   (cryptex scans, IPSW needles)
  recovery_comparison/
  logs/ strings/
docs/UVDM_HOST_CAPABILITY_PHASE40.md
```
