# HomePod USB-NCM-Dienstzuordnung — IF 21 (en11) / IF 22 (en12)

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Quelle:** vorhandene Logs `20260710_132639`  
**Methode:** nur Auswertung; keine neuen Netzwerkabfragen

## Interface-Beleg

| dns-sd IF | Interface | Beleg |
|-----------|-----------|-------|
| 21 | en11 | `dns-sd -G`: IPv4 `169.254.117.139`, IPv6 `%en11` |
| 22 | en12 | `dns-sd -G`: IPv6 `%en12` |

IF 11 / en0 ist in dieser Zuordnung **kein** USB-NCM-Beleg und wird nicht dem HomePod zugerechnet.

## Hinweis zu Hostname / Port / TXT

- **Interface-Spalte** = Browse-`Add` auf IF 21 oder IF 22.
- **Hostname / Port / TXT** stammen aus `dns-sd -L`.
- Bei den meisten Lookups meldete `-L` **interface 11**, obwohl die Instanz auch auf IF 21/22 gebrowst wurde.
- Ausnahme: `_remoted` / `ncm` — Lookup meldete **interface 22**.

## Belegte Gerätekennungen (TXT)

Aus `dns-sd -L <REDACTED_NAME> _companion-link._tcp local.`:

| Feld | Wert | Status |
|------|------|--------|
| `rpMd` | `AudioAccessory5,1` | belegt |
| `rpVr` | `715.2` | belegt |

---

## Tabelle — nur IF 21 (en11) und IF 22 (en12)

| Diensttyp | Instanz | Interface | Hostname | Port | TXT | Status |
|-----------|---------|-----------|----------|------|-----|--------|
| `_companion-link._tcp` | `<REDACTED_NAME>` | 21 / en11 | `<REDACTED_NAME>.local.` | 49153 | `rpMd=AudioAccessory5,1 rpVr=715.2` (+ weitere Keys; MAC geschwärzt); Lookup-IF: 11 | sicher HomePod |
| `_companion-link._tcp` | `<REDACTED_NAME>` | 22 / en12 | `<REDACTED_NAME>.local.` | 49153 | wie oben; Lookup-IF: 11 | sicher HomePod |
| `_hap._tcp` | `HomePodSensor 138543` | 21 / en11 | `<REDACTED_NAME>.local.` | 57552 | `md=HomePod pv=1.1 c#=2 ff=2 ci=10 …`; Lookup-IF: 11 | sicher HomePod |
| `_hap._tcp` | `HomePodSensor 138543` | 22 / en12 | `<REDACTED_NAME>.local.` | 57552 | wie oben; Lookup-IF: 11 | sicher HomePod |
| `_sleep-proxy._udp` | `70-35-60-63.1 <REDACTED_NAME>` | 21 / en11 | `<REDACTED_NAME>.local.` | 50383 | nicht ermittelt; Lookup-IF: 11 | sicher HomePod |
| `_sleep-proxy._udp` | `70-35-60-63.1 <REDACTED_NAME>` | 22 / en12 | `<REDACTED_NAME>.local.` | 50383 | nicht ermittelt; Lookup-IF: 11 | sicher HomePod |
| `_meshcop._udp` | `<REDACTED_NAME>` | 21 / en11 | `<REDACTED_NAME>.local.` | 49153 | `vn=Apple mn=BorderRouter nn=MyHome10 tv=1.3.0 dn=DefaultDomain …`; Lookup-IF: 11 | sicher HomePod |
| `_meshcop._udp` | `<REDACTED_NAME>` | 22 / en12 | `<REDACTED_NAME>.local.` | 49153 | wie oben; Lookup-IF: 11 | sicher HomePod |
| `_srpl-tls._tcp` | `<REDACTED_NAME>` | 21 / en11 | `<REDACTED_NAME>.local.` | 853 | `dn=openthread.thread.home.arpa. …`; Lookup-IF: 11 | sicher HomePod |
| `_srpl-tls._tcp` | `<REDACTED_NAME>` | 22 / en12 | `<REDACTED_NAME>.local.` | 853 | wie oben; Lookup-IF: 11 | sicher HomePod |
| `_trel._udp` | `d6bf49526df9f15d` | 21 / en11 | `<REDACTED_NAME>.local.` | 56240 | `xa=… xp=…` (Binäranteile); Lookup-IF: 11 | sicher HomePod |
| `_trel._udp` | `d6bf49526df9f15d` | 22 / en12 | `<REDACTED_NAME>.local.` | 56240 | wie oben; Lookup-IF: 11 | sicher HomePod |
| `_remoted._tcp` | `ncm` | 22 / en12 | `<REDACTED_NAME>.local.` | 57549 | nicht ermittelt; Lookup-IF: **22** | sicher HomePod |
| `_airplay._tcp` | `MacBook Air von <USER> (2)` | 21 / en11 | nicht ermittelt | nicht ermittelt | nicht ermittelt | unklar |
| `_airplay._tcp` | `MacBook Air von <USER> (2)` | 22 / en12 | nicht ermittelt | nicht ermittelt | nicht ermittelt | unklar |
| `_raop._tcp` | `2225F1E0877F@MacBook Air von <USER>` | 21 / en11 | nicht ermittelt | nicht ermittelt | nicht ermittelt | unklar |
| `_raop._tcp` | `2225F1E0877F@MacBook Air von <USER>` | 22 / en12 | nicht ermittelt | nicht ermittelt | nicht ermittelt | unklar |

---

## Meta-Browse: Diensttypen auf IF 21/22 ohne Instanzzuordnung in dieser Tabelle

Aus `_services._dns-sd._udp` auf IF 21/22 gesehen, aber ohne eigene Instanzzeile oben bzw. ohne <REDACTED_NAME>-Instanz:

| Diensttyp | IF 21 | IF 22 | Anmerkung |
|-----------|-------|-------|-----------|
| `_airplay._tcp` | ja | ja | Instanz auf 21/22 = MacBook, nicht <REDACTED_NAME> |
| `_raop._tcp` | ja | ja | Instanz auf 21/22 = MacBook, nicht <REDACTED_NAME> |
| `_remoted._tcp` | nein | ja | Instanz `ncm` → siehe Tabelle |

---

## Explizit kein USB-NCM-HomePod-Beleg

| Diensttyp | IF in Meta-Browse | Bewertung |
|-----------|-------------------|-----------|
| `_ssh` | nur 11 | kein HomePod-USB-NCM-Beleg |
| `_sftp-ssh` | nur 11 | kein HomePod-USB-NCM-Beleg |
| `_apple-mobdev2` | nur 11 | kein HomePod-USB-NCM-Beleg |
| `_nrd` | nur 11 | kein HomePod-USB-NCM-Beleg |

Keine dieser Typen erschien auf IF 21 oder IF 22 mit Hostname `<REDACTED_NAME>.local.`.

---

## Nicht ermittelt

| Wert | Status |
|------|--------|
| AirPlay/RAOP-Instanz `<REDACTED_NAME>` auf IF 21/22 | nicht ermittelt |
| Hostname/Port/TXT für MacBook-AirPlay/RAOP auf IF 21/22 | nicht ermittelt |
| TXT für `_sleep-proxy` <REDACTED_NAME> | nicht ermittelt |
| TXT für `_remoted` / `ncm` | nicht ermittelt |
| `dns-sd -L`-Antwort auf IF 21 für companion/hap/sleep-proxy/meshcop/srpl/trel | nicht ermittelt (Lookup meldete IF 11) |

---

## Logs in diesem Export

Nur geschwärzte vorhandene Logs mit Bezug zur USB-NCM-Zuordnung (`20260710_132639`).
