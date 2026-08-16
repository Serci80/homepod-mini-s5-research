# HOMEPOD-AUDIO-002 — PCAP metadata evaluation

## CAPTURE VALID
**nein** (für Phase-7-USB-Protokoll)

## MIC ACTIVATION CONFIRMED
nicht aus Phase-7-PCAPs ableitbar (keine Phase-7-Capture-Dateien)

## BASELINE VS ACTIVE

| Feld | Wert |
|------|------|
| neue Flows | — |
| neue Ports | — |
| neue Gegenstellen | — |
| Byte-Differenz | — |
| Interface | — |
| Mac-Prozesse | — |

**Ursache:** `phase7_usb_mic_activity/captures/` enthält **0** PCAPs.  
Erwartet wären getrennte Baseline-(~20s)- und Active-(~30s)-Captures auf **en12/en13** plus Siri-Zeitstempel.

### Gefundene, aber out-of-scope Dateien

- `/private/tmp/test007_homepod.pcap` — 2973696 bytes — tcpdump -i en0 host <LAN-IP> (WLAN path), not USB en12/en13; not labeled baseline/active Phase-7 artifacts
  - readable packet lines (metadata count only): 14552
  - note: counts do **not** satisfy Phase-7 USB en12/en13 baseline/active requirement

- `/Users/<USER>/Desktop/LunaPod_Export/exports/test007_mic_activity/raw/homepod.pcap` — 0 bytes — 0-byte file in older test007 export; not en12/en13 baseline/active split

## VERDICT
**Test nicht schlüssig**

Leerer/fehlender Phase-7-Capture → laut Vorgabe **kein** Negativbefund zur Mikrofon-/USB-Aktivität.

### Nächster Schritt
PCAPs nach `~/Desktop/HomePod_Audio_Research_Working/phase7_usb_mic_activity/captures/` legen, z. B.:
- `baseline_en12.pcap` / `baseline_en13.pcap` (~20 s)
- `active_en12.pcap` / `active_en13.pcap` (~30 s nach Siri)
- `event_ts.txt` + `mic_confirmed.txt`

Dann erneute reine Metadaten-Auswertung anfordern.
