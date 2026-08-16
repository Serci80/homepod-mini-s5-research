# CONCLUSION decision_chain_replug2

## Vergleich (Unplug-Power vs Replug2 Recheck)

| Phase | USB | NCM ifaces / ioreg | CoreDevice | AirPlay flags | RTSP :7000 |
|---|---|---|---|---|---|
| Unplug power (`decision_chain_unplug_diff` `02_power_*`) | none | 0 / 0 | available | **0x5a0c04** | **1** |
| Replug2 Proben `replug2_01..12` (dieser Lauf) | **0x12B0** | 0 / 1 | none | *(leer — Host-mDNS tot)* | 0 |
| Replug2 Recheck `replug2_recheck` (`recheck_full/`) | **0x12B0** | **2 / 1** | **connected** | **0x5a0c04** | **0** |

### Kurzantwort auf die Frage „flags zurück auf 0x180404?“

**Nein.** Nach erfolgreichem Recheck mit arbeitendem `dns-sd`: flags bleiben **`0x5a0c04`**, nicht `0x180404`.  
RTSP Y = **0** (TCP :7000 zu / kein RTSP/1.0 200 auf `<PRIVATE_IP>`).  
USB = **0x12B0**, NCM ioreg = **1**, NCM ifaces = **2**, CoreDevice = **connected**.

## mDNS / Host

- Original-Run `samples/01..12`: `DNSServiceBrowse/Resolve failed -65563 (Service Not Running)` → Resolve=0, flags leer. Das war ein **hostseitiger mDNS-Ausfall**, kein Geräte-Befund zu flags.
- Recheck: `dns-sd -L "<DEVICE_NAME>" _airplay._tcp` liefert Resolve + `flags=0x5a0c04` (Hostname `<DEVICE_NAME>-2.local.:7000`). Host-mDNS wieder OK.

## USB (ioreg, aktuell)

- HomePod `idProduct` = **4784 = 0x12B0** (BootedOS) — erwartet, verifiziert.

## Deutung vs Unplug-Korrelation

- Unplug-Power: flags `0x5a0c04` **und** RTSP=1 bei USB=none.
- Replug2 (USB wieder da): flags **bleiben** `0x5a0c04`, aber RTSP **schließt** (0). Das widerspricht einer einfachen „flags == 0x5a0c04 ⇒ RTSP offen“-Regel; RTSP kovariiert hier eher mit **USB-Abwesenheit**, nicht mit dem flags-Wert allein.
- Mac-Baseline (Unplug-Lauf): flags `0x180404` + USB `0x12B0` + RTSP=0 — dieser flags-Rücksprung ist im Recheck **nicht** eingetreten.

## Artefakte

- Timeline Original: `service_timeline.csv` (12× empty flags / Resolve=0)
- Recheck CSV: `recheck_full/service_timeline.csv` / `recheck_full/row.csv`
- Manual: `recheck_full/manual_airplay_L.txt`, `recheck_full/manual_rtsp_200.txt`
- Probe SUMMARY: `recheck_full/SUMMARY.txt`


## Entscheidungskette — Update (BEWIESEN)
Nach Replug2: USB `0x12B0` + NCM + CoreDevice connected → **RTSP=0**, aber flags bleiben **`0x5a0c04`** (wie Power-only).

| Label | Aussage |
|---|---|
| **BEWIESEN** | AirPlay-TXT-flags sind **nicht** der Listener-Gate: gleiche flags `0x5a0c04` bei RTSP=1 (Power) und RTSP=0 (Mac). |
| **BEWIESEN** | Rückweg USB-Attach schließt :7000 auch ohne Flag-Flip zu `0x180404`. |
| **WAHRSCHEINLICH** | `0x180404` war sticky/Session-<SESSION_REDACTED> früherer Mac-USB-Läufe, nicht direkte Lock-Variable für listen(). |
| **FEHLT** | Device-seitiger Entscheider nach USB-Enum (weiterhin). |

Erstauslöser bleibt: **USB-Host-Enumeration** → Pod-Policy → kein listen(:7000).
