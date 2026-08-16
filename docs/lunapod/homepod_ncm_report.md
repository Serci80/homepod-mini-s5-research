# HomePod NCM-Netzwerkbericht — en11 / en12 / usbmuxd

**Datum:** 2026-07-10 13:23:57 (UTC+2)  
**Projekt:** LunaPod_Export  
**Diagnoseart:** ausschließlich lesend  
**Zeitstempel der Logs:** `20260710_132357`

---

## A. Belegt

### A.1 Interface en11

| Feld | Wert |
|------|------|
| Flags | `UP,BROADCAST,SMART,RUNNING,SIMPLEX,MULTICAST` |
| Status | `active` |
| MTU | 1500 |
| Media | `autoselect (100baseTX <full-duplex>)` |
| MAC | `[REDACTED-MAC]` |
| IPv4 | `169.254.154.125` / Netmask `0xffff0000` (`255.255.0.0`) / Broadcast `169.254.255.255` |
| IPv6 | Link-Local vorhanden (`fe80::…%en11`, im Log geschwärzt) |
| Options | `VLAN_MTU,CHANNEL_IO` |

### A.2 Interface en12

| Feld | Wert |
|------|------|
| Flags | `UP,BROADCAST,SMART,RUNNING,SIMPLEX,MULTICAST` |
| Status | `active` |
| MTU | 1500 |
| Media | `autoselect` |
| MAC | `[REDACTED-MAC]` |
| IPv4 | keine |
| IPv6 | Link-Local vorhanden (`fe80::…%en12`, im Log geschwärzt) |
| Options | `VLAN_MTU,CHANNEL_IO` |

### A.3 Hardware-Ports (`networksetup -listallhardwareports`)

| Feld | Wert |
|------|------|
| en11 in der Liste | nicht enthalten |
| en12 in der Liste | nicht enthalten |
| Gelistete Ports | en0 (Wi-Fi), en1/en2 (Thunderbolt), en3/en4 (Ethernet Adapter), bridge0 |

### A.4 Routen (`netstat -rn`) mit Bezug zu en11/en12

| Ziel | Interface | Beleg |
|------|-----------|-------|
| `169.254` (link#21) | en11 | vorhanden |
| `169.254.154.125/32` | en11 | Host-Route der lokalen IPv4 |
| `169.254.117.139` | en11 | Host-Route zu Peer-IP |
| `224.0.0/4` | en11 | Multicast |
| `255.255.255.255/32` | en11 | Broadcast |
| `fe80::%en11/64` | en11 | IPv6 Link-Local Netz |
| `fe80::%en12/64` | en12 | IPv6 Link-Local Netz |
| Neighbor `fe80::…` auf en12 | en12 | IPv6-Nachbar-Route vorhanden |
| Default-Route über en11/en12 | — | nicht vorhanden |

### A.5 ARP / Peer-Sichtbarkeit

| Feld | Wert |
|------|------|
| Peer auf en11 | `169.254.117.139` (`manuela.local`) — MAC `[REDACTED-MAC]` |
| Peer/Gateway auf en12 (IPv4 ARP) | kein Eintrag |
| Default-Gateway auf en11/en12 | kein Eintrag |

### A.6 Prozesse

| Prozess | PID | User | Pfad |
|---------|-----|------|------|
| usbmuxd | 141 | `_usbmuxd` | `/System/Library/PrivateFrameworks/MobileDevice.framework/Versions/A/Resources/usbmuxd -launchd` |
| audioaccessoryd | 491 | `<USER>` | `/System/Library/CoreServices/audioaccessoryd` |

### A.7 Offene Dateien / Verbindungen (`lsof`)

| Beobachtung | Beleg |
|-------------|-------|
| `lsof -nP -c usbmuxd` | leere Ausgabe (ohne erhöhte Rechte) |
| `lsof -nP \| grep … en11\|en12` | keine Socket-Zeilen für en11/en12 |
| `lsof -nP -c audioaccessoryd` | keine IPv4/IPv6/TCP/UDP/en11/en12-Zeilen |
| Systemweiter Treffer | nur Binary-Pfad von `audioaccessoryd` (REG/txt), kein Netz-Socket |

---

## B. Nicht ermittelt

| Wert | Status |
|------|--------|
| IPv4-Adresse auf en12 | nicht ermittelt (keine vorhanden) |
| Default-Gateway en11 | nicht ermittelt |
| Default-Gateway en12 | nicht ermittelt |
| IPv4-Peer/Gateway auf en12 | nicht ermittelt |
| Offene TCP/UDP-Verbindungen von usbmuxd über en11/en12 | nicht ermittelt |
| Offene Verbindungen von audioaccessoryd über en11/en12 | nicht ermittelt |
| Vollständige FD-Liste von usbmuxd (pid 141) | nicht ermittelt (keine Einsicht ohne erhöhte Rechte) |
| Hardware-Port-Name für en11/en12 in `networksetup` | nicht ermittelt |
| Duplex/Speed-Detail für en12 | nicht ermittelt (`media: autoselect` ohne 100baseTX-Angabe) |

---

## C. Interpretation

1. en11 und en12 sind aktiv und haben MTU 1500; en11 trägt eine IPv4-Link-Local-Adresse im Netz `169.254.0.0/16`, en12 nur IPv6-Link-Local.
2. Auf en11 ist ein IPv4-Peer sichtbar (`169.254.117.139` / `manuela.local`) inklusive Host-Route und ARP-Eintrag. Das ist ein Peer, kein klassisches Default-Gateway.
3. en11/en12 erscheinen nicht in `networksetup -listallhardwareports`; die Interfaces existieren dennoch in `ifconfig`/`netstat`.
4. usbmuxd und audioaccessoryd laufen. Ob sie aktuell Sockets über en11/en12 halten, ist mit den ausgeführten `lsof`-Befehlen ohne erhöhte Rechte nicht belegt.
5. Frühere USB-Diagnose (separater Bericht) zeigte usbmuxd als Owner von Interface 0 (Apple USB Multiplexor), nicht als Owner der NCM-Data-Interfaces; die NCM-Interfaces en11/en12 sind davon getrennt zu betrachten.

---

## D. Ausgeführte Befehle

```bash
ifconfig en11
ifconfig en12
networksetup -listallhardwareports
netstat -rn
arp -a
lsof -nP | grep -Ei "usbmuxd|audioaccessoryd|en11|en12"
ps aux | grep -Ei "usbmuxd|audioaccessoryd" | grep -v grep
```

Zusätzlich zur Auswertung (ebenfalls nur lesend):

```bash
lsof -nP -c usbmuxd
lsof -nP -c audioaccessoryd
grep -E 'en11|en12|169\.254' netstat_rn
```

---

## E. Logs

| Befehl | Geschwärzte Kopie |
|--------|-------------------|
| `ifconfig en11` | `logs/redacted/20260710_132357_ifconfig_en11.txt` |
| `ifconfig en12` | `logs/redacted/20260710_132357_ifconfig_en12.txt` |
| `networksetup -listallhardwareports` | `logs/redacted/20260710_132357_networksetup_listallhardwareports.txt` |
| `netstat -rn` | `logs/redacted/20260710_132357_netstat_rn.txt` |
| `netstat -rn` (en11/en12-Auszug) | `logs/redacted/20260710_132357_netstat_rn_en11_en12.txt` |
| `arp -a` | `logs/redacted/20260710_132357_arp_a.txt` |
| `lsof …` | `logs/redacted/20260710_132357_lsof_usbmuxd_en11_en12.txt` |
| `ps aux …` | `logs/redacted/20260710_132357_ps_usbmuxd_audioaccessoryd.txt` |

Rohdaten: `logs/raw/`. MAC-Adressen und IPv6-Link-Local-Adressen in `logs/redacted/` geschwärzt.
