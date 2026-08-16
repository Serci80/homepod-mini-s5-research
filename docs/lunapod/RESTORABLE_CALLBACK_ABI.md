# AMRestorableDeviceRegisterForNotifications — Callback-ABI (arm64)

**Framework:** `MobileDevice.framework` **1827.100.17** (macOS 26.2, Build 25C56)  
**Untersuchungsdatum:** 2026-07-11  
**Methode:** Disassembly (`otool -tvV`), Strings/Symbole, Phase-2-Logs, Crashlogs, `restorable_callback_abi_probe` (listen-only, kein EnterRecovery)

---

## 1. Register-API (bestätigt)

```c
int AMRestorableDeviceRegisterForNotifications(
    void (*callback)(void),   // x0
    unsigned int flags,       // x1
    void *user_data           // x2  — wird vom Framework NICHT an den Callback weitergegeben
);
```

Rückgabewert: positive `client_id` (z. B. `1`), später `AMRestorableDeviceUnregisterForNotifications(client_id)`.

Intern: `__thr_AMRestorableDeviceRegisterForNotifications` speichert in `_AMRestorableClient` (Größe `0x28`):

| Offset | Inhalt |
|--------|--------|
| `+0x10` | `client_id` |
| `+0x18` | **`flags`** (aus Registrierungs-Arg, **nicht** `user_data`) |
| `+0x20` | Callback-Zeiger |
| `+0x28` | `dispatch_queue` (`com.apple.mobiledevice.mobilerestore.client.%d`) |

**Wichtig:** Das dritte Argument `user_data` der öffentlichen API wird in der Client-Struktur **nicht** abgelegt. Es ist für Attach/Disappear-Callbacks **nicht verfügbar**. Kontext muss process-global oder über `flags`/andere Mechanismen gehalten werden.

---

## 2. Dispatch: `__thr_AMRestorableDispatchEvent`

Event-Struct `_AMRestorableEventData` (Größe `0x38`), relevante Felder:

| Offset | Feld |
|--------|------|
| `+0x10` | `_AMRestorableClient*` |
| `+0x20` | `__AMRestorableDevice*` (interner Restorable-Ref) |
| `+0x28` | `AMRestorableDeviceEvent` (Event-Kind) |
| `+0x30` | Zusatz-Arg 1 (je nach Event-Kind) |
| `+0x38` | Alternativer Callback (nur Kind `0x64`) |
| `+0x40` | Zusatz-Arg 2 (je nach Event-Kind) |

Vor jedem Callback wird `x0 = [event+0x20]` geladen (Device-Ref bleibt in `x0`, sofern der Pfad ihn nicht überschreibt).

### Pfad A — Event-Kind `< 2` (Attach/Disappear, **Hauptpfad für Device-Notifications**)

Quellen in Disassembly:

- `_AMRestorableAddNewDevice`: `w0 = 0` → **Discovered/Attached**
- `_AMRestorableRemoveDevice`: `w0 = 1` → **Disappeared**

```asm
ldr  w1, [event, #0x28]     ; Event-Kind bleibt in x1
...
ldr  x8, [client, #0x20]    ; Callback
ldr  x2, [client, #0x18]    ; flags (NICHT user_data)
blraaz x8
```

**Callback-Signatur (Pfad A):**

```c
typedef void (*AMRestorableNotificationCallbackA)(
    AMRestorableDeviceRef device,  // x0 = [event+0x20]
    unsigned int event,            // x1 = AMRestorableDeviceEvent (0 oder 1)
    unsigned int flags             // x2 = Registrierungs-flags
);
```

### Pfad B — Event-Kind `== 0x64` (100, Status/erweiterte Events)

```asm
ldr x8, [event, #0x38]      ; alternativer Callback
ldr x1, [event, #0x30]
ldr x2, [event, #0x40]
blraaz x8
; x0 unverändert = [event+0x20]
```

```c
typedef void (*AMRestorableNotificationCallbackB)(
    AMRestorableDeviceRef device,  // x0
    void *arg1,                    // x1 = [event+0x30]
    void *arg2                     // x2 = [event+0x40]
);
```

### Pfad C — Event-Kind `== 0xc8` (200)

```asm
ldr x1, [event, #0x30]
ldr x2, [client, #0x10]     ; Client-Feld +0x10
blraaz x8                   ; Callback @ [client+0x18]
```

---

## 3. Was bedeutet `type=1`?

| Wert | Enum (Strings/Disassembly) | Bedeutung |
|------|---------------------------|-----------|
| **0** | `kAMRestorableDeviceEventDiscovered` / „Attached“ | Gerät erscheint im Restorable-Set (`_AMRestorableAddNewDevice`) |
| **1** | `kAMRestorableDeviceEventDisappeared` / „Disappeared“ | Gerät verlässt das Restorable-Set (`_AMRestorableRemoveDevice`) |

**`type=1` ist nicht „Attached“ — es ist Disappeared.**

Strings im Framework: `Attached`, `Disappeared`, `mdrsDevice:%p attached to restorableDevice:%p`, `deviceEvent == kAMRestorableDeviceEventDiscovered || deviceEvent == kAMRestorableDeviceEventDisappeared` (AMPDevicesAgent).

---

## 4. Wo liegt der RestorableDeviceRef?

| Pfad | Register | Inhalt |
|------|----------|--------|
| **A** (`event < 2`) | **x0** | `__AMRestorableDevice*` aus `[event+0x20]` |
| **B** (`event == 0x64`) | **x0** | ebenfalls `[event+0x20]` |
| **C** (`event == 0xc8`) | **x0** | ebenfalls `[event+0x20]` |
| — | x1 | Event-Kind (A) oder `[event+0x30]` (B/C) |
| — | x2 | Registrierungs-`flags` (A) oder `[event+0x40]` / client+0x10 |

**Nicht in x1 oder x2** für den Standard-Attach/Disappear-Pfad.

---

## 5. Evidenz aus Phase-2-Log (falsche Interpretation)

Phase-2 nutzte fälschlich:

```c
void (*callback)(int type, AMRestorableDeviceRef device, void *user_data);
```

Log (`phase2_put_into_dfu.txt`):

```
#1  type=0  device=0x0  arg0=0xa1454140  arg1=0x0  arg2=0x0
#2  type=1  device=0x0  arg0=0xa1454140  arg1=0x1  arg2=0x0
#3  type=0  device=0x0  arg0=0xa1454000  arg1=0x0  arg2=0x0
```

**Korrekte Lesart (Pfad A):**

| Callback | x0 (Device) | x1 (Event) | x2 (flags) |
|----------|-------------|------------|------------|
| #1 | `0xa1454140` | 0 Discovered | 0 |
| #2 | `0xa1454140` | 1 **Disappeared** | 0 |
| #3 | `0xa1454000` | 0 Discovered (Recovery-Instanz) | 0 |

`device=0x0` im Log ist ein **Artefakt der falschen Parameterzuordnung** (`device` wurde aus `arg2` gelesen, das nur `flags=0` enthält). Die Device-Refs stehen in **`arg0` / x0**.

Ablauf nach EnterRecovery:

1. **#2** — BootedOS-Restorable verschwindet (`Disappeared`, gleicher Ref `0xa1454140`)
2. **#3** — neuer Recovery-Restorable erscheint (`Discovered`, Ref `0xa1454000`)

Match scheiterte, weil `on_restorable` bei `arg1 < 0x1000` `device = arg2` setzte → immer NULL → `no_restorable_match_after_recovery`.

---

## 6. ABI-Probe (listen-only, 20 s)

Artefakt: `exports/put_into_dfu_runtime_20260711_181047/internal/restorable_abi_probe.txt`

```
ABI_CALLBACK  #1
  x0  0x100d98aa0  readable=yes   (Device-Ref)
  x1  0x0           (Discovered)
  x2  0x0           (flags)
```

Entspricht Pfad A bei Registrierungs-Replay bereits attachter Geräte (`w0=0` in `RegisterForNotifications`).

---

## 7. Crashlog-Korrelation

`put_into_dfu_phase2-2026-07-11-203012.ips`, Thread `com.apple.mobiledevice.mobilerestore.client.1`:

- Frame: `on_restorable` ← `__thr_AMRestorableDispatchEvent`
- Thread-State beim Crash: **x0 = gültiger Pointer**, x1=0, x2=0
- Bestätigt: Dispatch ruft mit Device in **x0** auf; Absturz durch falsche Nutzung in `on_restorable` (Zugriff über falsches „device“-Feld / NULL).

---

## 8. Abgeleitete korrekte Callback-Deklaration (Pfad A, empfohlen)

```c
typedef struct am_restorable_device *AMRestorableDeviceRef;

typedef enum {
    kAMRestorableDeviceEventDiscovered  = 0,
    kAMRestorableDeviceEventDisappeared = 1,
} AMRestorableDeviceEvent;

void restorable_callback(
    AMRestorableDeviceRef device,   // x0 — hier liegt der Ref
    unsigned int event,             // x1 — 0=Discovered, 1=Disappeared
    unsigned int flags              // x2 — RegisterForNotifications-Flags, nicht user_data
);
```

Für Match nach Recovery: **`event == 0` (Discovered)** und `device == x0` aus dem letzten relevanten Callback (#3 oben).

---

## 9. Was bewusst nicht getan wurde

- Kein neuer Recovery-Lauf
- Kein PutIntoDFU
- Kein `CreateFromAMDevice`
- HomePod nicht automatisch aus Recovery geholt

---

## 10. Nächster Schritt (nach Freigabe, nicht ausgeführt)

Phase-2-Callback auf Pfad-A-Signatur umstellen (naked trampoline oder explizite Parameter `(device, event, flags)`), Match auf `event==0` + Identität aus `x0`, dann erneut testen — **erst nach expliziter Nutzerfreigabe**.
