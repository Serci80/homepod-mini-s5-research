# Recovery-Exit Ergebnisse

## Getestet (Software, ohne Restore)

### 1. MobileDevice Exit-Tool

- Quelle: `source/exit_recovery_once.c`
- API: `AMRecoveryModeDeviceSetAutoBoot(true)` + `AMRecoveryModeDeviceReboot`
- Ziel-USB: PID `0x1281`
- Dokumentiertes Ergebnis: **RC=0**, Gerät **blieb in Recovery**

### 2. irecovery

- Varianten u. a. `setenv` / `saveenv` / `reboot` / `go` / `-n`
- Ergebnis: **blieb Recovery**

### 3. Stromzyklus

- Ohne Mac: befreit nicht zuverlässig aus Recovery-Schleife nach EnterRecovery

## Erfolgreicher Rückweg

- **Finder „Aktualisieren“ / Wiederherstellen**
- Zwischenstufe RestoreOS PID `0x12AC`
- Danach wieder BootedOS `0x12B0`
- Hinweis: das ist ein Update/Restore-Pfad, kein leichtgewichtiger Exit

## Fazit für Control Panel

**Exit Recovery ohne Restore: nicht bestätigt.**  
Button bleibt deaktiviert: „Recovery verlassen – Befehl noch nicht bestätigt“.

Evidence: `evidence/exit_recovery_failed_redacted.txt`
