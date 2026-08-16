# H-BOOT-003 — Zustand nach abgebrochenem Finder-Restore

**Datum:** 2026-07-18 13:12 CEST  
**Evidence-Run:** `evidence/runs/20260718_131209_hboot003_post_restore_abort/`  
**Gerät:** AudioAccessory5,1 · `b520ap` · ECID `<REDACTED_DEVICE_ID>` · SRNM `H0KFT14GPQ1H`  
**Labels:** **BELEGT** · **WAHRSCHEINLICH** · **HYPOTHESE**

---

## 0. Kurzfazit (Live)

| Messung | Ergebnis | Label |
|---------|----------|--------|
| USB `idProduct` | **`0x1281`** — „Apple Mobile Device (Recovery Mode)“ | **BELEGT** |
| `irecovery -q` | **`MODE: Recovery`** · PRODUCT `AudioAccessory5,1` · MODEL `b520ap` · CPFM `0x03` | **BELEGT** |
| usbmux / Lockdown | leer / „Device is not connected“ | **BELEGT** (typisch für Recovery) |
| CoreDevice | `Wohnzimmer (2)` → **unavailable** | **BELEGT** |
| PID RestoreOS `0x12AC` | **nicht** aktiv | **BELEGT** |
| PID BootedOS `0x12B0` / DFU `0x1227` | **nicht** aktiv | **BELEGT** |
| AMPDevicesAgent-Log | `ASRServerHandleConnection failed` (Broken pipe) · Recovery connect/disconnect | **BELEGT** |

**Diagnose:** Der HomePod steckt **nicht** in einem unbekannten Zwischenzustand und **nicht** in RestoreOS (`0x12AC`). Er ist im **normalen iBoot-Recovery** (`0x1281`) nach Abbruch des Finder-Restores — konsistent mit dem bekannten Pfad und dem Projektwissen, dass Soft-Exit aus Recovery ohne erneuten Restore fehlschlägt.

LED aus + Finder zeigt Gerät: **vereinbar** mit Recovery (kein Darwin/SoundBoard-LED-Stack; Finder sieht Recovery über MobileDevice/AMP).

---

## 1. Zustandsmatrix

### 1.1 Bekannte USB-Zustände (dieses Gerät / Projekt)

| Zustand | USB-PID | LED (Erwartung) | Finder | usbmux/Lockdown | CoreDevice | Label |
|---------|---------|-----------------|--------|-----------------|------------|--------|
| **BootedOS** (audioOS/Darwin) | `0x12B0` „HomePod“ | an / Animation möglich (Orange bei Mac-USB InsufficientPower häufig) | Sidebar + Sync/Restore | Gerät + Lockdown | connected (oft no DDI) | **BELEGT** |
| **Recovery** (iBoot) | `0x1281` „…(Recovery Mode)“ | oft **aus** / keine Siri-UI | zeigt Gerät, Restore/Update | oft **kein** normales Mux-List/Lockdown | unavailable / nicht Darwin | **BELEGT** (Live + Historie) |
| **RestoreOS** | `0x12AC` | oft reduzierte/keine normale UI | Restore-Fortschritt | Restore-Kanal (ASR/Ramrod), nicht normales audioOS | nicht typisches BootedOS | **BELEGT** (G3-Restore-Watch) |
| **SecureROM DFU** | `0x1227` | n/a / minimal | DFU-Gerät (wenn exponiert) | DFU-Protokoll | — | **BELEGT** als PID-Klasse; am mini **nie** beobachtet |

### 1.2 Weitere interne Begriffe

| Zustand | Erwartete Host-Signatur | Live? | Label |
|---------|-------------------------|-------|--------|
| **Wartemodus** (nur Host wartet) | kein eigener PID; Host hält Session | AMP ASR broken pipe = Abbruch, kein „Wait-PID“ | **WAHRSCHEINLICH** nur Host-seitig |
| **Factory Mode** | Factory-Images/Host-Strings existieren; kein eigener Consumer-PID belegt | nein (`0x1281`) | Software **BELEGT**; Pad-Trigger **unbekannt** |
| **Diag Mode** | Diag-Requests in MobileDevice (`_handleDiagDataRequest`); kein separater PID hier | nein | **BELEGT** als Host-API-String; Zustand am Gerät **nicht** nachgewiesen |
| **iBSS/iBEC-only** (zwischen DFU und Restore) | oft noch Recovery-/DFU-ähnliche Enumeration | nicht als `0x1227`; Recovery-String in iBSS-Payload | **WAHRSCHEINLICH** kurz während Restore; Live = stabil Recovery |

### 1.3 Nach abgebrochenem Restore: mögliche Endzustände

| Endzustand | Wann | Label |
|------------|------|--------|
| Recovery `0x1281` | Restore vor erfolgreichem Reboot nach BootedOS abgebrochen; Gerät fällt auf iBoot Recovery zurück | **BELEGT** (Live + typischer Apple-Pfad) |
| RestoreOS `0x12AC` bleibt | Host/Device halten Restore-Ramdisk aktiv | **möglich** allgemein; **hier nicht** der Fall |
| BootedOS `0x12B0` | Restore komplett (historisch ~5 min RestoreOS) | **BELEGT** bei erfolgreichem Finder-Restore |
| DFU `0x1227` | SecureROM-Force | **kein Beleg** nach Abort |

---

## 2. Finder trotz „kein HomePodOS“

**Ja.** Finder kann Geräte anzeigen, wenn **kein** audioOS läuft.

| Situation | Finder sichtbar? | Label |
|-----------|------------------|--------|
| Recovery (nur iBoot) | ja | **BELEGT** (Projekt + Live: AMP `_AMRecoveryDeviceConnected`) |
| RestoreOS aktiv | ja (Restore-UI) | **BELEGT** |
| Unterbrochener Restore → Recovery | ja | **BELEGT** |
| Nur SecureROM DFU | möglich als DFU-Gerät | **WAHRSCHEINLICH** (plattformüblich); hier nie |

**Frameworks / Prozesse (Host):**

| Komponente | Rolle | Label |
|------------|-------|--------|
| Finder + `com.apple.amp.devicesui` | UI | **BELEGT** |
| `AMPDevicesAgent` / `AMPDeviceDiscoveryAgent` | Geräte-Session, Restore | **BELEGT** (Prozesse + Log) |
| MobileDevice.framework | Recovery/Restorable/Restore-APIs | **BELEGT** |
| `usbmuxd` | USB-Mux-Transport | **BELEGT** |
| `MobileDeviceUpdater` | Attach-Support | **BELEGT** |
| CoreDevice | Entwickler-Tunnel; in Recovery **unavailable** | **BELEGT** |

Recovery nutzt **`AMRecoveryModeDevice*`** / libusbrestore — nicht Lockdown/`AMDevice` wie BootedOS. Deshalb: Finder „kennt“ das Gerät, `pymobiledevice3 usbmux list` / Lockdown aber leer.

---

## 3. LED

### Hardware

| Element | Rolle | Label |
|---------|-------|--------|
| 2× TI **LP5030** + TPS55340 VLED-Boost + ~19 RGB | LED-Treiber | **BELEGT** (iFixit / LUNA-HW-004) |
| Ansteuerung | **WAHRSCHEINLICH** S5 → I²C → LP5030 | Trace nicht freigemessen |

### Software (BootedOS)

| Element | Rolle | Label |
|---------|-------|--------|
| SoundBoard / SoundBoardFramework | UI/LED-Politik (`getLEDInfo:`, Fade-Volume-LED, InsufficientPower/`drawSurface`) | **BELEGT** (IPSW-Strings) |
| Darwin nötig | LP5030-Treiber + SoundBoard laufen unter audioOS | **WAHRSCHEINLICH** |

### LED aus bei aktivem USB?

| Aussage | Label |
|---------|--------|
| Ja — USB Recovery (`0x1281`) kann bei dunkler LED bestehen | **BELEGT** (Live: PID Recovery + Operator „LED aus“) |
| LED-Stack von BootedOS läuft in Recovery typischerweise nicht | **WAHRSCHEINLICH** |
| Pad-Farbwechsel früher = BootedOS + SoundBoard/LP5030 aktiv | **WAHRSCHEINLICH**; Pad = I²C/Power/GPIO-Glitch: **HYPOTHESE** |

---

## 4. Restore bei `0x12AC`

### Was läuft (Host + Gerät)

```
Finder / AMPDevicesAgent
        │
        ▼
MobileDevice Restorable / AMRestore*
        │  (iBEC laden, Personalization, Images)
        ▼
Gerät: Recovery → RestoreOS (PID 0x12AC)
        │  ASR / Ramrod-Kanäle
        ▼
NAND/FS schreiben, NOR/FW, Reboot
        ▼
BootedOS 0x12B0
```

| Komponente | Evidenz | Label |
|------------|---------|--------|
| Timeline erfolgreicher Restore | `12B0→1281→12AC(~5.4 min)→12B0` | **BELEGT** (G3) |
| Host ASR | `ASRServerHandleConnection failed: 32 (Broken pipe)` im Abort-Log | **BELEGT** |
| MobileDevice Restore-Kanäle | `AMRestoreMuxedDevice*`, Ramrod, RecoveryOS-Image-Requests | **BELEGT** (Strings) |
| Gerät-seitig RestoreOS | eigener USB-PID `0x12AC` während Session | **BELEGT** |

### Was muss klappen für Rückkehr zu `0x12B0`

| Schritt | Label |
|---------|--------|
| Restore-Session zu Ende (Images + Reboot) ohne Abbruch | **BELEGT** (einziger belegter Soft-Rückweg aus Recovery) |
| Soft `SetAutoBoot`+`Reboot` / irecovery allein | **BELEGT** unzureichend (blieb Recovery) |
| Erneuter Finder „Aktualisieren/Wiederherstellen“ | **BELEGT** als erfolgreicher Pfad historisch |

---

## 5. Testpads und Restore

| Frage | Antwort | Label |
|-------|---------|--------|
| Können Pads Restore **beeinflussen**? | Ja, wenn USB D+/D−/VBUS/CC oder Reset getroffen werden → Host bricht ab (`Broken pipe` / Disconnect) | **WAHRSCHEINLICH** |
| Spezieller „Pause/Abort-Pad“ dokumentiert? | Nein | **BELEGT** (Negativ; H-BOOT-002) |
| LED-Farbwechsel-Pad = Restore-Abort-Pad? | Unbewiesen; LED-Pad wirkt unter Darwin, Abort ist Host/USB-Session | **HYPOTHESE** ohne Pad-Map |
| Live-Zustand nach Abort = Pad-Sonderzustand? | Nein — Standard Recovery | **BELEGT** |

---

## 6. Logs / Diagnosen (Zustand eindeutig)

| Diagnose | Was sie zeigt | Label |
|----------|---------------|--------|
| `ioreg` / USB Product Name + `idProduct` | `0x1281` Recovery | **BELEGT** |
| `irecovery -q` → `MODE: Recovery` | iBoot Recovery-Protokoll | **BELEGT** |
| Serial: `CPID/BDID/ECID/IBFL/CPFM` | Identität; CPFM `03` = Production-Fuse | **BELEGT** |
| `pymobiledevice3 usbmux list` leer + Lockdown fail | kein Darwin-Lockdown | **BELEGT** |
| `devicectl` unavailable | kein CoreDevice-OS-Tunnel | **BELEGT** |
| `log show` AMPDevicesAgent | `_AMRecoveryDeviceConnected` / `ASRServerHandleConnection failed` | **BELEGT** |
| PID `0x12AC` vs `0x1281` Poll | RestoreOS vs Recovery unterscheiden | **BELEGT** (Methode) |

**Eindeutigster Zustandsmarker:** USB-PID + `irecovery MODE` — nicht Finder-Text allein, nicht LED allein.

---

## 7. IPSW / iBoot — Übergang `0x12AC` → `0x12B0`

| Artefakt | Fund | Label |
|----------|------|--------|
| iBSS-Payload-Strings | `Apple Mobile Device (Recovery Mode)`, `Entering recovery mode…`, `recovery-boot-args`, `iBoot Recovery` | **BELEGT** |
| Erfolgreicher Host-Pfad | RestoreOS-Phase endet mit Reboot in Darwin → Enumeration `0x12B0` | **BELEGT** (USB-Watch), nicht als einzelner String „12AC→12B0“ |
| MobileDevice | RecoveryOS/ASR/FirmwareUpdater-Requests; danach erwarteter Reboot | **BELEGT** |
| Explizites „PID 0x12AC“ in iBoot-Strings | in vorliegenden Extrakten **nicht** als Literal gefunden | **BELEGT** (Negativ in Artefakten); PID ist Host-USB-Deskriptor des RestoreOS-Builds |

Übergang ist **prozessual** (Restore fertig → Reset → Darwin bootet → USB-Deskriptor BootedOS), nicht ein einzelner „Mode-String“ in iBoot.

---

## 8. Unbekannter Zwischenzustand?

| Kandidat | Bewertung |
|----------|-----------|
| Neuer Factory/Diag/SecureROM-Zustand | **kein Beleg** — Signatur = klassisches Recovery |
| „Hängen in RestoreOS“ | **widerlegt** (kein `0x12AC`) |
| Normales Recovery nach Abort | **BELEGT** |
| NAND teilweise beschrieben / bootloop-Risiko | **HYPOTHESE** möglich nach hartem Abort; Host sieht trotzdem nur Recovery bis neuer Restore |

**Fazit:** Hinweise auf einen **bislang unbekannten** Gerätezustand: **keine**. Zustand = **bekannte Recovery** nach Restore-Abbruch.

---

## 9. Beweiskette (Abort → Live)

```
Finder Restore gestartet
        │
        ├─ ASR / MobileDevice aktiv          [BELEGT: ASR broken pipe im Log]
        ├─ ggf. kurz 0x12AC                  [WAHRSCHEINLICH; Operator kannte 12AC zuvor]
        │
        ▼ Abbruch (Operator ± USB/Pad)
Recovery Connect/Disconnect-Zyklen           [BELEGT: AMP _AMRecoveryDevice*]
        │
        ▼ Jetzt
USB 0x1281 + irecovery MODE:Recovery         [BELEGT]
usbmux/Lockdown/CoreDevice Darwin fehlt      [BELEGT]
LED dunkel                                   [BELEGT Beobachtung; WAHRSCHEINLICH iBoot ohne SoundBoard]
```

---

## 10. Praktische Konsequenz (ohne neuen invasiven Test)

| Option | Erwartung | Label |
|--------|-----------|--------|
| Erneuter Finder-Restore/Update zu Ende laufen lassen | `1281→12AC→12B0` | **BELEGT** als erfolgreicher Historien-Pfad |
| Soft-Exit ohne Restore | bleibt Recovery | **BELEGT** |
| Pad-Spielen unter Recovery | Risiko USB-Glitch; kein dokumentierter LED-Stack | **nicht empfohlen** |

---

## 11. Artefakte

- `usb_apple_summary.txt` — `0x1281`  
- `ioreg_recovery.txt` — Serial/IBFL/CPFM  
- `irecovery_q.txt` — `MODE: Recovery`  
- `usbmux_list.txt` — `[]`  
- `coredevice.txt` — unavailable  
- `log_amp.txt` — ASR failure + Recovery connect  

Verwandt: `docs/RECOVERY_EXIT_RESULTS.md`, `docs/PROJECT_STATUS.md`, `20260716_175927_G3_restore_dfu/CONCLUSION.md`, `docs/H-BOOT-002_GOLDEN_TESTPADS.md`
