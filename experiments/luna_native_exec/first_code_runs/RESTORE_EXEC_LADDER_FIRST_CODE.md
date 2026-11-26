# iBoot-/Restore-Vertrauenskette → FIRST CODE (2026-11-26)

**Mandat:** Reversible-Only aufgehoben; **irreversible** Schritte weiter mit **per-Step-Freigabe** (`RISK_REGISTER_DESTRUCTIVE.md`).

## Legende

| Stufe | Bedeutung |
|-------|-----------|
| **T** | Theoretisch (Architektur/Apple-Doku/Peers) |
| **B** | Technisch belegt (IPSW, Strings, PyMobileDevice3, historische Artefakte) |
| **L** | Live am t8006 getestet (reproduzierbarer Lauf) |

## Vertrauenskette (Apple)

```
DFU/iBSS → iBEC → Recovery iBoot (0x1281)
    → TSS-personalisierte Komponenten (IMG4)
    → RestoreRamDisk + `ramdisk`
    → RestoreKernelCache + `bootx` (boot-args: rd=md0 …)
    → RestoreOS (0x12AC) → restored/ASR → Booted APFS
```

**Schlüssel:** ApImg4Ticket + Nonce-Bindung; **kein** Fremdbinary ohne Ticket/Personalization.

## Ausführungswege außerhalb App-Install

| Pfad | T | B | L | FIRST CODE? |
|------|---|---|---|-------------|
| CoreDevice `launch_application` (SoundBoard) | ja | ja | ja | **Nein** (Apple-Binary) |
| `spawn_executable` / TEMPORARY | ja | ja | ja | **Nein** (ActionError 5) |
| `getappparameters` auf Booted-OS | ja | ja | ja | **Nein** (error) |
| `restoreserviced` + tethered TSS (Rose) | ja | ja | **ja** (2026-11-26) | Nur Restore-Vorbereitung |
| iBoot Ramdisk-Upload + `ramdisk` | ja | ja | **ja** (Upload OK; `ramdisk`-Stall) | **Nein** (kein Userspace ohne bootx) |
| `bootx` → RestoreOS **Update** | ja | ja | teilweise | Nur Apple-`restored` |
| `bootx` → RestoreOS **Erase** | ja | ja | **ja** (R2 2026-11-26, Stop vor Ramrod) | `mobile.restored` USB — **kein** Luna-Exec |
| Mod-IPSW / TrustCache-inject | ja | ja (Stufe2 CFW Lab) | nein | **Offen** ohne Signing-Hebel |
| usbliter8 / unsigned IMG4 | ja | ja (Repo) | DFU-abhängig | **Offen** — anderes Vertrauensmodell |
| SU-Ramdisk OTA (`arm64eSURamDisk`) | ja | ja | nicht am Bench 27.2 | Apple-signiert, kein Luna-Slot |

## Was Ramdisk-Anatomie zeigt (offline, 24K157)

Tool: `restore_ramdisk_anatomy_lab.py` → Report unter `restore_ramdisk_anatomy/`.

**B:** `restored`, `launchd`, AMFI-Pfad in Strings — klassische **Restore-Laufzeit**, kein Developer-Shell-Slot sichtbar ohne Mount-Tiefgang.

## Live-Hebel (autonom erlaubt)

| Tool | Wirkung |
|------|---------|
| `restore_serviced_tethered_preflight_probe.py` | Gerät baut echte TSS-Requests (Rose), kein Flash |
| `iboot_ramdisk_window_probe.py` | Signierte Ramdisk + `ramdisk`, **stop vor bootx**, Exit `-n` |

## Destruktiv → Freigabe-Liste

Siehe `RISK_REGISTER_DESTRUCTIVE.md`:

- `bootx` + `Erase`-Identity / `nand-enable-reformat`
- Finder Full-Restore, ASR/Ramrod durchlaufen lassen
- Persistente IMG4-Komponenten ohne Rollback-Plan

## Zielkriterium FIRST CODE

Nachweis: **eigener Mach-O-Prozess** oder **eindeutiger Luna-Marker** in Geräte-Logs/FS — nicht `irecovery`-Erfolg, nicht `restored`-Start, nicht SoundBoard-PID.