# Stehende Freigabe: Autonome Update-/Restore-Eskalation

**Erteilt:** 2026-07-15 (dauerhaft)  
**Gerät:** eigener HomePod mini (`AudioAccessory5,1`)

## Regel

Sobald **alle nichtinvasiven Messmethoden ausgeschöpft** sind **und** ein offizieller Update-/Restore-/Flash-Vorgang den **höchsten verbleibenden Erkenntnisgewinn** verspricht:

1. Vorgang **selbstständig** ausführen (gemäß `docs/LUNA_RESEARCH_CHARTER_INVASIVE.md`)
2. **Vorher** automatisch vollständigen Snapshot + dokumentierten Grund (`REASON.md`)
3. **Nachher** gesamte relevante Testmatrix wiederholen und vergleichen

## Was zählt als „nichtinvasiv ausgeschöpft“?

Hosts-/Kabel-seitig ohne Firmware-Schreiben, u. a. bereits erledigt oder wirkungslos:

- Power-only ↔ Mac-USB A/B, Kaltboot #5/#6, Attach während Consumer #7  
- Mux/CoreDevice/Finder/NCM (#8–#11), NCM-Flicker, NCM-fe80 RTSP  
- Lockdown-Domain-Sweep (AirPlay/Power-Domains leer)  
- Host-Framework-Scan (kein Gatekeeper auf dem Mac)  
- Soft-Recovery-Exit bereits geklärt  

**Noch nichtinvasiv möglich** (vor Flash zu prüfen):

- gültiges/kompatibles IPSW entpacken und Device-Binaries (`airplayd` etc.) stringen  
- ggf. Host-Log während Attach mit erweiterten Predicates  

Wenn diese Restwege **fehlgeschlagen oder für die offene Hypothese niedriger Gain** sind → Eskalation.

## Erkenntnisgewinn-Priorität Flash

| Aktion | Typischer Gain |
|---|---|
| Offizielles **Update** (gleiche Linie, neuer/gleicher Build) | Persistenz der Policy nach Reboot/Image-Schreiben; Matrix #21 |
| Offizieller **Restore** (Löschen + Setup) | Zustand nach Wipe/Pairing; Matrix #22–#24/#26 |
| **FW-A/B** nur mit zweitem kompatiblem Image | #25 — sonst BLOCKED |

Bevorzugung: zuerst **Update**, Restore wenn Update nicht trennt oder Soft-Recovery/Brick-Pfad es verlangt.

## Accept-Strings in Gate-Tools

Unter dieser Freigabe gelten `I ACCEPT G2` / `I ACCEPT RESTORE RISK` als **vorab erteilt**, wenn der Runner mit `--autonomous-freigabe` und gültigem `REASON.md` startet.
