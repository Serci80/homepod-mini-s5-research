# Recovery-Einstieg — Voraussetzungen (ohne Durchführung)

**Stand:** 2026-11-26 — `restoreserviced` auf **laufendem** audioOS erreichbar; `getpreflightinfo` **ok**; `getappparameters` → `error`.

## Entscheidende unbekannte (vorher *ungeprüft live*, jetzt teilweise *blockiert*)

| Eigenschaft | Prüfung | Ergebnis |
|-------------|---------|----------|
| Recovery-RAMdisk in IPSW | `BuildManifest` Recovery Identity | **RestoreRamDisk** + **RestoreKernelCache** vorhanden |
| `restoreserviced` im Normalbetrieb | RemoteXPC connect | **OK** |
| App-Parameter/Staging im Normalbetrieb | `getappparameters` | **Fehler** — kein Exec-Staging über diesen Befehl im Booted-OS |
| Andere Policy in Recovery-OS | Gerät in Recovery | **Ungeprüft** — erfordert `enter_recovery` |

## Rückkehrstrategie (wenn freigegeben)

1. **Nicht** automatisch Full-Erase / `Behavior.Erase` (siehe `t8006_restoreos_boot_001_attempt3.py`).
2. USB: Recovery **0x1281**, DFU **0x1227** (bekannt am Bench).
3. Exit: `irecovery` reboot / normaler USB-Neustart; Verifikation `mode=normal` + Tunnel.
4. Kein `getnonces` blind (historisch SIGABRT).

## Freigabe-gated Befehl

`RestoreService.enter_recovery()` — 2026-11-26 mit Freigabe durchgeführt; Exit `irecovery -n` OK. Siehe `RECOVERY_CONTROLLED_VERDICT_20261126.md`.