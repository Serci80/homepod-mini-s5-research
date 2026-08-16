# CONCLUSION decision_chain_unplug_diff (updated)

## BEWIESEN
| Phase | USB | Browse | RTSP | flags |
|---|---|---|---|---|
| Mac baseline | 0x12B0 | 0 | 0 | **0x180404** |
| Power (unplug) | none | 1 | **1** | **0x5a0c04** |
| Replug-Samples | **none** (USB nicht re-enum) | 1 | 1 | 0x5a0c04 |

- RTSP kovariiert mit **USB-Präsenz**, nicht mit Browse allein.
- **Neue Korrelation:** flags `0x180404` (Mac-USB, RTSP zu) ↔ `0x5a0c04` (Power, RTSP offen). Diff = `0x100000` (wired?) + weitere Bits (`0x5a0c04 - 0x180404`).

## PARTIAL / Operator
Replug-Phase erfasste **kein** erneutes `0x12B0` — Cue kam vor USB-Enum oder Kabel noch nicht dran.
→ Nächste Messung: `dc replug2` wenn Mac wirklich steckt und ioreg 4784 zeigt.

## HostAttached
ideviceinfo fehlt auf Host — kein Lockdown-Diff in diesem Lauf.

## Entscheidungskette
Erstes messbares Ereignis nach Unplug: flags-Wechsel + RTSP öffnet **bevor** Browse sich ändert (Browse war schon 0→1 beim ersten Power-Sample).
