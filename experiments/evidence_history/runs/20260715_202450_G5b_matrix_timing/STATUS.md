# G5b STATUS

## Zyklus Mac → Power → Mac — ABGESCHLOSSEN

| | MAC1 | POWER | MAC2B (gültig) |
|---|---|---|---|
| USB | 0x12B0 / 500 | none | 0x12B0 / 500 |
| Browse AirPlay/RAOP | 0/5 | **7/7** | **0/3** |
| Resolve | 5/5 | 7/7 | 3/3 |
| flags | 0x180404 | 0x180404 | 0x180404 |
| RTSP :7000 | refused | **200 OK** | **refused** |
| Companion/HAP TCP | (offen MAC1) | gemischt | **OPEN** |

**Hinweis:** Frühe `mac2/` Timeline ungültig (Host mDNS -65563 unter Agent-Sandbox). Gültig: `mac2b/` + `mac2_recheck/`.

## BEWIESEN
Mac-USB ↔ Power-only ist **reproduzierbar** und **reversibel**:
- USB an → Browse weg + RTSP closed
- nur Netzteil → Browse + RTSP offen
- USB wieder → Browse weg + RTSP closed

## Nächster Pflichtmatrix-Schritt
Recovery #18–20 (Before-Snapshot → EnterRecovery → Verweil → Exit/Finder).
