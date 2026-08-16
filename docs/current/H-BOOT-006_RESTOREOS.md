# H-BOOT-006 — Tiefenanalyse RestoreOS (`0x12AC`)

**Stand:** 2026-07-18  
**Gerät:** AudioAccessory5,1 · b520ap · t8006 · IPSW 26.5 / 23L471  
**Scope:** Rekonstruktion RestoreOS — **kein** Exploit  
**Labels:** **BELEGT** · **WAHRSCHEINLICH** · **HYPOTHESE**

**Evidence:**  
- USB-Watch: `evidence/runs/20260716_180016_dfu_pid_watch/` (G3)  
- Abort/Error-9: `evidence/runs/20260718_142907_hboot005_state_verify/`  
- IPSW/Ramdisk/Host: `evidence/runs/20260718_143600_hboot006_restoreos/`  
- Referenz-PIDs: `docs/H-BOOT-004_USB_STATE_REFERENCE.md`

---

## 0. Kurzfazit

| Aussage | Label |
|---------|--------|
| `0x12AC` = RestoreOS-Phase während Finder-Restore | **BELEGT** |
| Erfolgreicher Ablauf: `0x12B0 → 0x1281 → 0x12AC (~6,2 min) → none(~45 s) → 0x12B0` | **BELEGT** (G3 @ 50 ms) |
| Host steuert über AMPDevicesAgent + MobileDevice (`AMRestore*` / ASR / Ramrod) | **BELEGT** |
| Gerät: iBoot Recovery lädt iBEC + RestoreRamDisk → Darwin-RestoreOS → `restored_external` | **WAHRSCHEINLICH** (IPSW+Ramdisk-Strings+Host-SM); USB-PID-Wechsel **BELEGT** |
| Abbruch/`RestoreOS removed` → Error **9** → zurück Recovery `0x1281` | **BELEGT** |
| Neuer USB-PID / Factory-/Diag-Mode während `0x12AC`: **nicht** beobachtet | **BELEGT** (Negativ G3: 0× `0x1227`) |
| Für HW-Experimente relevanteste Fenster: **USB-`none`-Lücken** (~10 s vor `0x12AC`, ~45 s vor `0x12B0`) und **stabile `0x12AC`-Session** (Disconnect → Error 9) | Timing **BELEGT**; Pad-Reaktion: **HYPOTHESE** |

---

## 1. RestoreOS — was läuft?

### 1.1 Definition (dieses Projekt)

**RestoreOS** = der Gerätezustand, in dem USB als **`idProduct 0x12AC`** enumeriert und der Host `RestoreOS mode device` / `AMRestorePerformRestoreModeRestore*` führt.

Das ist **nicht** audioOS/HomePodOS (`0x12B0`) und **nicht** nacktes iBoot-Recovery (`0x1281`).

### 1.2 IPSW-Bausteine (Customer Erase/Update)

Aus `BuildManifest.plist` (**BELEGT**):

| Manifest-Key | Pfad / Rolle |
|--------------|--------------|
| `iBSS` / `iBEC` | `Firmware/dfu/iBSS\|iBEC.b520.RELEASE.im4p` — Boot-Helfer aus Recovery/DFU |
| `RestoreRamDisk` | `094-56310-084.dmg` (Erase) / `094-55401-084.dmg` (Update) |
| `RestoreKernelCache` | `kernelcache.release.b520` |
| `RestoreDeviceTree` | `DeviceTree.b520ap.im4p` |
| `RestoreSEP` / `RestoreTrustCache` | SEP + TrustCache für Restore |
| `LLB` / `iBoot` / `SEP` / `OS` / `SystemVolume` | Final-Flash nach RestoreOS |

`Restore.plist`: Board `b520ap`, CPID 32774, ProductTypes AudioAccessory5,1; System-Images APFS (**BELEGT**).

### 1.3 Prozesse / Daemons / Tools (Restore-Ramdisk)

Ramdisk-Dateien sind **IM4P `rdsk`** (verschlüsselt); Klartext-Strings im Container (**BELEGT**):

| Komponente | Evidenz | Label |
|------------|---------|--------|
| `restored_external` · `/usr/local/bin/restored_external` | String + `com.apple.restored_external.plist` | **BELEGT** (im Image) |
| LaunchDaemons | `LaunchDaemons`, `launchd.plist` | **BELEGT** |
| `ramrod` | String im Ramdisk | **BELEGT** (Name); Rolle = Host↔Gerät Firmware-Kanal **WAHRSCHEINLICH** (MobileDevice `AMRestoreMuxedDeviceRamrod*`) |
| APFS-Tools | `mount_apfs`, `fsck_apfs`, `newfs_apfs`, … | **BELEGT** |
| `seputil` | String | **BELEGT** (Existenz) |
| `syslogd`, `diskimagesiod`, PurpleReverseProxy | Strings | **BELEGT** |
| Astris-SWD-Flasher-Strings | `com.apple.coreos.astris.arm-*-swdflasher` | **BELEGT** im Image; Retail-Nutzung während Consumer-Restore: **HYPOTHESE**/unwahrscheinlich |
| Volle LaunchDaemon-Liste / laufende PIDs live | nicht gemountet, kein Live-Restore-Syslog | **nicht belegt** |

**Treiber:** RestoreKernelCache = voller Kernel für Restore (**BELEGT** Pfad); welche Kexts genau laden: ohne Mount **nicht** inventarisiert → **HYPOTHESE** „reduziertes Darwin + Storage/USB/APFS“.

### 1.4 Aktive Komponenten (Zusammenfassung)

```
RestoreOS (USB 0x12AC)
  ├─ Kernel (RestoreKernelCache) + DeviceTree
  ├─ launchd → restored_external (+ weitere Daemons)
  ├─ USB-Restore-Stack (Host sieht RestoreOS-Device)
  ├─ ASR-Pfad (Apple Software Restore) — Host-Log ASRServer*
  └─ Ramrod-Kanal — MobileDevice Muxed Ramrod Messages
```

Laufende PIDs auf dem Gerät während Live-`0x12AC`: **nicht** direkt gemessen (kein Shell) — nur Host-Sicht + Image-Strings.

---

## 2. USB während `0x12AC`

### 2.1 Experimentelle USB-Timeline (G3, 50 ms Poll)

Quelle: `poll.csv` / `usb_major_transitions.txt` / `usb_gap_analysis.txt`

| UTC (Z) | Ereignis | Dauer | Label |
|---------|----------|-------|--------|
| 16:00:16 | stabil **`0x12B0`** BootedOS | — | **BELEGT** |
| 16:04:54–16:04:59 | USB **`none`** | **~5,1 s** | **BELEGT** |
| 16:04:59 | **`0x1281`** Recovery | dwell **~23 s** | **BELEGT** |
| 16:05:12–16:05:22 | USB **`none`** | **~10,1 s** | **BELEGT** |
| 16:05:22 | **`0x12AC`** RestoreOS | dwell **~369 s (~6,2 min)** | **BELEGT** |
| 16:10:45–16:11:31 | USB **`none`** | **~45,1 s** | **BELEGT** |
| 16:11:31 | **`0x12B0`** BootedOS | — | **BELEGT** |
| gesamter Watch | `0x1227` | **0** | **BELEGT** |

Zusätzlich: während `0x12AC` sinkt NCM-Interface-Count (service_timeline: NCM 2→1) — **BELEGT**; Bedeutung: RestoreOS exponiert weniger Netz-IF als BootedOS — **WAHRSCHEINLICH**.

### 2.2 Was die Poll **nicht** zeigt

| Thema | Stand |
|-------|--------|
| Einzelne Control-/Vendor-Requests | **nicht** erfasst (kein USB-Analyzer) → Details **HYPOTHESE**/Protokollwissen |
| Interface-Wechsel Byte-für-Byte | nur PID + Product-Name + Host-Attach-Logs |
| USB Reset als Bus-Event | indirekt über `none`-Lücken **WAHRSCHEINLICH** (= Re-Enumeration) |

### 2.3 Re-Enumeration (Interpretation)

| Übergang | USB | Interpretation | Label |
|----------|-----|----------------|--------|
| `12B0→1281` | ~5 s none | Reboot/EnterRecovery → iBoot Recovery enumeriert | **WAHRSCHEINLICH** |
| `1281→12AC` | ~10 s none | iBEC+Ramdisk-Boot → RestoreOS USB-Deskriptor | **WAHRSCHEINLICH** |
| stabil `12AC` | kein PID-Wechsel | Session hält; ASR/Ramrod aktiv | **BELEGT** (PID) / Kanal **WAHRSCHEINLICH** |
| `12AC→12B0` | ~45 s none | Restore fertig → Warm/Cold-Reboot → Darwin BootedOS | **WAHRSCHEINLICH**; Gap-Länge **BELEGT** |

---

## 3. Host (macOS) während RestoreOS

### 3.1 Beteiligte Prozesse / Frameworks

| Komponente | Rolle | Label |
|------------|-------|--------|
| Finder + `com.apple.amp.devicesui` | UI „Wiederherstellen“ | **BELEGT** |
| `AMPDevicesAgent` | Orchestrierung; State Machine BootedOS→Recovery→RestoreOS; Progress | **BELEGT** |
| `AMPDeviceDiscoveryAgent` / `MobileDeviceUpdater` | Attach/Detach-Events | **BELEGT** (Logs) |
| MobileDevice.framework | `AMRecoveryModeDevice*`, `AMRestorable*`, `AMRestorePerformRestoreModeRestoreWithError`, Muxed ASR/Ramrod | **BELEGT** (Exports/Strings/Logs) |
| ASR | `ASRServerHandleConnection` | **BELEGT** (Log) |
| Ramrod | `AMRestoreMuxedDeviceRamrodChannel/Message` | **BELEGT** (API-Namen) |
| CoreDevice | während Restore typisch nicht als BootedOS-Tunnel | **WAHRSCHEINLICH**; nach Abort unavailable **BELEGT** |

### 3.2 Host-State-Machine (AMP/MobileDevice-Strings)

Aus AMPDevicesAgent (**BELEGT** Strings):

- `kRestoringWaitingForRecoveryModeAppearance`
- `kRestoringWaitingForRestoreModeAppearance`
- `kRestoringWaitingForRestoreModeRestore`
- `kRestoringWaitingForMobileRestoreRestore`
- `kRestoringPreparingForReboot`
- `kRestoringWaitingForPostRebootDFUOrRecoveryModeAppearance`
- (viele DFU-Zwischenzustände — für HomePod-Consumer-Pfad **nicht** beobachtet)

Live-Dump nach Abort (**BELEGT**):

`[BootedOS] → [Recovery] → [RestoreOS (current)]` bei `status:ERROR`

### 3.3 Wer spricht wann mit dem Gerät?

```
Finder „Wiederherstellen“
    → AMPDevicesAgent
        → MobileDevice Restorable/Recovery APIs
            → (1) Recovery: iBEC / Images senden (AMRecoveryModeDeviceSend*)
            → (2) Warten auf RestoreOS-Appearance (0x12AC)
            → (3) AMRestorePerformRestoreModeRestore*
                    ├─ ASR (Filesystem/Images)
                    └─ Ramrod (Firmware-Updater-Kanäle)
            → (4) PreparingForReboot / warten auf BootedOS
```

Reihenfolge der API-Namen: **BELEGT**; exakte Sekunden-zu-Request-Map: **nicht** packet-captured → **WAHRSCHEINLICH**.

---

## 4. Übergänge — Trigger

### 4.1 `0x1281` → `0x12AC`

| Schritt | Trigger | Label |
|---------|---------|--------|
| Host startet Restore aus Recovery | Finder/AMP | **BELEGT** |
| iBEC (+ personalisierte Images) an Gerät | `AMRecoveryModeDeviceSend*` / AuthInstall | **WAHRSCHEINLICH** (API existiert; Send während G3 nicht einzeln geloggt) |
| Gerät bootet RestoreRamDisk + RestoreKernel | IPSW-Manifest | **WAHRSCHEINLICH** |
| USB-Reenumeration als `0x12AC` | nach ~10 s none | **BELEGT** |

### 4.2 Interne Schritte in `0x12AC`

| Schritt | Evidenz | Label |
|---------|---------|--------|
| Host: RestoreModeRestore | `AMRestorePerformRestoreModeRestoreWithError` | **BELEGT** |
| ASR-Datenpfad | ASRServer* Logs | **BELEGT** |
| Ramrod / FirmwareUpdater | MobileDevice Handler-Namen (KernelCache, DeviceTree, NOR, RecoveryOS, …) | **BELEGT** (Host-Strings) |
| APFS System-Image schreiben | Restore.plist APFS DMGs + Ramdisk APFS-Tools | **WAHRSCHEINLICH** |
| SEP/Firmware | RestoreSEP, seputil, AppleConvergedFirmwareUpdater | **WAHRSCHEINLICH** |
| Dauer ~6 min | G3 dwell | **BELEGT** |

### 4.3 `0x12AC` → Neustart → `0x12B0`

| Schritt | Trigger | Label |
|---------|---------|--------|
| Restore erfolgreich zu Ende | kein Error 9; Session hält | **BELEGT** (Erfolgspfad G3) |
| Host: PreparingForReboot | State-String | **BELEGT** (Existenz) |
| USB down ~45 s | none-Gap | **BELEGT** |
| BootedOS enumeriert `0x12B0` | Poll | **BELEGT** |

---

## 5. RestoreOS-Dateisystem

| Analyse | Ergebnis | Label |
|---------|----------|--------|
| Ramdisk extrahiert | IM4P `rdsk`, ~116–124 MB | **BELEGT** |
| Voll-Mount / Dateibaum | scheitert ohne Entschlüsselung/Personalization | **BELEGT** (Negativ) |
| Klartext-Inventar | `restored_external`, LaunchDaemons, APFS, seputil, ramrod, Astris-Strings | **BELEGT** |
| Kernelcache Restore = gleicher `kernelcache.release.b520` wie OS in Manifest | **BELEGT** (Pfad-Gleichheit) |

---

## 6. Bootchain-Einordnung

```
SecureROM
    │  (Consumer: kein 0x1227 beobachtet)
    ▼
LLB                    ← IPSW all_flash (Flash-Ziel; nicht USB-PID)
    ▼
iBoot / iBEC           ← Recovery 0x1281 = iBoot-Kommandoebene BELEGT
    │
    ├─[normal]──► Darwin HomePodOS ──► USB 0x12B0
    │
    └─[Restore]─► iBEC lädt RestoreRamDisk + RestoreKernel
                      ▼
                  RestoreOS (Darwin-Restore) ──► USB 0x12AC   BELEGT PID
                      │  restored_external / ASR / Ramrod
                      ▼
                  Reboot (~45s none)
                      ▼
                  LLB→iBoot→HomePodOS ──► USB 0x12B0
```

| Stufe | Läuft während `0x12AC`? | Label |
|-------|-------------------------|--------|
| SecureROM | nein (schon durchlaufen) | **WAHRSCHEINLICH** |
| LLB/iBoot | booteten RestoreOS; Session = Kernel | **WAHRSCHEINLICH** |
| RestoreOS Kernel + restored | ja | **WAHRSCHEINLICH**/Strings **BELEGT** |
| HomePodOS (SoundBoard etc.) | nein | **WAHRSCHEINLICH** |

---

## 7. Gesamte Zeitachse (Erfolg, G3)

```
Power/Mac-USB, BootedOS 0x12B0
        │
        │ Finder Restore startet
        ▼
 ~5s USB none
        ▼
Recovery 0x1281  (~23s)
        │ Host: iBEC/Images, AuthInstall/TSS
        ▼
~10s USB none   ← Re-Enum nach Restore-Boot
        ▼
RestoreOS 0x12AC  (~369s)
        │ ASR + Ramrod + restored_external
        │ Filesystem (APFS) + Firmware/SEP
        ▼
~45s USB none   ← Reboot nach Restore
        ▼
BootedOS 0x12B0
```

Abort-Pfad (H-BOOT-005, **BELEGT**):

```
… RestoreOS 0x12AC …
        │ Disconnect / Abbruch
        ▼
RestoreOS mode device disconnected
        ▼
Recovery 0x1281 + Error 9
        + ASR Broken pipe
```

---

## 8. Trigger / Bedingungen (RestoreOS macht weiter)

| Bedingung | Evidenz | Label |
|-----------|---------|--------|
| USB-Link zum Host hält | Disconnect → Error 9 | **BELEGT** |
| Signaturen / Personalization (TSS, ApTicket, EPRO/ESEC) | RestoreRequestRules + AuthInstall-Strings | **BELEGT** (Mechanismus); Live-TSS-Trace fehlt |
| BoardConfig / CPID / ProductType Match | Restore.plist / BuildManifest | **BELEGT** |
| Production Mode (CPFM/Ap*ProductionMode) | Rules + „production fused device“ | **BELEGT** (Checks existieren) |
| NAND/APFS schreibbar | APFS-Tools im Ramdisk; sonst Restore-Fail | **WAHRSCHEINLICH** |
| SEP erreichbar | RestoreSEP / seputil | **WAHRSCHEINLICH** |
| Strom / AC Power | Finder „additional power to play“; RequireACPower-API | Host-UI **BELEGT**; hartes Restore-Gate: **HYPOTHESE** |
| Temperatur / PMIC | keine RestoreOS-spezifische Live-Evidenz | **unbekannt** |
| BootFlags / USB Test Mode | `force-usb-test-mode` im OS-Kernelcache; nicht als RestoreOS-Gate belegt | **HYPOTHESE**/Negativ für diesen Pfad |

---

## 9. Sicherheit / Blocker / Error 9

### 9.1 Was verhindert `0x12B0`?

| Blocker | Label |
|---------|--------|
| Restore nicht zu Ende (Abort, USB weg) | **BELEGT** → bleibt/kehrt zu Recovery |
| Signatur-/Personalization-Fehler | **WAHRSCHEINLICH** (AuthInstall-Fehlerstrings) |
| „Can't start a restore from restoreOS“ | **BELEGT** als String — Host verbietet bestimmten Einstieg |
| Soft-Exit ohne Restore | bleibt Recovery (**BELEGT** historisch) |

### 9.2 Error 9

Live (**BELEGT**):

- `RestoreOS device removed before restored completed`
- `AMPDevicesAgent: Restore error 9`
- `AMRestorePerformRestoreModeRestoreWithError failed with error: 9`
- danach Recovery-Reconnect

**Bedeutung:** Host-Fehlercode für **vorzeitigen Verlust des RestoreOS-Geräts** — nicht ein neuer Geräte-Bootmodus.

### 9.3 Zurück nach Recovery

| Ursache | Label |
|---------|--------|
| RestoreOS disconnect vor Completion | **BELEGT** |
| ASR Broken pipe | **BELEGT** (Begleiterscheinung) |

---

## 10. Besonderheiten (Factory / Diag / Hidden)

| Suche | Ergebnis | Label |
|-------|----------|--------|
| Neuer USB-PID während Restore | nein (`0x1227`=0) | **BELEGT** |
| Factory Mode als PID | nein | **BELEGT** |
| Diag/Engineering als eigener Zustand | nur Image-/Host-Strings (DiagDataRequest, Astris) | **BELEGT** Existenz; **nicht** als Live-Zustand |
| Hidden Boot Flags | nicht aus USB-Watch ableitbar | — |
| USB Test Mode | Kernel-String OS; nicht an `0x12AC` gebunden | **kein Beleg** |

---

## 11. HW-Experiment-Fenster (besonderes Ziel)

### 11.1 Zustandsmaschine — empfindliche Abschnitte

```
[A] Recovery stabil 0x1281
        │ Host sendet Boot-Payloads
        ▼
[B] USB none ~10s     ← Gerät bootet RestoreOS; Bus tot/reenumerierend
        │
        ▼
[C] RestoreOS stabil 0x12AC ~6min  ← ASR/Ramrod; Disconnect = Error 9
        │
        ▼
[D] USB none ~45s     ← Reboot nach Restore; längste beobachtete Lücke
        │
        ▼
[E] BootedOS 0x12B0
```

| Fenster | USB | Beobachtete Empfindlichkeit | Label |
|---------|-----|------------------------------|--------|
| **B** (~10 s) | none | externes USB/Reset/Strom kann Boot nach RestoreOS stören → oft Recovery statt `0x12AC` | Timing **BELEGT**; Kausalität Pad: **HYPOTHESE** |
| **C** (~6 min) | `0x12AC` | **belegt:** Entfernen → Error 9 + Recovery | **BELEGT** |
| **D** (~45 s) | none | längste Phase ohne Enumeration; Störung kann BootedOS-Einstieg verhindern → Recovery/Retry | Gap **BELEGT**; Outcome-Varianten **WAHRSCHEINLICH** |

### 11.2 Relevanz für spätere Hardware-Tests

| Aussage | Label |
|---------|--------|
| Stabiles `0x12AC` ist **kein** SecureROM; Reagieren auf USB-Disconnect ist **Host-Session-Abbruch** | **BELEGT** |
| `none`-Fenster B/D sind die einzigen Phasen ohne aktiven Restore-PID — theoretisch anfällig für Timing/Strom/USB-Glitch | **WAHRSCHEINLICH** |
| Testpad-Eingriff gezielt in B/C/D ohne Analyzer = nur Korrelation möglich | Methodik |
| Erwartung neuer PID (`0x1227`) allein durch Pad in `0x12AC`: **kein** Beleg aus G3/Abort | **BELEGT** Negativrahmen |

**Empfehlung (beobachtend):** Bei künftigen Tests PID @ ≥50 ms loggen und Fenster B/C/D getrennt markieren; Disconnect während C als reproduzierbarer Error-9-Pfad bereits bekannt — nicht mit SecureROM verwechseln.

---

## 12. Offene Fragen

1. Vollständiger LaunchDaemon-Baum der entschlüsselten RestoreRamDisk  
2. Packet-Capture der Control/Vendor-Transfers Recovery→RestoreOS  
3. Ob „additional power“ RestoreOS hart blockiert oder nur UI  
4. Exakte Abbildung Error-Codes ≠ 9  
5. Ob Update-Ramdisk (`094-55401`) vs Erase-Ramdisk andere Dwell-Zeiten hat  

---

## 13. Artefakte H-BOOT-006

| Datei | Inhalt |
|-------|--------|
| `usb_major_transitions.txt` | PID-Übergänge G3 |
| `usb_gap_analysis.txt` | none-Gaps 5s / 10s / 45s |
| `buildmanifest_restore_keys.txt` | IPSW Restore-* Keys |
| `ipsw_restore_files.txt` | IPSW-Dateiliste |
| `ramdisk_*` | IM4P-Probe, Strings, Tools |
| `amp_sm_states.txt` / `md_*` | Host-SM / Errors |
| Quell-Watches | G3 `poll.csv`, H-BOOT-005 AMP-Log |
