# 04 — DeveloperModeStatus

## Belege

### A) mobile_image_mounter

- Command: `QueryDeveloperModeStatus`
- Antwort: `response_DeveloperModeStatus true`
- Logs: `evidence/redacted/20260710_160844_image_mounter_query.stdout.txt`, extended probe, ddi_map state, open_doors sweep
- Stufe: **BESTÄTIGT**

### B) CoreDevice

- Feld: `developerModeStatus: enabled` (JSON) bzw. `developerModeStatus: enabled` in details TXT
- Quellen: `ddi_map_devicectl_info_details.txt`, `homepod_details.json` (11.07.)
- Stufe: **BESTÄTIGT**

## Was daraus folgt

- Gerät meldet Developer Mode als aktiv/enabled — **BESTÄTIGT**
- Daraus folgt **nicht** automatisch: DDI gemountet oder DDI-Services aktiv — siehe Kap. 05/06

## Was nicht belegt ist

- Wann/wie Developer Mode erstmals gesetzt wurde (Factory vs. User vs. Tool) — **OFFEN**
- Ob Abschalten möglich/getestet — **OFFEN** (nicht Teil dieser Spur)
