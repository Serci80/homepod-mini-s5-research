# G0 Run 20260715_193900 – Status

## BEWIESEN (dieser Lauf, Start)

Zum Capture-Zeitpunkt **war der HomePod nicht als USB-Gerät am Mac sichtbar**:

- `system_profiler` / ioreg HomePod: **leer**
- `devicectl`: kurz `available (paired)` → dann `unavailable`
- AirPlay: **kein** `<DEVICE_NAME>` / kein `AudioAccessory5,1` (nur AppleTV „<DEVICE_NAME>“, Mac, Samuel)
- HAP: `HomePodSensor 138543` weiter über WLAN

→ Diese Baseline ist **kein** gültiger Mac-USB-Referenzzustand für die Drossel-Hypothese.

## Nächster physischer Schritt (Operator)

**Option A (empfohlen):** Mac-USB anstecken → Chat „Mac wieder dran“ → Agent Captures Wired-Baseline → dann Netzteil-Phase.

**Option B:** Pod hängt schon nur am Apple-Netzteil → LED notieren + Chat **„Netzteil steckt“** → Agent misst Power-only (dns-sd).

## Ordner

`evidence/runs/20260715_193900_G0_power_only/`
