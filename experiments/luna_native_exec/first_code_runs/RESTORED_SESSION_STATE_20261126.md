# RestoreOS-Session-Zustand (2026-11-26)

## Beobachtung

Nach **`restored_start_peek`** (`StartRestore` ohne `RootTicket`-Antwort) akzeptiert dieselbe **0x12AC**-Instanz **kein zweites** `StartRestore`: sofort `ConnectionTerminatedError`.

**Regel für Folgeläufe:** In **einer** USB-Session `StartRestore` → auf `RootTicket` antworten → dann weitere DataRequests kartieren. **Kein** separates Peek vor vollständigem Mapper auf derselben Boot-Instanz.

## Implementiert

- `restored_data_request_mapper.py` — antwortet: `RootTicket`, `HostSystemTime`, leere Preflights, `BuildIdentityDict`; Stop vor `SystemImageData` / ASR.
- Pipeline: Mapper **vor** `restored_start_peek` (frische 12AC direkt nach `attempt3`).

## Aktueller Bench

- USB **0x12AC** stabil, aber **Zombie-Session** nach früheren Peeks.
- `irecovery -n` von 12AC: **kein** iBoot (erwartbar).
- **Reset:** Netzteil-Zug / Finder-Restore / erneut 1281→12AC nach Power-Cycle.

## Erfolgreicher Lauf

`restored_probe_20261126_151335`: RootTicket mit Session-Ticket OK; Reset via **VDM reboot** vor erneutem `attempt3`.

## Nächster Lauf

- Mapper `--max-messages` / `--wait-s` erhöhen, um **weitere DataTypes** nach NAND-Checkpoint zu erfassen.
- Host-Antworten für `BuildIdentityDict` / Preflight ergänzen, sobald in Timeline auftauchen.