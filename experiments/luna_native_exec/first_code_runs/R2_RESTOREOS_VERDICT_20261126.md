# R2 — RestoreOS 0x12AC (Freigabe: JA, 2026-11-26)

**Artefakt-Root:** `r2_restoreos_20261126_145046/`

## Durchführung

| Schritt | Ergebnis |
|---------|----------|
| `enter_recovery` (RSD) | OK |
| `t8006_restoreos_boot_001_attempt3` | **SUCCESS_0x12AC** (~11 s nach bootx) |
| ASR/Ramrod-Session gestartet? | **Nein** (`no_asr_ramrod_session: true`) |
| TSS/Erase-Identity | Customer **Erase** 24K157; boot-args `nand-enable-reformat=1` gesetzt (in RAM — kein dokumentierter Flash-Lauf vom Host) |

## Oberfläche in RestoreOS (lesend)

| Kanal | Befund |
|-------|--------|
| USB | **0x12AC**, Product „HomePod“, Serial UDID |
| iBoot `irecovery` | **nicht** verbunden (erwartet) |
| usbmux / idevicepair | **`com.apple.mobile.restored`** (QueryType), Pair-Validate **-7** |
| tunneld RSD | **0** — kein CoreDevice-Stack |
| `restoreserviced` / `getappparameters` über RSD | nicht erreichbar |

**Neu belegt (L):** RestoreOS exponiert **andere Lockdown-Welt** (`mobile.restored`), nicht `mobile.lockdown` — erklärt fehlendes `getappparameters` vom Booted-Pfad.

## Exec / FIRST CODE

| Mechanismus | RestoreOS |
|-------------|-----------|
| Eigenen Mach-O starten | **Nein** (nur Apple-`restored_external` im Ramdisk — offline Strings) |
| `getappparameters` live | **Nicht getestet OK** — nächster Hebel: **restored**-Protokoll über USB (nicht RSD) |
| FIRST CODE EXECUTION | **NEIN** |

## Gerätestatus / Exit

Laut `RECOVERY_EXIT_RESULTS.md`: dauerhafter Exit aus Restore-Schleife oft nur **Finder Restore/Update**.

- Gerät vermutlich noch **0x12AC** oder Restored-UI bis Stock-Restore abgeschlossen.
- **Nächster Schritt (ohne Luna-Code):** Stock-IPSW 24K157 über Finder/Configurator **wenn** Setup zurück gewünscht — oder bewusst in Restored-Umgebung weiter sondieren.

## Werkzeuge

- `run_r2_restoreos_12ac.sh`
- `restoreos_12ac_readonly_probe.py`

## Bewertung R2-Hypothese

**Teilweise bestätigt:** RestoreOS ist erreichbar und host-sichtbar; **kein** paralleler Developer-Exec-Kanal wie CoreDevice; App-Staging über bisherige `restoreserviced`-API **nicht** in dieser USB-Laufzeit.