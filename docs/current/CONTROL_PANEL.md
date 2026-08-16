# Control Panel

Tool: `tools/homepod_control_panel.sh`  
Launcher: `START_PANEL.command`

## Purpose

Local operator UI for **status** and a **guarded** Enter-Recovery action based only on the confirmed MobileDevice path. It is not a full device manager and does not implement Restore/Update.

## Status (`[1]`) — read-only

- Reads local config and USB `idProduct` via `ioreg`
- Labels modes: BootedOS `0x12B0`, Recovery `0x1281`, RestoreOS `0x12AC`
- Optionally prints `devicectl` excerpts when available
- **Does not** send EnterRecovery, exit, Sleep, Wake, or Restore

## Recovery start (`[2]`) — guarded state-changing

- Requires typing exactly `RECOVERY` **twice**
- Then runs `enter_recovery_once send-once` with the configured UDID
- Warns that software exit without Finder Update/Restore is **not** confirmed
- Builds the tool from `source/enter_recovery_once.c` if needed (links system MobileDevice; binary is gitignored)

## No automatic Recovery action

- Panel start shows a menu only
- No EnterRecovery on launch
- No background send

## Recovery leave (`[3]`) — disabled

- Documents that `SetAutoBoot`+`Reboot` returned RC=0 but stayed Recovery
- Even if the user types `BOOT`, the panel **refuses** to run an exit tool
- Does not claim a working software exit

## Sleep / Wake (`[4]` / `[5]`) — disabled

- No notification name confirmed
- No Sleep/Wake command issued

## No free shell arguments

- Menu-driven only; user choices map to fixed functions
- Does not pass arbitrary operator strings into shell evaluation beyond exact confirm tokens (`RECOVERY` / `BOOT`)

## Local configuration

- Requires `config/homepod_local.json` (UDID / CoreDevice UUID / display name)
- Example: `config/homepod_local.example.json` with placeholders
- **`config/homepod_local.json` is gitignored** — never publish real IDs

## No Restore / Update in panel

- Finder Update/Restore remains the only **documented** return path to BootedOS
- That path is **not** automated here

## Risk

Sending EnterRecovery can leave the device in Recovery with **no confirmed software exit**.  
Returning may require **Finder Aktualisieren/Wiederherstellen** (firmware path, RestoreOS `0x12AC`).

## Related

- `docs/RECOVERY_CALL_GRAPH.md`
- `docs/RECOVERY_EXIT_RESULTS.md`
- `docs/NEGATIVE_RESULTS.md`
