# remotectl echo / echo-file — lokale Rekonstruktion

**Datum:** 2026-07-10  
**Zeitstempel:** `20260710_145705`  
**Scope:** nur lokale Analyse von `/usr/libexec/remotectl`; **kein** Live-Echo; **keine** Nachricht an Geräte

---

## 1. Hilfeausgaben

`remotectl echo --help` und `remotectl echo-file --help` existieren **nicht** als eigene Hilfe:

```
echo: illegal option -- -
```

Danach erscheint die globale Usage (stderr), u. a.:

```
usage: remotectl echo [-v service_version] [-d (type|name|uuid|trait)]
usage: remotectl echo-file (type|name|uuid|trait) path
```

**Fundstelle:** `logs/raw/20260710_145655_remotectl_echo_help.txt`, `20260710_145655_remotectl_echo_file_help.txt`; Disassembly `symbol559` @ `0x1000029b0` / `0x1000029e2`.

---

## 2. Syntax und Argumentreihenfolge

### `echo`

| Element | Beleg |
|---------|--------|
| CLI | `remotectl echo [-v service_version] [-d (type\|name\|uuid\|trait)]` |
| getopt-String | `"v:d:"` @ `0x100001b84` |
| `-v` | `strtoll(optarg, NULL, 10)` → `xpc_remote_connection_set_local_service_version` (wenn ≠ 0) |
| `-d` | Geräte-Selektor → `resolve_device(0, optarg, "com.apple.internal.xpc.remote.echo")` @ `0x100001be4` |
| Ohne `-d` | Fallback-Kette: `copy_unique_of_type(3)` → `(5)` → `(1)` mit stderr-Hinweisen |
| Service-Name | **fest** `com.apple.internal.xpc.remote.echo` @ `0x100001c90` — **kein** CLI-Argument für beliebige Services |
| Nachricht | **stdin**, zeilenweise (`fgetln`) |
| Kein Positional-Arg | nach getopt-Ende direkt Connect+Read-Loop |

### `echo-file`

| Element | Beleg |
|---------|--------|
| CLI | `remotectl echo-file (type\|name\|uuid\|trait) path` |
| argc | `cmp w0, #0x3` @ `0x100002c40` — exakt **2** Operanden nach `remotectl` |
| argv[1] | Geräte-Selektor → `resolve_device(0, argv[1], "com.apple.internal.xpc.remote.echo")` |
| argv[2] | Dateipfad → `xpc_file_transfer_create_with_path` |
| Vor Send | `fprintf(stderr, "Sending %s to %s.\n", path, device)` @ `0x100002c60` |
| argc ≠ 3 | `symbol559` → globale Usage, `exit(1)` |

**Hinweis zum Zielservice:** `com.apple.mobile.insecure_notification_proxy.remote` wird von `echo`/`echo-file` **nicht** als Parameter angeboten. Beide Befehle binden ausschließlich an `com.apple.internal.xpc.remote.echo` (Disassembly + Strings).

---

## 3. Geräteauswahl (`resolve_device` @ `0x100005244`)

Matching-Dictionary für `remote_device_copy_device_matching`:

| Key | Setzung |
|-----|---------|
| `DeviceType` | wenn Selector als Typ parsebar (`remote_device_type_parse`) |
| `DeviceName` | Selector-String, wenn `uuid_parse` fehlschlägt |
| `DeviceUUID` | Selector-String, wenn `uuid_parse` erfolgreich |
| `AvailableService` | immer der feste Echo-Service-Name |

Zusätzlich: `.rsd`-Suffix im Namen wird per `strstr` abgeschnitten (`".rsd"` @ `0x100005280`).

---

## 4. Service-Auswahl und RemoteXPC-Open

Nach `remote_device_get_state == 2` (CONNECTED):

```
remote_device_copy_service(device, "com.apple.internal.xpc.remote.echo")
  → xpc_remote_connection_create_with_remote_service(service, queue, 0)
  → xpc_remote_connection_set_event_handler(block @ 0x100025390)
  → [optional] xpc_remote_connection_set_local_service_version(-v)
  → xpc_remote_connection_activate
  → xpc_remote_connection_get_remote_service_version → stderr
```

**Fundstelle:** `logs/raw/20260710_145705_otool_echo_handler.txt` ab `0x100001c8c`.

---

## 5. Eingabeformat und erzeugte XPC-Typen

### `echo` (stdin)

| Schritt | API / Verhalten |
|---------|-----------------|
| Lesen | `fgetln(stdin, &len)` — Schleife bis EOF |
| Mindestlänge | `len >= 2` (`cmp x3, #0x2; b.lo` → Abbruch ohne Send) @ `0x100001d38` |
| Parse | `+[NSJSONSerialization JSONObjectWithData:options:error:]` mit **options = 4** (`NSJSONReadingFragmentsAllowed`) @ `0x100001d78` |
| Konvertierung | `__CFXPCCreateXPCObjectFromCFObject` @ `0x100001d98` |
| Send | `xpc_remote_connection_send_message(conn, xpc_obj)` @ `0x100001dc4` |
| Ungültig | stderr: `Rejecting invalid input message` / `Unable to render as XPC message` |
| Vor Send (echo-file) | `xpc_copy_clean_description` + `Sending Message: %s\n` |

**Format:** JSON-Zeilen (kein Plist-Pfad, keine XPC-Description-Datei, kein reines `echo` ohne stdin-Inhalt).

Erzeugbare Typen: alles, was `JSONObjectWithData` + `__CFXPCCreateXPCObjectFromCFObject` abbilden (typisch Dictionary/Array/String/Number/Bool/Null → XPC dictionary/array/string/int/bool/null).

### `echo-file` (Pfad)

Fest gebautes Dictionary (`xpc_dictionary_create(NULL,NULL,0)`):

| Key | Typ | Wert |
|-----|-----|------|
| `file` | `xpc_file_transfer` | `xpc_file_transfer_create_with_path(argv[2])` |
| `DisableFileReflection` | bool | `true` (`xpc_dictionary_set_bool(..., 1)`) |

**Fundstelle:** `0x100002d50`–`0x100002d6c` in `otool_echo_file_handler.txt`.

---

## 6. Reply-, Fehler- und Shutdown-Verhalten

### Event-Handler (`symbol608` @ `0x100006634`)

| Ereignis | Aktion |
|----------|--------|
| Eingehende Nachricht (nicht Error) | `xpc_copy_clean_description` → stderr `Reply: %s\n` |
| Eingehende XPC-Error | `errx(70, "Connection got error: %s", desc)` |
| Disconnect (symbol610) | `puts(clean_description)` oder `Connection disconnected\n` + `exit(1)` |

### `echo` stdin-Ende

```
xpc_remote_connection_send_barrier(conn)
xpc_remote_connection_cancel(conn)
stderr: "Connection cancelled, waiting for invalid error...\n"
→ objc_release(device, service, queue, connection); return 0
```

@ `0x100001e18`–`0x100001e70`.

### `echo-file` nach Send

`xpc_remote_connection_send_message` → `dispatch_main` (Prozess bleibt für Replies) @ `0x100002da4`.

### Weitere Fehlerstrings (Auswahl)

| String | Exit |
|--------|------|
| `Device not in state CONNECTED` | 69 (`errx`) |
| `Service %s not found.` | 69 |
| `Unable to create file transfer object` | 66 (`err`) |
| `File Transfer Complete!` / `File Transfer Failed` | 0 / 70 (echo-file Handler) |

### Timeout

Im echo/echo-file-Pfad **kein** Timeout-String und kein `dispatch_after`/`strtoull`-Timeout wie bei `browse -t`. Blockiert auf stdin (`fgetln`) bzw. `dispatch_main`.

---

## 7. Leerer Dictionary / Connect-only

| Frage | Belegtes Ergebnis |
|-------|-------------------|
| Leerer XPC-Dictionary senden? | `echo` mit stdin-Zeile `{}` (Länge 2) passiert Längencheck und JSON-Parse-Pfad — **kein Live-Test**; technisch der einzige ≤2-Zeichen-JSON-Objektliteral in der Schleife |
| Connect ohne Send? | **Ja:** leeres stdin oder Zeile mit `len < 2` → `send_barrier` + `cancel` ohne `send_message` im Loop @ `0x100001d30`→`0x100001e18` |
| Option dafür? | **Nein** dokumentierte Flag; Verhalten entsteht durch EOF/kurze stdin-Zeile |
| `echo` sendet immer? | **Nein** — Send nur bei erfolgreichem JSON→XPC; sonst Barrier+Cancel |

---

## 8. Kleinste syntaktisch gültige Nachricht (nicht ausgeführt)

Für `echo` auf stdin, aus Disassembly abgeleitet:

```json
{}
```

- Länge 2 → erfüllt `len >= 2`
- JSON-Fragment (options `0x4`)
- Erwarteter XPC-Typ nach Konvertierung: leeres Dictionary

Für `echo-file` ist die kleinste Nachricht das automatisch gebaute 2-Key-Dictionary (`file` + `DisableFileReflection`); der Dateipfad muss für `xpc_file_transfer_create_with_path` gültig sein.

---

## 9. Pseudocode (nicht ausführen)

```text
# echo
parse_getopt("v:d:")
device = opt_d ? resolve_device(selector, "com.apple.internal.xpc.remote.echo")
             : fallback_unique(coproc|external|loopback)
assert device.state == CONNECTED
service = remote_device_copy_service(device, "com.apple.internal.xpc.remote.echo")
conn = xpc_remote_connection_create_with_remote_service(service, queue, 0)
xpc_remote_connection_set_event_handler(reply_printer)
if (opt_v) xpc_remote_connection_set_local_service_version(conn, opt_v)
xpc_remote_connection_activate(conn)

while (line = fgetln(stdin)) {
    if (len(line) < 2) break
    obj = NSJSONSerialization(line, options=NSJSONReadingFragmentsAllowed)
    if (!obj) { log("Rejecting invalid input message"); continue }
    xpc = CFXPCCreateXPCObjectFromCFObject(obj)
    if (!xpc) { log("Unable to render as XPC message"); continue }
    xpc_remote_connection_send_message(conn, xpc)
}
xpc_remote_connection_send_barrier(conn)
xpc_remote_connection_cancel(conn)
# release

# echo-file
assert argc == 3
device = resolve_device(argv[1], "com.apple.internal.xpc.remote.echo")
service = remote_device_copy_service(device, "com.apple.internal.xpc.remote.echo")
conn = xpc_remote_connection_create_with_remote_service(service, queue, 0)
msg = { "file": xpc_file_transfer_create_with_path(argv[2]),
        "DisableFileReflection": true }
xpc_remote_connection_send_message(conn, msg)
dispatch_main()  # wait for replies
```

---

## 10. Export-Inhalt

Logs und Disassembly-Auszüge unter `logs/raw/20260710_145705_*`; kein Live-Log, keine Binaries, keine Payload-Ausführung.
