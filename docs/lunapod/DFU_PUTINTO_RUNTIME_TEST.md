# AMRestorableDevicePutIntoDFU — Laufzeittest

**Ordner:** `exports/put_into_dfu_runtime_20260711_181047`  
**Gerät:** HomePod mini `AudioAccessory5,1` / `<REDACTED_DEVICE_ID>`  
**Framework:** MobileDevice **1827.100.17** (macOS 26.2)

---

## Verdict (abgeschlossen)

**`confirmed_noop_without_MRE`** — bestätigtes Consumer-Host-No-Op

Ein einzelner `AMRestorableDevicePutIntoDFU`-Aufruf auf einem validierten Recovery-Ref liefert `kAMDSuccess` (RC=0), ohne USB-Transition, ohne `AMDFUModeDevice`, ohne DFU-PID — konsistent mit fehlender `libMobileRestoreInternalExtensions.dylib` / `MREPutIntoDFU = NULL`.

---

## Phase 2 — PutIntoDFU-Lauf (2026-07-11T19:25:09Z)

| Prüfpunkt | Ergebnis |
|-----------|----------|
| Genau **ein** `AMRestorableDevicePutIntoDFU`-Aufruf | **ja** (`PUT_INTO_DFU_SENT=yes`, 1×) |
| Validierter **AudioAccessory5,1**-Recovery-Ref | **ja** (`0xbdacf8000`, State=2, Recovery) |
| `MREPutIntoDFU` | **NULL** (Dylib fehlt) |
| Rückgabewert | **`kAMDSuccess`** (`0x00000000`) |
| USB-Detach / Re-Attach | **nein** (120 s Beobachtung) |
| USB-PID vorher / nachher | **`0x1281`** / **`0x1281`** (unverändert) |
| `AMDFUModeDevice` | **nein** (Systemlog + USB) |
| DFU-PID **`0x1227`** | **nein** |
| EnterRecovery in diesem Lauf | **übersprungen** (`--already-in-recovery`) |
| Restore / Firmware-Upload | **nein** |

### Identität zum Send-Zeitpunkt

| Feld | Wert |
|------|------|
| ProductType | `AudioAccessory5,1` |
| State | `2` (Recovery) |
| ECID | `<REDACTED_DEVICE_ID>` |
| ChipID (CPID) | `0x8006` |
| BoardID (BDID) | `0x22` |
| USB-PID | `0x1281` |
| irecovery `MODE` | `Recovery` |

### Ablauf chronologisch

1. **ABI-Fix** — Callback-Signatur `(device, event, flags)`; Match über `x0` bei `event=Discovered`
2. **Listen-only** — Recovery-Ref `0x8354a8000` bestätigt (ohne PutIntoDFU)
3. **Phase 2 `--already-in-recovery`** — Match + Prompt (ohne `yes`)
4. **Freigabe + Send** — `--already-in-recovery --confirm-yes` → 1× PutIntoDFU → 120 s Beobachtung

---

## Frühere Phase-2-Versuche (historisch)

| Lauf | Ergebnis |
|------|----------|
| 18:31Z EnterRecovery | Callback-ABI falsch → kein Match, kein PutIntoDFU |
| 18:43Z | `aborted_before_putintodfu` |
| 19:25Z | **`confirmed_noop_without_MRE`** |

Technische ABI-Dokumentation: `docs/RESTORABLE_CALLBACK_ABI.md`

---

## USB-Timeline (Send-Lauf)

```
phase2_start     → 0x1281 present (Recovery)
before_observe   → 0x1281 present
after_observe    → 0x1281 present (120 s)
```

Kein PID-Wechsel, kein `absent`-Event.

---

## MRE-Kontext

- `libMobileRestoreInternalExtensions.dylib` — **fehlt** auf Consumer-Mac
- Statische Analyse: `docs/MRE_DFU_INFRASTRUCTURE_ANALYSIS.md`
- Preflight (statisch): `docs/DFU_PATH_PREFLIGHT_ANALYSIS.md`

---

## Artefakte

| Datei | Inhalt |
|-------|--------|
| `phase2_put_into_dfu.txt` | Send-Lauf-Log |
| `evaluation.txt` | Verdict `no_op` / `confirmed_noop_without_MRE` |
| `internal/usb_phase2_timeline.txt` | USB vor/nach |
| `internal/irecovery_phase2.txt` | irecovery `-q` Snapshots |
| `internal/restorable_listen_only.txt` | ABI-Probe listen-only |
| `phase1_preflight.txt` | MRE NULL, Lockdown |
| `internal/crashlogs/` | Frühere SIGSEGV (behoben) |

---

## Grenzen

- `kAMDSuccess` allein beweist **keinen** DFU-Modus — nur USB/`AMDFUModeDevice` zählen.
- Consumer-Mac ohne MRE: erwartetes No-Op; kein Lockdown-DFU-Fallback wie bei `EnterRecovery`.
- Gerät verbleibt in Recovery (`0x1281`) bis manueller Rückweg (BootedOS/Restore).
