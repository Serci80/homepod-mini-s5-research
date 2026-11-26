# iBoot/Restore — Lauf 2026-11-26 (Mandat „volle Freigabe“)

## Neue Policy

- Irreversible Pfade **erlaubt zu untersuchen**; Ausführung destruktiver Schritte nur per `RISK_REGISTER_DESTRUCTIVE.md`.
- Matrix: `RESTORE_EXEC_LADDER_FIRST_CODE.md`.

## Heute getestet (L)

| Lauf | Ergebnis |
|------|----------|
| `restore_serviced_tethered_preflight_probe.py` (Rose, 24K157 Erase-Identity) | **ok** — Gerät baut echten `DeviceInfoRequests` inkl. `Rap,Ticket`-Tags |
| `iboot_ramdisk_window_probe.py` | Upload **118 MB RestoreRamDisk** OK; `ramdisk`-Befehl **USB stall** (bekannt am HomePod, vgl. Stage4/attempt3) |
| Geräte-Rückkehr | `irecovery -n` → danach **connected** / Tunnel |

## Offline belegt (B)

| Befund | Quelle |
|--------|--------|
| Restore-Ramdisk 24K157: `restored_external`, `launchd`, `/usr/local/bin/restored_external` | `strings` auf Stock-DMG (`restore_ramdisk_anatomy/20261126_154615`) |
| Plain-DMG **nicht** per `hdiutil` mountbar (verschlüsseltes/IMG4-Payload-Format im IPSW) | `hdiutil_rc=1` |

## Theoretisch, noch ohne FIRST CODE (T)

- Eigener Code in Recovery-Userspace nur nach **signiertem** `bootx` in RestoreOS oder Trust-Break.
- `getappparameters` möglicherweise nur in RestoreOS — **Live offen** (braucht `0x12AC`, Risiko R1/R2).

## Werkzeuge (neu)

- `restore_ramdisk_anatomy_lab.py`
- `restore_serviced_tethered_preflight_probe.py`
- `iboot_ramdisk_window_probe.py` (Stall-tolerant, kein bootx)

## Nächster Hebel (Vorschlag)

1. **RestoreOS-Fenster ohne ASR:** Stage4-Pfad bis `0x12AC`, **Stop vor Ramrod** — nur lesend `getappparameters` / USB-Enumeration → erfordert **Freigabe R2** (Erase-TSS in Stage4-Skript).
2. **Ramdisk-Handoff** wie `attempt3` (libusb release → `irecovery`-CLI) — autonom, kein bootx.
3. **Bypass-Pfad SU-Ramdisk** vs. Restore-Ramdisk Diff (OTA) für Exec-Oberflächen.

**FIRST CODE EXECUTION: NEIN**