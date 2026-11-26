# Destruktive / schwer reversible Schritte — Register

Vor **jedem** Punkt unten: Nutzer-Freigabe für **genau diesen** Schritt.

| ID | Schritt | Konkrete Folgen | Rollback |
|----|---------|-----------------|----------|
| R1 | `bootx` mit **Erase**-BuildIdentity + default boot-args | APFS-Reformat, Nutzdaten/Pairing weg, ggf. Einrichtung | Nur Full-Restore/Backup |
| R2 | Stage4 `run_luna_bypass_a_stage4_restoreos_boot.sh` bis Ende | Wie R1 + RestoreOS 0x12AC | IPSW-Restore |
| R3 | Modifizierte OS-DMG/TrustCache flashen | Bootloop, Restore erforderlich | Stock-IPSW |
| R4 | Blind `getnonces` + Custom-TSS-Injection (historisch SIGABRT-Risiko) | Instabile Recovery-Session | Power-cycle, `-n` |
| R5 | DFU + unsigned iBEC ohne eingespielten Plan | Brick-Risiko bis USB-Recovery | iBSS-Handoff, Apple-IPSW |

**Nicht** R1–R5: Ramdisk-Upload + `ramdisk` ohne `bootx`, tethered preflight, Recovery `-n`, offline IPSW-Analyse.