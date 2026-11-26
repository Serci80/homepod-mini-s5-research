# Rückweg Normalbetrieb — Verifikation (offline + Historie)

**Stand:** 2026-11-26 — Freigabe: kontrollierter Recovery-Test mit Exit.

## Gerät (Bench)

| Feld | Wert |
|------|------|
| UDID | `00008006-001C83020C03402E` |
| ECID (dez) | `8025344162611246` |
| CoreDevice | `HomePod-2.coredevice.local` **connected** |
| USB Booted | erwartet `0x12B0` (HomePod) |
| USB Recovery | erwartet `0x1281` |

## Erwartung im Normalbetrieb (vor Recovery)

- `irecovery -q` → **Unable to connect** (heute reproduziert — kein iBoot-USB im Booted-OS).
- **tunneld** `127.0.0.1:49151` → RSD mit ~80 Diensten; `restoreserviced` connect OK.
- `xcrun devicectl list devices` → HomePod **connected**.

## Primärer Exit (Recovery → Booted OS)

```bash
irecovery -i 8025344162611246 -n
```

- Entspricht `pymobiledevice3 restore exit`: `set_autoboot(True)` + `irecv.reboot()` (`pymobiledevice3/cli/restore.py`).
- **Kein** Restore, kein Erase, kein Ramdisk-Upload.

## Alternativen (falls `-n` hängt)

1. **VDM-Power-Cycle** (nur direkter TB/USB4-Port, ggf. `sudo pymobiledevice3 restore restart --vdm`) — historisch dokumentiert, nicht Standard.
2. **Manuell:** Netzteil ziehen / USB trennen → erneut Boot (Nutzer).
3. **Nicht** ohne Freigabe: Finder-Restore, `Behavior.Erase`, `t8006_restoreos_*` Full-Flash.

## Erfolgskriterien nach Exit

| Check | Kriterium |
|-------|-----------|
| USB | wieder HomePod Booted-PID (nicht `0x1281`) |
| `irecovery -q` | wieder **Unable to connect** |
| tunneld | RSD für `00008006…` innerhalb ~90 s |
| devicectl | `connected`, Modell AudioAccessory5,1 |

## Historisch bestätigt (anderer Kontext)

- `docs/current/RECOVERY_CONFIRMED.md`: Lockdown `EnterRecovery` → USB `0x1281` (API-Ebene).
- Früher: `pymobiledevice3 diagnostics restart` im Booted-OS → Reboot OK.
- `rebootdevice`-Capability in CoreDevice-Matrix sichtbar (nur bei aktivem Tunnel im Normalbetrieb).

## Live-Exit (2026-11-26, Run `95449180`)

| Schritt | Ergebnis |
|---------|----------|
| `irecovery -i 8025344162611246 -n` | **rc 0** |
| Danach `irecovery -q` | wieder **Unable to connect** |
| tunneld ≤120 s | **OK** (`tunnel_ok: true`) |

Artefakt: `recovery_controlled_20261126_153911.json`.