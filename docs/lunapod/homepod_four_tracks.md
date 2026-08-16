# Vier parallele Spuren — HomePod LunaPod_Export

> **Hinweis (2026-07-10):** Projektpriorität → **Phase 4 Luna Hardware Research** (`docs/phase4_luna_hardware_research.md`). Spur 3 (RP2350) und Spur 4 (DFU) sind **zurückgestellt**; Fokus Track 1–4 dort. Unten: historischer Stand Phase 2.

**Datum:** 2026-07-10  
**Stand nach:** Service-Sweep `20260710_161555`, Property-Inventory `20260710_160902`

---

## Spur 1 — MobileDevice-Dienste systematisch testen

### Methode

`AMDeviceSecureStartService` + 2 s receive-only pro Dienst (`tools/secure_start_service_sweep.c`).  
**Nicht** `AMDeviceStartService` mit `.remote`-Suffix (bekannt: `0xe8000003`).

### Ergebnis (`20260710_161555`)

| Service | Name-Quelle | SecureStart RC | FD | recv (2 s) |
|---------|-------------|----------------|-----|------------|
| `com.apple.mobile.insecure_notification_proxy` | Kontrolle | **0** | 10 | 0 |
| `com.apple.mobile.file_relay` | MobileDevice_strings | **0** | 10 | 0 |
| `com.apple.mobile.heartbeat` | MobileDevice_strings | **0** | 10 | 0 |
| `com.apple.mobile.notification_proxy` | MobileDevice_strings | **0** | 10 | 0 |
| `com.apple.mobile.house_arrest` | MobileDevice_strings | **0** | 10 | 0 |
| `com.apple.mobile.mobile_image_mounter` | MobileDevice_strings | **0** | 10 | 0 |
| `com.apple.osanalytics.logTransfer` | remotectl | **-402653181** | — | — |
| `com.apple.osanalytics.logRelay` | remotectl local | **-402653181** | — | — |
| `com.apple.mobile.lockdown.remote.untrusted` | remotectl | **-402653181** | — | — |
| `com.apple.internal.dt.coredevice.untrusted.tunnelservice` | remotectl | **-402653181** | — | — |
| `com.apple.mobile.insecure_notification_proxy.shim.remote` | remotectl | **-402653181** | — | — |
| `com.apple.mobile.ldwatch` | MobileDevice_strings | **-402653181** | — | — |
| `com.apple.mobile.restored` | MobileDevice_strings | **-402653181** | — | — |

**Befund:** **6/13** Dienste mit **RC 0** und Stream-Socket (FD 10). **7/13** mit `0xe8000003` (gleicher Fehler wie früher `AMDeviceStartService` + `.remote`).

**Muster:** Klassische `com.apple.mobile.*`-Basisdienste (ohne `.remote`/RSD-Suffix) → Erfolg. RSD-/Suffixed-Namen und `restored`/`ldwatch` → Fehler.

**Abgrenzung:** Früherer `AMDeviceStartService` + `.remote`-Suffix (`service_key_test`) → ebenfalls `0xe8000003`. Erfolgspfad: **SecureStart + klassischer Basisname** (`notification_proxy`, `file_relay`, …).

### Nächste Schritte (noch nicht ausgeführt)

1. Protokoll-Handshake pro Dienst (z. B. `file_relay`, `logTransfer`) — nur nach Static Analysis der erwarteten ersten Nachricht.
2. `remotectl netcat` mit signiertem `remotectl` (bisher exit 69) als zweiter Kanal.
3. Kein Retry-Sturm: je Dienst ein definierter Einzeltest.

Log: `logs/raw/20260710_161555_secure_start_service_sweep.stdout.txt`

---

## Spur 2 — Diagnose- / Logdienste

### Auf ncm-1 sichtbar (RSD)

| Dienst | Port (en12) | SecureStart | Sysdiagnose-Äquivalent |
|--------|-------------|-------------|------------------------|
| `com.apple.osanalytics.logTransfer` | 54059 | **FAIL** (`0xe8000003`) | OSAnalytics-Übertragung |
| `com.apple.osanalytics.logRelay` | 54060 | **FAIL** | OSAnalytics-Relay |

### Nicht auf HomePod (nur Local device in `dumpstate`)

- `com.apple.sysdiagnose.remote` / `.remote.trusted`
- `com.apple.corecaptured.remoteservice`

### MobileDevice-Host-Strings (SecureStart im Sweep)

| Dienst | SecureStart | Typischer Zweck |
|--------|-------------|-----------------|
| `com.apple.mobile.file_relay` | **RC 0** | Crash-/Diagnose-Dateien (klassisch) |
| `com.apple.mobile.heartbeat` | **RC 0** | Heartbeat-Agent |
| `com.apple.mobile.ldwatch` | FAIL | Log-Watcher |

### devicectl (CLI, nicht live getestet)

- `devicectl device sysdiagnose` — Sysdiagnose sammeln
- `devicectl diagnose` — Host-Diagnose

### Crash-/Prozessdaten

Property-Inventory: `RestoredCrash`, `TotalCrashLogs` — **nicht lesbar** am gepairten Gerät.  
Kein Live-Zugriff auf Crash-Reports ohne Protokoll auf `file_relay` / `logTransfer`.

**Priorität für mehr Prozess-/Crashdaten:** ~~`file_relay`~~ **abgeschlossen** (2026-07-10, alle drei Sources Reset/EOF) → Hardware-Pfad DFU/RP2350.

---

## Spur 3 — RP2350 + usbliter8 vorbereiten

### Repo-Status

**Noch nicht vorhanden:** Firmware, Wiring, Flash-Skripte für RP2350/usbliter8.

### Externe Referenz (nicht im Repo verifiziert am HomePod)

- Projekt: [prdgmshift/usbliter8](https://github.com/prdgmshift/usbliter8)
- Ziel-SoCs laut Public Docs: **A12, A13, S4, S5** — physisches DFU + RP2350-Board
- Boards: Waveshare RP2350 USB-A/Zero, Pimoroni TINY2350, Raspberry Pi Pico 2
- Erfolg: USB-Serial `PWND:[usbliter8]`

### HomePod-SoC (aus Projekt + `irecovery -a`)

| Feld | Wert |
|------|------|
| ProductType | `AudioAccessory5,1` |
| CPID (irecovery DB) | `0x8006` |
| BoardConfig | `b520ap` |
| HardwarePlatform (Lockdown) | `t8006` |

**Nicht belegt:** Dass `t8006` / CPID `0x8006` von usbliter8 unterstützt wird (Public Docs nennen A12/A13/S4/S5, nicht t8006).

### Vorbereitungs-Checkliste (`hardware/usbliter8/`)

```
hardware/usbliter8/
  README.md              — Verkabelung, Board-Auswahl, DFU-Ablauf (Referenz)
  CHECKLIST.md           — Einkauf, Flash, Test ohne HomePod
  clone_usbliter8.sh     — optional: Repo klonen + Pico SDK Hinweis
```

### USB-Normalmodus (für Sniffer-Planung)

Aus `docs/usb_interface_report.md`:
- IF0: Apple USB Multiplexor (usbmuxd)
- IF1–4: NCM → en11/en12
- PID Normalmodus: `0x12B0` — **kein** DFU-Interface sichtbar

RP2350-USBLiter8-Zweig ist **orthogonal** zum NCM/Lockdown-Pfad: erfordert echten **DFU-USB** am Gerät, nicht gepairtes NCM.

---

## Spur 4 — Frühere Bootstufe (von 0x12B0 aus)

**Strategiewechsel (2026-07-10):** Die USB-Eingangstür ist offen (`0x12B0` = Apple-iOS-Device mit Lockdown+NCM). Siehe `docs/pid_12b0_architecture.md`.

### Belegter Ist-Zustand

| Aspekt | Befund | Quelle |
|--------|--------|--------|
| USB Normal-PID | `0x05AC:0x12B0` | `first_device_report.md` |
| `irecovery -m` / `-q` | Unable to connect | Logs `20260710_130403` |
| USB-Deskriptor | Mux + NCM, kein DFU-IF | `usb_interface_report.md` |
| `idProductArray` (Treiber) | `0x1290`, `0x12A0`, `0x12B0` | IORegistry |
| libirecovery PIDs | `0x12B0` nicht als Recovery-PID | `first_device_report.md` |
| `OSInstallEnvironment` | `false` | Property-Inventory / remotectl |
| Recovery-Properties | nicht lesbar (Normalbetrieb) | Property-Inventory |

### MobileDevice Recovery-APIs (Host, nicht live am HomePod)

| Symbol | Rolle |
|--------|-------|
| `_AMDeviceEnterRecovery` | Gerät in Recovery |
| `_MDRemoteServiceRebootToRecovery` | Remote Recovery-Reboot |
| `_AMDFUModeDeviceGetChipID` / `GetECID` / `CopyAPNonce` | nur wenn Gerät **in DFU** |

**Nicht ausgeführt** (würde Gerätezustand ändern): `AMDeviceEnterRecovery`, RebootToRecovery.

### irecovery-Gerätetabelle (`irecovery -a`)

```
AudioAccessory5,1 b520ap 0x22 0x8006 HomePod mini
```

CPID `0x8006` passt zu `HardwarePlatform=t8006`. Gerät ist in der DB, aber **nur erreichbar wenn USB im Recovery/DFU-Modus** — aktuell nicht.

### DFU-Einstieg — offene Punkte (nicht im Repo belegt)

1. Hardware-Tastensequenz für HomePod ohne Home-Button (ähnlich A11+ DFU — **nicht** für dieses Modell dokumentiert)
2. USB-PID im DFU-Modus (vermutlich anderer als `0x12B0` — **nicht gemessen**)
3. Ob „DFU via broken LLB“ (usbliter8-Docs: **nicht** verwenden) für HomePod gilt — **unbekannt**
4. Apple-Watch-/HomePod-spezifische Recovery-Dokumentation — **nicht** lokal gefunden

### Empfohlene Vorarbeit (ohne Reboot/Restore)

1. ~~`ioreg` Baseline~~ — erledigt (`usb_interface_report.md`, `pid_12b0_architecture.md`)
2. **Mux-Dienste** mit RC 0 protokollieren (`mobile_image_mounter`, `heartbeat`, `notification_proxy`)
3. **BootSessionUUID / sessionID** bei USB-Reconnect korrelieren (Software-Reboot innerhalb 0x12B0?)
4. RSD `tunnelservice` / `logTransfer` über remotectl-Pfad (nicht SecureStart-Suffix)
5. irecovery / anderer PID **nur** wenn Hulk oder Mapper PID-Wechsel zeigt

---

## Zusammenfassung

| Spur | Status |
|------|--------|
| 1 Service-Test | **6/13 SecureStart RC 0** — v. a. `file_relay`; RSD-Namen FAIL |
| 2 Diagnose/Logs | **logTransfer/logRelay/file_relay** am wahrscheinlichsten; Crash-Properties nicht lesbar |
| 3 RP2350/usbliter8 | **Vorbereitung** in `hardware/usbliter8/`; SoC-Kompatibilität t8006 **offen** |
| 4 DFU-Einstieg | **Unerforscht** — Normalmodus `0x12B0`, irecovery nicht verbunden |
