# Autonomous Research Freigabe

**Erteilt:** 2026-07-15  
**Gerät:** eigener HomePod mini  
**Modus:** Arbiter entscheidet selbstständig; Fokus = Ursache (Gatekeeper), nicht Testvolumen.

## Auftrag

- Hypothesen bilden und live prüfen  
- Testreihen automatisieren  
- Recovery/Restore nur wenn wissenschaftlich nötig (mit Snapshot + Begründung + Diff)  
- Forschung endet bei ausreichendem Ursachenbeleg oder Hardwaregrenze  

## Labels

BEWIESEN · WAHRSCHEINLICH · SPEKULATION

## Stand vor Freigabe (kurz)

G0: Power-only → HomePod-AirPlay **sichtbar**; Mac-USB → AirPlay **weg**, HostAttached true.  
→ Gatekeeper-Verdacht: USB-Host-Pfad / HostAttached (nicht reines Netzteil-PD allein).

## Stand nach Freigabe-Korrektur

Pflichtmatrix ist führend (`docs/PFLICHTMATRIX.md`). Frühes Stoppen nach Hypotheseneingrenzung ist **untersagt**.

Autonom gestartet: **G5b** (Timing + funktional).  
Recovery/Restore bleiben in der Queue und werden **nicht** wegen „höherem Gain anderswo“ gestrichen.

## Fortsetzung 2026-07-15 (bindend)

Siehe `docs/MATRIX_CONTINUATION.md` und `docs/INVASIVE_AUTO_ESCALATION.md`:
- Reihenfolge: nichtdestruktiv zuerst; dann Update/Restore wenn nichtinvasiv ausgeschöpft und maximaler Gain  
- Nicht nach Zwischenergebnissen stoppen  
- Unbekannter Faktor → **neue Messmethode**  
- **Stehend:** bei Eskalationskriterien → Snapshot + REASON + offizieller Flash selbstständig; danach Post-Matrix-Diff  
- Runner: `tools/escalate_official_flash.sh --mode update|restore --autonomous-freigabe`
