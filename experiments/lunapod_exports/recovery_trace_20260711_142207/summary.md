# Recovery-Trace — Zusammenfassung und Auswertung

**Gerät:** <REDACTED_NAME> / HomePod mini (`AudioAccessory5,1`)  
**Trace-Ordner:** `exports/recovery_trace_20260711_142207/`  
**Trace:** 2026-07-11 14:22:07Z – 14:38:22Z (~16 min)  
**Restore:** Finder/Apple Devices Software-Restore (beobachtet, nicht durch Trace-Skript ausgelöst)  
**Ergebnis Restore:** `Restore was successful` (14:37:04Z)

---

## 1. Executive Summary

| Kriterium | Befund |
|-----------|--------|
| **Restore erfolgreich** | Ja — `Finished RestoreOS Restore Phase: Successful`, `Restore was successful` |
| **Geplanter SM-Pfad** | BootedOS → Recovery → RestoreOS (kein DFU) |
| **USB-PIDs beobachtet** | **`0x12B0`** BootedOS · **`0x12AC`** RestoreOS · Recovery ohne eigenständigen ioreg-PID |
| **ECID-Kontinuität** | **Ja** — durchgängig `<REDACTED_DEVICE_ID>` / UDID `<REDACTED_DEVICE_ID>` |
| **DFU-Modus** | **Nicht beobachtet** (kein `AMDFUModeDevice`, kein DFU-Attach) |
| **Fehler/Timeout** | **Keine** Restore-Fehler, kein `TransitionTimeout`, kein `Gave up waiting` |
| **Endzustand (after)** | BootedOS **`0x12B0`**, CoreDevice `available (paired)`, Hostname kurz `HomePod` |

---

## 2. USB-PID-Wechsel (AudioAccessory5,1 — erstmals belegt)

| Phase | VID:PID | Dez | Product String | Quelle | Neu? |
|-------|---------|-----|----------------|--------|------|
| BootedOS (Baseline + before/after) | `0x05AC:0x12B0` | 4784 | HomePod | ioreg, usbmux, usb_timeline | **[OK]** bekannt |
| **RestoreOS** (Ramdisk/Flash) | `0x05AC:0x12AC` | 4780 | HomePod | kAMDeviceAttached, usb_timeline 14:31:38Z | **[OK]** **neu** |
| Recovery | *(kein separater USB-PID in ioreg-Poll)* | — | — | `Recovery mode device connected`, `ATTACHED Recovery` | **[OK]** Host-Proxy, USB kurz absent |
| DFU | — | — | — | — | **nicht gesehen** |

**Interpretation:** Der offizielle Restore durchläuft für HomePod mini **ohne DFU-USB**. Recovery wird über MobileDevice-Proxy erkannt; sichtbarer USB-Moduswechsel im Poll: BootedOS **`0x12B0` → absent → `0x12AC` (RestoreOS) → absent → `0x12B0`**.

---

## 3. Recovery- / RestoreMode-Zustände (Host-Logs)

Rekonstruierte Phasenfolge aus `unified_log.txt`:

| UTC | Host-Zustand | Schlüssel-Log |
|-----|--------------|---------------|
| 14:27:14Z | Restore vorbereitet | `startSoftwareRestoreForDevice` (ECID …3402E) |
| 14:30:56Z | Restore gestartet | `starting software update/restore for device` |
| 14:31:02Z | SM geplant | `BootedOS → Recovery → RestoreOS` |
| 14:31:06Z | BootedOS→Recovery aktiv | `Entering recovery mode` |
| 14:31:08Z | BootedOS-Phase OK | `Finished BootedOS Restore Phase: Successful` |
| 14:31:09Z | BootedOS USB weg | `DISAPPEARED BootedOS`, PID `0x12b0` detach |
| 14:31:15Z | Recovery da | `Recovery mode device connected`, `ATTACHED Recovery AudioAccessory` |
| 14:31:16Z | Recovery-Phase OK | `Finished Recovery Restore Phase: Successful` |
| 14:31:17–29Z | Recovery-Zyklen | Recovery attach/disappear (2× Recovery-Perform) |
| 14:31:38Z | RestoreOS USB | `product ID = 0x12ac`, `RestoreOS mode device connected`, `ATTACHED RestoreOS` |
| 14:37:04Z | Flash fertig | `Finished RestoreOS Restore Phase: Successful`, **`Restore was successful`** |
| 14:37:06Z | RestoreOS weg | `RestoreOS mode device disconnected`, PID `0x12ac` detach |
| 14:37:50Z | BootedOS zurück | `ATTACHED BootedOS AudioAccessory`, PID `0x12b0` |

**Nicht im Log:** `EnterRecovery` (Lockdown-String), `AMDFUModeDevice`, `WaitingForRecoveryModeAppearance` (Filter-Treffer nur in Predicate-Zeile), `Restore error`, `Gave up waiting`.

---

## 4. ECID-Kontinuität

| Prüfpunkt | Ergebnis |
|-----------|----------|
| usbmuxd-Session | durchgängig `<REDACTED_DEVICE_ID>@0x1100000` |
| kAMDeviceAttached/Detached | immer dieselbe UDID, Location `0x1100000` |
| after ioreg `UsbAppleDeviceECID` | `6969976034639918` (= `<REDACTED_DEVICE_ID>`) — **identisch zur Baseline** |
| CoreDevice Identifier | unverändert `<UUID>` |

**Fazit ECID:** **[OK]** durchgängig dieselbe Identität über alle Mode-Übergänge.

*(Vollständige Serial/ECID-Rohwerte nur in `internal/usb_ids.log` — nicht öffentlich.)*

---

## 5. CoreDevice-Zustandswechsel

| Zeit (UTC) | State | Hostname |
|------------|-------|----------|
| 14:22:24Z | `available (paired)` | <REDACTED_NAME>.coredevice.local |
| 14:24:26Z | `unavailable` | (USB-Detach 14:24:20Z) |
| 14:25:01Z | `available (paired)` | <REDACTED_NAME> |
| 14:31:11Z | `unavailable` | (Restore-Transition) |
| 14:37:51Z | `available (paired)` | **HomePod**.coredevice.local (Name nach Restore) |

Nach Restore: Gerät in devicectl als **`HomePod`** (nicht `<REDACTED_NAME>`), State **`available (paired)`**.

---

## 6. Zeitlinie (konsolidiert)

| Zeitpunkt | Zustand | VID:PID | Produkt | Interfaces* | ECID gleich? | Quelle |
|-----------|---------|---------|---------|-------------|--------------|--------|
| before | BootedOS (Snapshot) | 0x05AC:0x12B0 | HomePod | Poll† | ja | ioreg snapshot |
| 14:22:09Z | USB INITIAL | 0x05AC:0x12B0 | HomePod | Poll† | ja | usb_timeline |
| 14:24:20Z | USB DETACH | — | — | — | ja | usb_timeline / BootedOS disconnected |
| 14:24:56Z | USB ATTACH | 0x05AC:0x12B0 | HomePod | Poll† | ja | usb_timeline |
| 14:27:14Z | Restore angefordert | — | — | — | ja | unified_log |
| 14:31:06Z | Entering recovery | 0x05AC:0x12B0→absent | HomePod | — | ja | unified_log |
| 14:31:15Z | Recovery | *(USB absent im Poll)* | — | — | ja | Recovery mode connected |
| 14:31:38Z | RestoreOS USB | **0x05AC:0x12AC** | HomePod | Poll† | ja | usb_timeline / RestoreOS attached |
| 14:37:04Z | Restore erfolgreich | 0x05AC:0x12AC | HomePod | — | ja | Restore was successful |
| 14:37:06Z | RestoreOS DETACH | — | — | — | ja | usb_timeline |
| 14:37:48Z | BootedOS zurück | 0x05AC:0x12B0 | HomePod | Poll† | ja | usb_timeline |
| after | Post-STOP Snapshot | 0x05AC:0x12B0 | HomePod | Poll† | ja | ioreg snapshot |

\* *USB-Poll (`mux=no;ncm_ctrl=0`) untererfasst Interfaces — in before-Baseline manuell Multiplexor+NCM bestätigt; während RestoreOS/Recovery typischerweise kein NCM.*

† *Poll-Artefakt des Trace-Skripts, nicht Absence-Beweis.*

---

## 7. Before / After Vergleich

| Feld | before | after | Δ |
|------|--------|-------|---|
| VID:PID | 0x05AC:0x12B0 | 0x05AC:0x12B0 | gleich (Endzustand) |
| Product | HomePod | HomePod | gleich |
| Location ID | 0x01100000 | 0x01100000 | gleich |
| CoreDevice Name | <REDACTED_NAME> | HomePod | **geändert** (nach Restore) |
| CoreDevice State | available (paired) | available (paired) | gleich |
| ECID (intern) | <REDACTED_DEVICE_ID> | <REDACTED_DEVICE_ID> | **gleich** |

**Während Restore beobachtet:** temporär **`0x12AC`** (RestoreOS) — siehe `usb_timeline.txt` Zeile 14:31:38Z.

---

## 8. Interface-Bewertung (Multiplexor / NCM)

| Phase | Erwartung (Baseline) | Poll-Befund | Log-Befund |
|-------|----------------------|-------------|------------|
| BootedOS before | Multiplexor + NCM | Poll: nicht erkannt† | usbmux-NCN aktiv |
| Recovery | kein BootedOS-NCM | USB absent 14:31:10Z | Recovery-Proxy |
| RestoreOS 0x12AC | kein klassisches BootedOS-Layout | Poll: mux=no | RestoreOS connected |
| BootedOS after | Multiplexor + NCM | Poll: nicht erkannt† | usbmux attach 0x12b0 |

† *Bekannte Limitierung: ioreg-HomePod-Block-Parser im Skript — Baseline siehe `baseline_reference.md`.*

---

## 9. Log-Highlights (Auszug)

```
14:31:02Z State Machine: BootedOS → Recovery → RestoreOS
14:31:06Z Entering recovery mode
14:31:15Z Recovery mode device connected
14:31:38Z RestoreOS mode device connected / ATTACHED RestoreOS / PID 0x12ac
14:37:04Z Restore was successful
14:37:50Z ATTACHED BootedOS AudioAccessory / PID 0x12b0
```

Vollständig: `unified_log.txt` (12 817 Zeilen).

---

## 10. Artefakte

| Pfad | Inhalt |
|------|--------|
| `before/` | BootedOS-Snapshot vor Restore |
| `after/` | BootedOS-Snapshot nach Restore (devicectl `--device HomePod`) |
| `usb_timeline.txt` | Attach/Detach/PID-Wechsel |
| `coredevice_timeline.txt` | CoreDevice-Poll (5 s) |
| `unified_log.txt` | AMP/usbmux/MobileDevice-Logs |
| `usb_before_after_diff.txt` | Roh-Diff |
| `internal/usb_ids.log` | ECID/Serial intern |
| `baseline_reference.md` | BootedOS-Referenz §3.2 |

---

## 11. Schlussfolgerungen für AudioAccessory5,1

1. **Offizieller Restore-Pfad:** BootedOS → Recovery (Host-Proxy) → RestoreOS (USB **`0x12AC`**) → BootedOS — **ohne DFU**.
2. **Neue USB-Kennung:** **`0x12AC`** = RestoreOS/Ramdisk-Phase (neben bekannter **`0x12B0`** BootedOS).
3. **Recovery-USB-PID** bleibt im ioreg-Poll unsichtbar; Recovery ist über MobileDevice/`Recovery mode device connected` belegt.
4. **ECID** bleibt über alle Phasen stabil.
5. **Restore erfolgreich** ohne Transition-Timeout oder Restore-Error.
