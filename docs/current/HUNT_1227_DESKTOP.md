# Hunt `0x1227` — Desktop Exhaustion (2026-07-18)

**Frage:** Kann Soft/Host-Code vom Schreibtisch SecureROM-DFU (`VID 0x05AC` / `PID 0x1227`) erzeugen?

**Antwort (BELEGT):** **Nein** — ohne `libMobileRestoreInternalExtensions.dylib` + Astris/SWD-Fixture bleibt `AMRestorableDevicePutIntoDFU` ein No-Op.

---

## Scan (Desktop)

| Artefakt | Status |
|----------|--------|
| `libMobileRestoreInternalExtensions.dylib` | **ABSENT** (Pfad + Verzeichnis fehlen) |
| Astris / Gorilla / Kong Binaries | **0 Treffer** auf Desktop + Apple/Xcode-Pfaden |
| LunaPod PutIntoDFU-Tools | vorhanden, nutzbar |
| usbliter8 | vorhanden, Gate nur bei `0x1227` |
| irecovery / MobileDevice | vorhanden |

Run-Scan: `evidence/runs/20260718_154128_hunt_1227/`

## Live-Exec

Run: `evidence/runs/20260718_154224_hunt_1227_exec/`

| Schritt | Ergebnis |
|---------|----------|
| Soft-Reboot (`pymobiledevice3 reboot`) | Command existiert in 9.36 nicht → skip |
| EnterRecovery | **OK** → USB `0x12B0` → `0x1281` |
| Luna Phase2 PutIntoDFU | Race/Abort (`no_bootedos_amdevice` / disconnected) |
| **Rewrite** `tools/put_into_dfu_from_recovery.c` | **SENT**, RC=`kAMDSuccess`, MRE=`NULL` |
| USB nach PutIntoDFU | **blieb `0x12B0`** (Restorable state=4) |
| SoftExit `irecovery -n` | Gerät offline/BootedOS; **kein `0x1227`** |

USB-Timeline (Auszug): `0x12B0` → `none` → `0x1281` → … → **0× `0x1227`**

## Neu geschrieben / genutzt

- `tools/hunt_1227.sh` — Orchestrator Soft+PutIntoDFU+Watch
- `tools/put_into_dfu_from_recovery.c` — PutIntoDFU ohne BootedOS-AMDevice

## Was auf dem Schreibtisch **nicht** hilft

- usbliter8 umschreiben/starten → braucht bereits `0x1227`
- PutIntoDFU wiederholen ohne MRE → bestätigt No-Op (heute erneut)
- Finder-Restore / SoftExit / Pad-Scan → historisch + heute: kein DFU-PID

## Einziger belegter Force-Pfad (nicht verfügbar)

**MRE** (`_MREPutIntoDFU`) + **Astris/SWD-Fixture** (Gorilla/Kong/…) — Factory/Service-Hardware. Fehlt auf Consumer-Mac und Desktop.

---

**Verdict:** Consumer-Desktop-Exhaustion für `0x1227` = **BLOCKED**. Nächster Gain nur mit echter MRE+SWD-Hardware, nicht mit weiterem Soft-Rewrite.
