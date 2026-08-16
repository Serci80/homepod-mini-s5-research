# remotectl Original Key — Connect-only (HomePod ncm-1)

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Zeitstempel:** `20260710_144535`  
**Binary:** `/usr/libexec/remotectl` (unverändert, nicht neu signiert)  
**Gerät:** `ncm-1` · ProductType `AudioAccessory5,1`  
**Dienst:** `com.apple.mobile.insecure_notification_proxy.remote`

---

## Phase 1 — belegte Syntax / Ablauf

### Hilfe

Alle abgefragten Varianten (`--help`, `help`, `list|show|browse|netcat --help`, Aufruf ohne Argumente) liefern dieselbe Usage-Ausgabe (Exit 0 bzw. Usage-Exit). Relevante Zeilen:

```text
usage: remotectl list
usage: remotectl show [-t type] (name|uuid|trait)
usage: remotectl browse [-d (type|name|uuid)] [-t timeout]
usage: remotectl netcat (type|name|uuid|trait) service
usage: remotectl get-property [-t type] (name|uuid|trait) [service] property
```

`man remotectl`: kein Manual-Eintrag auf diesem Host.

### Geräte- und Service-Auswahl (netcat)

| Element | Beleg |
|---------|--------|
| Syntax | `remotectl netcat (type\|name\|uuid\|trait) service` |
| Gerät hier | Name `ncm-1` (aus `remotectl list`) |
| Dienst | zweites Positionsargument, exakter Service-Name |
| Option `-F` | nur in Disassembly/`getopt("F")` und SSH-`ProxyCommand`-String; **nicht** in der netcat-Usage-Zeile; öffnet fd-pass-Pfad statt stdin/stdout-Relay |

### Was netcat öffnet

Disassembly netcat-Hauptpfad (`0x100003040`):

1. Gerät auflösen (`0x100005244` mit Device-Selektor + Service)
2. `remote_device_copy_service`
3. `remote_service_create_connected_socket` (Wrapper `0x1000067b4`)
4. ohne `-F`: Relay `0x100006810(stdin=0, stdout=1, sock)` über `kevent`/`read`/`write`

**Belegt:** netcat öffnet den **Socket-Transport**. Im netcat-Pfad **kein** Aufruf von `xpc_remote_connection_create_with_remote_service`.

### stdin

Relay: bei `read`-Länge **>0** wird auf den jeweils anderen FD geschrieben; bei Länge **0** wird der Write übersprungen (`cbz` zurück zur kevent-Schleife).  
**Folge:** alles, was auf stdin liegt, geht byteweise an den Dienst.  
**Connect-only:** `stdin` = `/dev/null` → keine gesendeten Nutzdaten-Bytes.

### Timeout

- `netcat`-Usage: **kein** `-t`
- `browse`-Usage: `[-t timeout]` — gilt nur für browse  
**Laufzeitlimit hier:** externes `perl -e 'alarm 3; exec @ARGV'` (Prozessende nach ≤3 s). Kein remotectl-netcat-Flag geraten.

### Beenden ohne Nutzdaten

- Relay beendet bei kevent-`EV_EOF` (Filter-Flags) mit `close` auf kqueue/Socket/FDs
- Prozessende (Alarm/Signal) beendet ebenfalls  
Im Fehlerfall vor dem Relay: sofortiges `errx` / Exit ohne Relay-Schleife

---

## Phase 2 — einmaliger Connect-only-Lauf

### Verwendeter Befehl

```text
perl -e 'alarm 3; exec @ARGV' -- \
  /usr/libexec/remotectl netcat ncm-1 com.apple.mobile.insecure_notification_proxy.remote \
  </dev/null
```

Stdout in Logdatei, stderr getrennt; kein Text/Newline/XPC auf stdin.

### Protokoll

| Feld | Wert |
|------|------|
| Gerät gefunden | ja (`list`: `ncm-1` / `AudioAccessory5,1`; netcat-Fehlertext nennt `ncm-1/…`, nicht „No device found“ / „Unable to find service“) |
| Service gefunden | ja (stderr ist `Unable to **connect** …`, nicht `Unable to find service …`; Disassembly: connect-Fehler nach erfolgreichem `copy_service`) |
| Verbindung geöffnet | nein |
| UsesRemoteXPC | `true` (`remotectl get-property ncm-1 com.apple.mobile.insecure_notification_proxy.remote UsesRemoteXPC`) |
| Exit-Code | **69** (`0x45`, `errx` nach `create_connected_socket == -1`) |
| stderr | `remotectl: Unable to connect to ncm-1/com.apple.mobile.insecure_notification_proxy.remote` |
| empfangene Byteanzahl | **0** |
| Dienst sendet zuerst Daten | nein |
| Dauer | 0,022 s (unter 3 s-Alarm) |
| sauberes Schließen | ja (Prozessende nach Fehler, kein hängendes Relay) |

Keine anderen Dienste. Keine Wiederholung. Kein tunnel/SSH/setup-ssh.

---

## Exportinhalt

`exports/homepod_remotectl_original_key.zip`:

- `homepod_remotectl_original_key.md`
- `help/` (Hilfeausgaben)
- `live_log_redacted.txt`
- `exact_command.txt` / `shell_command.txt`
- `phase1_facts.txt`
- keine Binärdateien, keine Rohpayloads, keine privaten Gerätekennungen
