# Kontrollierter Recovery-Test — Protokoll

**Ziel:** Zusätzliche Dienste/Fähigkeiten in Recovery vs. Booted-OS; **kein** neuer Exec ohne technische Begründung.

## Freigabe

- **Vorbereitung:** erteilt.
- **Moduswechsel + Exit:** Nutzer 2026-11-26 — *volle Berechtigung*.

## Scope

| Erlaubt in diesem Lauf | Ausgeschlossen |
|------------------------|----------------|
| `RestoreService.enter_recovery()` über RSD | Flash, Erase, IPSW-Restore |
| USB/`irecovery` **lesend** (`-q`, `-m`) | `getnonces`, iBEC/iBSS, Ramdisk |
| `irecovery -n` Exit | Boot-Komponenten ändern |
| tunneld-Probe nach Exit | |

## Epistemik (korrigiert)

- Fehlende SoundBoard-Download-Strings → **offen**, kein vollständiger AFC-Consumer-Widerleg.
- 4 s ohne fremde FSEvents → **offen**, kein Dateileser-Widerleg.

## Ablauf

1. **PREPARE** — Baseline: USB, RSD-Katalog, `getpreflightinfo`, `irecovery -q` (Fail erwartet).
2. **ENTER** — `enter_recovery`, 8 s Wartezeit.
3. **OBSERVE** — USB `0x1281?`, `irecovery -q`/`-m`, Tunnel noch da?
4. **EXIT** — `irecovery -n`, bis 90 s auf Tunnel warten.
5. **DIFF** — Normal vs. Recovery Service-/USB-Snapshot im JSON.

## Werkzeug

```bash
python3 experiments/luna_native_exec/recovery_controlled_test.py \
  --out experiments/luna_native_exec/first_code_runs/recovery_controlled_$(date +%Y%m%d_%H%M%S).json \
  --i-consent-enter-recovery \
  --i-consent-exit-recovery
```

## Exec-Hypothese in Recovery

**Vor dem Lauf:** Hypothese — Recovery-RAMdisk könnte andere `restoreserviced`-Policies oder iBoot-Befehle exponieren; **FIRST CODE** weiter nur bei nachgewiesenem eigenem Prozess/Marker.

**Nach dem Lauf:** siehe Berichtabschnitt im JSON + `RECOVERY_CONTROLLED_VERDICT_*.md`.