# Projektstatus (konsolidiert)

Stand der lokalen Forschung (ohne neue Tests in diesem Export).

## Belegte USB-Modi

| Modus | VID:PID | Produktstring (typisch) |
|-------|---------|-------------------------|
| BootedOS | `0x05AC:0x12B0` | HomePod |
| Recovery | `0x05AC:0x1281` | Apple Mobile Device (Recovery Mode) |
| RestoreOS | `0x05AC:0x12AC` | HomePod (während Finder-Restore) |
| DFU | — | nie beobachtet |

## Kernpfade

```
BootedOS (0x12B0)
    │
    ├─[A] AMDeviceEnterRecovery (1× getestet)
    │         ▼
    │     Recovery (0x1281)  — bleibt ohne Restore
    │
    └─[A] Finder Aktualisieren/Wiederherstellen
              ▼
          RestoreOS (0x12AC) → BootedOS (0x12B0)
```

## Tool-Ergebnisse

| Aktion | Ergebnis |
|--------|----------|
| `AMDeviceEnterRecovery` | API `kAMDSuccess` + sent; Recovery later via USB/Finder |
| `AMRecoveryModeDeviceSetAutoBoot(true)+Reboot` | RC=0, bleibt Recovery |
| irecovery setenv/saveenv/reboot/go | bleibt Recovery |
| `AMRestorableDevicePutIntoDFU` | No-Op ohne MRE |
| Finder Aktualisieren | Erfolg (einmal Fehler 2006, dann OK) |

## Netzwerk / Identität (kurz)

- Mini vs. Apple TV über Bonjour/ProductType unterscheidbar
- AirPlay/Companion/HAP inventarisiert (siehe AIRPLAY_COMPANION_HAP_FINDINGS.md)
- Identity Graph: siehe IDENTITY_GRAPH.md

## Risiken

EnterRecovery ohne belegten Software-Exit → Gerät kann in Recovery „hängen“.
Rückweg dann Finder Restore/Update (Firmware-Pfad).
