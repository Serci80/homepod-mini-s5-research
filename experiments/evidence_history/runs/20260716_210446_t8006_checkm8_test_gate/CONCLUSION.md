# t8006 checkm8-class — Live-Testentscheidung

## Hypothese
Früher SecureROM-Pfad / checkm8-Klasse auf CPID `0x8006` ist mit usbliter8-Payloads nutzbar.

## Pflicht-Vorbedingung
USB `VID 05AC / PID 0x1227` (SecureROM-DFU). Identify in `exploit.c` / `device_identify.c` lehnt jedes andere PID ab.

## Live-Ergebnis (dieser Run)

| Check | Ergebnis |
|-------|----------|
| HomePod am Bus | siehe preflight |
| `0x1227` | **nein** (typ. 0x12B0) |
| Pico/RP Host | siehe preflight |
| Static t8006 Payloads | vorhanden (`t8006_config`) |
| Null-Backend Identify 8006 | Contract PASS |

## Verdict
**BLOCKED** — Live-Schwachstellen-Test **nicht ausführbar**: kein SecureROM-DFU.
Ausgeführt: Gate-Check + Static/Contract. **Nicht** ausgeführt: crazy_transfer / overwrite gegen Gerät.

Nächster Schritt nur wenn `homepod_dfu_gate_check.py` → GATE=OPEN (Factory/MRE/unbekannte HW-Entry).

OUT: evidence/runs/20260716_210446_t8006_checkm8_test_gate
