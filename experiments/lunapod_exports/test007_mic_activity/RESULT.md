# TEST-007 — Mikrofon-Aktivitätsvergleich (nur Beobachtung)

**Zeit:** 2026-07-12 16:58:51–16:59:52 +0200  
**Ziel:** <PRIVATE_IP> · Mac <PRIVATE_IP>  
**Modus:** passiv (dns-sd Snapshots, netstat/lsof, Browse) · kein MITM · keine Payloads  
**Export:** `exports/test007_mic_activity/`

| Phase | Fenster |
|-------|---------|
| Baseline Idle | 16:58:51–16:59:13 (~22s) |
| Aktivitätsfenster | 16:59:13–16:59:52 (~39s) |

**Hinweis:** Während ACTIVITY_START war die Aufforderung „Aktivierungswort + Frage“ aktiv. Ob der HomePod tatsächlich reagiert hat, ist aus den Metadaten **nicht verifizierbar**.

## Limitationen

1. **tcpdump** auf Sibling-WLAN: Startfehler im Rerun → pcap **0 Bytes**. Selbst mit Capture sieht der Mac typischerweise **keinen** HomePod→Internet-Unicast.
2. **netstat/lsof** auf dem Mac zeigten **keine** TCP/UDP-Sockets zu `<PRIVATE_IP>` in Baseline oder Aktivität.
3. Beobachtungspunkt = Mac, nicht Router/SPAN.

## Vergleich Baseline vs. Aktivität

### mDNS / TXT / Ports

| Dienst | Port | TXT-Änderung Idle→Aktiv |
|--------|------|-------------------------|
| Companion | 49153 | **keine** (rpHN/rpBA/… identisch über alle 7 Snaps) |
| AirPlay | 7000 | **keine** (btaddr/gid/deviceid/… identisch) |
| HAP | 49396 | **keine** (id/s#/c#/… identisch) |

Keine neuen Service-Instanzen, keine Rmv-Events in den Browses (nur initiale Add).

### Lokale TCP/UDP (Mac ↔ HomePod)

- netstat-Timeline: **leer** bzgl. `.200`
- lsof TCP/UDP@`.200`: **leer**
- **Kein** neuer bidirektionaler Datenpfad Mac↔HomePod sichtbar
- **Kein** kurzlebiger Socket zu iPhone/Mac in diesen Samples

### Multicast

- Ohne pcap: nur bekannte Bonjour-Browse-Aktivität (dns-sd selbst), kein zusätzliches Multicast-Ziel nachweisbar

## Antworten auf die Leitfragen

| Frage | Ergebnis (dieser Lauf) |
|-------|------------------------|
| Lokale Änderungen nur während Mikrofonaktivität? | **Keine** in Companion/AirPlay/HAP-TXT, Ports, Mac-Sockets |
| Neuer bidirektionaler Datenpfad? | **Nicht beobachtet** (Mac↔HomePod) |
| Lokaler audio-bezogener Kanal? | **Nicht sichtbar** von diesem Beobachtungspunkt |

## Rohdaten

`snapshots/baseline_*` · `snapshots/activity_*` · `raw/browse_*.txt` · `raw/netstat_timeline.txt` · `meta.txt`
