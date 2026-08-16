# Semantik: `remote_service_listen`, `remotectl trampoline`, `*.shim.remote`

**Projekt:** LunaPod_Export  
**Datum:** 2026-07-10  
**Methode:** ausschließlich lokale Static Analysis (lldb/otool/strings auf Host-Binaries)  
**Kein Live-Test, keine Geräteverbindung, keine Payloads**

---

## Quellenübersicht

| Binary / Framework | Pfad | Rolle |
|--------------------|------|-------|
| remotectl | `/usr/libexec/remotectl` | CLI `trampoline`, `netcat` |
| RemoteServiceDiscovery | via remotectl gelinkt | `remote_service_listen`, `remote_device_copy_service` |
| remoted | `/usr/libexec/remoted` | Listener-Broker-Strings |
| MobileDevice | `…/MobileDevice.framework/…/MobileDevice` | Shim-Namensbildung, Observe/Post |

Roh-Disassembly-Logs: `logs/raw/20260710_151600_*`, `logs/raw/20260710_150651_*`

---

## 1. `remote_service_listen`

### 1.1 Signatur (belegt)

```c
void remote_service_listen(id service, dispatch_queue_t queue,
    void (^callback)(OS_remote_device *device, int fd));
```

- Block-Deskriptor: `v20@?0@"OS_remote_device"8i16` @ `remote_service_listen` `0x19c405b18`
- Wrapper ruft `remote_service_listen_with_device(service, queue, wrapped_block)` @ `0x19c405b38`
- Rückgabewert: `void` (ret @ `0x19c405b5c`)

### 1.2 `remote_service_listen_with_device` (belegt)

| Schritt | Adresse | Beleg |
|---------|---------|-------|
| `objc_retain` service + queue + callback | `0x19c3fe654`–`0x19c3fe670` | Parameter-Halten |
| `strdup(service)` | `0x19c3fe684`–`0x19c3fe688` | Service-Identifikator als C-String |
| `dispatch_async` auf interne Queue | `0x19c3fe6f8`–`0x19c3fe700` | Asynchrone Registrierung |
| Block `block_invoke_3` | `0x19c3fe6c4` → `0x19c40573c` | remoted-Event-Stream |

Interne Service-Suche `_listening_service_find` @ `0x19c3fe7e4`: **`strcmp`** auf Feld `[entry+0x8]` — Service-Name als C-String.

### 1.3 Callback-Auslösung (belegt)

**Wann:** Nach XPC-Event auf Stream `com.apple.remoted.service` (`xpc_copy_event` @ `0x19c405780`), wenn pending Event per `strcmp` zum registrierten Service-Namen passt (`0x19c405914`–`0x19c40591c`).

**Handler `block_invoke.280` @ `0x19c405a04`:**

| XPC-Key | Aktion |
|---------|--------|
| `"device"` | `remote_device_create_from_client_description` @ `0x19c405a50` |
| `"fd"` | `xpc_dictionary_dup_fd` @ `0x19c405a70` |
| — | `_remote_service_accept(callback, device, fd)` @ `0x19c405a80` |

**Nutzer-Callback-Signatur:** `(OS_remote_device *device, int fd)` — FD ist dup'd Socket aus remoted-Event.

### 1.4 Gegenseite / Verbindungsrichtung (belegt aus remoted-Strings)

| String in remoted | Bedeutung (nur soweit String es sagt) |
|-------------------|----------------------------------------|
| `Trying to listen for new service "%s"` | remoted richtet Listener für Service-Namen ein |
| `Listening for "%s" on port %s.` | Port-Listener aktiv |
| `Accepting device connection (client="%{public}s")` | Eingehende Verbindung von Client-Identität |
| `CONNECT_TO_LISTENER for port %{public}u failed` | Verbindungsaufbau zum Listener-Port |
| `Accepting service connection for "%{public}s"` | Service-spezifische Annahme |

**Belegte Richtung:** Host-Seite (RSD/remotectl) **registriert** Listener bei remoted; Callback liefert FD nach remoted-Event mit `"device"` + `"fd"`. remoted-Log `Accepting device connection` bezeichnet die **eingehende** Verbindung als „device connection“.

**Nicht belegt:** Welcher Prozess auf dem Remote-Gerät den `CONNECT_TO_LISTENER`-Schritt auslöst und unter welcher Bedingung.

### 1.5 Abgrenzung zu `remote_service_create_connected_socket`

| API | Richtung (aus Codepfad) |
|-----|-------------------------|
| `create_connected_socket` (netcat) | Host initiiert Verbindung zum Geräte-Service |
| `remote_service_listen` (trampoline) | Host registriert Listener; FD kommt per Callback nach remoted-Event |

---

## 2. `remotectl trampoline`

### 2.1 CLI-Syntax (belegt)

```
usage: remotectl trampoline [-2 fd] service_name command args ...
        [ -- [-2 fd] service_name command args ... ]
```

- String @ remotectl `0x10001e…` / `logs/raw/20260710_150651_remotectl_trampoline_strings.txt`
- **Kein** Geräte-Argument (anders als `netcat (type|name|uuid|trait) service`)

### 2.2 Dispatch (belegt)

| Schritt | Adresse |
|---------|---------|
| `strcmp(argv[cmd], "trampoline")` | `0x100002028`–`0x100002038` |
| Direktsprung Handler | `0x100002854` → `bl 0x100003a68` |
| **Kein** `remote_device_heartbeat` auf diesem Pfad | Heartbeat nur @ `0x10000284c` (Subcommand `heartbeat`) |

### 2.3 Handler `symbol567` @ `0x100003a68` — zwei Modi

**Modus A — Parent/Warteprozess** (`argc < 1` oder `optind < 1` @ `0x100003b24`–`0x100003b28`):

- `dispatch_source_create` (SIGCHLD) @ `0x100003b44`
- Event-Handler-Block @ `symbol620`
- `dispatch_main` @ `0x100003bbc` — **blockiert**, kein Return

**Modus B — Segment-Parser** (`argc >= 1` && `optind >= 1`):

1. `getopt("2:")` @ `0x100003bd0` — Option `-2 fd` → `atoi(optarg)` → Register `x27` / Block-Feld `[+0x48]`
2. Segment-Grenze `--` @ `0x100003c48`–`0x100003c78` (setzt globales Flag @ `optind`)
3. Erstes Positional = `service_name` → `x28` @ `0x100003c88`
4. Rest = `command args…` → `cmd_argv_copy` @ `0x100003cb0`–`0x100003cd8`
5. `remote_service_listen(x28, main_queue, callback_block)` @ `0x100003d4c`–`0x100003d54`
6. Log: `Trampoline started for "%{public}s" -> %{public}s` @ `0x100003db4`
7. Weitere Segmente: Schleife @ `0x100003dd8`–`0x100003bf0`
8. Am Ende: Sprung zu Modus A (`0x100003dd8` → `0x100003b2c`)

### 2.4 Bedeutung der Argumente

| Argument | Belegte Semantik |
|----------|------------------|
| `service_name` | Erstes Positional nach Optionen; direkt `x0` an `remote_service_listen` |
| `command args…` | Ab zweitem Positional; in Spawn-Callback als `argv` des Kindprozesses |
| `-2 fd` | Zusätzliches `dup2(conn_fd, fd)` vor stdin/stdout-Dup @ `0x100006d0c`–`0x100006d20` |
| `--` | Trennt mehrere `(service, command…)`-Segmente |

**Abweichung zu netcat:** netcat ruft `remote_device_copy_service` @ `0x1000059e0` vor `create_connected_socket` auf. Im trampoline-Handler **kein** `remote_device_copy_service`-Aufruf sichtbar (Disassembly `0x100003a68`–`0x100003e6c`).

### 2.5 Listen-Callback `symbol617` @ `0x100006ca4`

1. `fcntl(conn_fd, F_GETFL/F_SETFL)` — non-blocking @ `0x100006cd8`–`0x100006cf4`
2. `posix_spawn_file_actions_adddup2(conn_fd, -2_fd)` wenn `-2_fd ≠ -1`
3. `adddup2(conn_fd, 0)` und `adddup2(conn_fd, 1)`
4. `posix_spawn` via `symbol614` @ `0x100006e00`–`0x100006e0c`

### 2.6 Spawn-Pfad `symbol614` @ `0x1000069c8` (belegt)

| Element | Wert |
|---------|------|
| Executable | `NSGetExecutablePath` → **dieselbe remotectl-Binary** @ `0x100006a18` |
| argv | `command args…` (Kopie ab Segment-Positional 2) |
| stderr | `/dev/null` dup2 wenn geöffnet @ `0x100006a58`–`0x100006aac` |
| Flags | `POSIX_SPAWN_SETPGROUP (0x2)`, `0x4000`, `responsibility_spawnattrs_setdisclaim` |

**Kein** separates `rsdtrampoline`-Binary auf dem analysierten System gefunden.

### 2.7 Rolle von `rsdtrampoline` (belegt)

| Vorkommen | Bedeutung |
|-----------|-----------|
| `os_log_create("com.apple.RemoteServiceDiscovery", "rsdtrampoline")` @ `0x100003aac`–`0x100003ab4` | **Log-Subsystem-Name**, kein Executablename |
| String `rsdtrampoline` in remotectl | Nur als Subsystem-Label |
| **Nicht** als CLI-Subcommand | Subcommand heißt `trampoline` |
| **Nicht** argv[0] des Spawn | argv[0] = erstes `command`-Argument |

### 2.8 Lebenszyklus / Abbruch (belegt)

- Parent endet normalerweise **nicht**: `dispatch_main` @ `0x100003bbc`
- Pro eingehender Verbindung: `posix_spawn` eines Kindes; Parent läuft weiter
- Fehler bei Segment-Parse: `errx` / Assertion `cmd_argv_copy != NULL` @ `0x100003e40`
- **Nicht belegt:** explizites Cancel von `remote_service_listen`; kein `SIGINT`-Handler in analysiertem Pfad gefunden

---

## 3. Muster `*.shim.remote`

### 3.1 Framework-Inventar (belegt)

| Framework | `.shim.remote` / `%@.shim.remote` |
|-----------|-----------------------------------|
| **MobileDevice** | **ja** |
| remotectl | **nein** (`logs/raw/20260710_151600_shim_remote_all_frameworks.txt`) |
| remoted | **nein** |
| RemoteServiceDiscovery | **nein** |

### 3.2 Namenszusammensetzung in `AMDeviceSecureStartService` (belegt)

Pfad wenn `_AMDeviceIsBackedByRSD` @ `0x11939c` und Options-Boolean **false** (`CFBooleanGetValue` @ `0x1195e8`, `cbnz` verfehlt @ `0x1195f0`):

1. `CFStringHasSuffix(service, ".shim.remote")` @ `0x1195f8` — Warnung wenn schon Suffix
2. `CFStringCreateWithFormat(NULL, NULL, "%@.shim.remote", service)` — Format @ `0x3d676c` @ `0x119658`
3. `MDRemoteServiceDeviceProviderCopyRemoteDevice` @ `0x11967c`
4. `objc_msgSend` `synchronousRemoteObjectProxyWithErrorHandler:` → Remote-`startService`

Options-Key für Suffix-Unterdrückung: **`SkipAppendServiceName`** (String @ `0x3d52d9`, Lookup @ `0x1193cc`).

### 3.3 Sichtbare Shim-Services (Inventar, nicht Live dieser Session)

Aus `remotectl dumpstate` / Projekt-Inventar:

- `com.apple.mobile.insecure_notification_proxy.shim.remote` (`UsesRemoteXPC=false`)
- `com.apple.mobile.notification_proxy.remote`
- `com.apple.mobile.insecure_notification_proxy.remote` (`UsesRemoteXPC=true`)

### 3.4 Vorheriger Aufruf

| Pfad | Beleg |
|------|-------|
| Shim-Name | `AMDeviceSecureStartService` mit RSD-Device, **nicht** klassisches USB-`AMDeviceStartService` allein |
| FD-Rückgabe | `__MDRemoteServiceStartService_block_invoke_2` @ `0x1253ec`: `fileDescriptor` → `dup` → `*[out_fd]` |
| Klassisch USB | Separater Lockdown-Pfad über `lockconn_send_message` @ `0x119528` wenn **nicht** RSD-backed |

### 3.5 Client-/Server-/Reverse-Richtung

| Beobachtung | Interpretation (nur belegt) |
|-------------|---------------------------|
| Suffix `.shim.remote` wird am **Host** an Service-Namen angehängt | Host-seitige Benennung für RSD-Service-Proxy |
| `remote_service_listen` + remoted `Accepting device connection` | Listener auf Host; Verbindung kommt als „device connection“ an |
| `create_connected_socket` (netcat) scheitert für shim (Exit 69, früherer Live-Lauf) | Outbound-Connect-Pfad passt nicht zum Shim-Listener-Modell |

**Nicht belegt:** Ob der Shim einen eigenen Protokoll-Stack hat oder Lockdown-`ObserveNotification`-Frames über den Listener-Tunnel trägt.

---

## 4. Beziehung notification_proxy ↔ Shim ↔ Observe/Post ↔ listen

| Knoten | notification_proxy | `.shim.remote` | ObserveNotification | PostNotification | remote_service_listen |
|--------|-------------------|----------------|---------------------|------------------|----------------------|
| MobileDevice-Strings | `com.apple.mobile.insecure_notification_proxy` | `%@.shim.remote` | ja @ `0x3e213c` | ja @ `0x3e212b` | **nein** |
| remotectl | — | **nein** | **nein** | **nein** | ja (trampoline) |
| Direkte Code-Verknüpfung MD→listen | — | — | — | — | **nicht gefunden** |

**Klassischer Pfad:** `AMDObserveNotification` → `_CreateTemporaryServConn` → `AMDSecureObserveNotification` — Lockdown-plist mit `Command`/`Name` Keys.

**Remote-Pfad:** `AMDRemoteObserveNotification` @ `0x15bbc8` — XPC-Dict `Command=ObserveNotification`, `Name=<notification>` → `xpc_remote_connection_send_message` @ `0x15bc3c`. **Kein** `remote_service_listen` in MobileDevice-Exports.

**Schluss (belegt):** `ObserveNotification`/`PostNotification` leben in MobileDevice; `remote_service_listen` lebt in RSD/remotectl. Eine direkte Funktionskante zwischen `notification_proxy.shim.remote` und `AMDRemoteObserveNotification` ist in der Static Analysis **nicht** nachgewiesen.

---

## 5. Ablaufdiagramme

### A) Klassischer `notification_proxy` (USB/Lockdown, belegt)

```mermaid
sequenceDiagram
    participant App as Host-App / MobileDevice-Client
    participant MD as MobileDevice
    participant LC as lockconn / USB-Mux
    participant Dev as Geraet notification_proxy

    App->>MD: AMDeviceSecureStartService(device, "com.apple.mobile.insecure_notification_proxy", ...)
    MD->>LC: lockconn_send_message(StartService)
    LC->>Dev: Lockdown StartService
    Dev-->>LC: Service-Port / FD
    LC-->>MD: AMDServiceConnection
    App->>MD: AMDObserveNotification(conn, name)
    MD->>MD: AMDSecureObserveNotification
    Note over MD: CFDictionary Command=ObserveNotification, Name=...
    MD->>Dev: Nachricht ueber Service-Socket
    Dev-->>MD: Notification-Events (Protokoll nicht weiter analysiert)
```

### B) Remote-Shim-Pfad (belegte Teilschritte)

```mermaid
sequenceDiagram
    participant App as Host-App (MobileDevice)
    participant MD as MobileDevice
    participant RSD as RemoteServiceDiscovery
    participant Rem as remoted
    participant Dev as Remote-Geraet
    participant RC as remotectl trampoline

    Note over App,MD: Pfad 1 — MobileDevice API
    App->>MD: AMDeviceSecureStartService(..., option SkipAppendServiceName=false)
    MD->>MD: CFStringCreateWithFormat("%@.shim.remote")
  MD->>MD: MDRemoteServiceDeviceProviderCopyRemoteDevice
    MD->>MD: Remote-Proxy startService(shim_name)
    MD-->>App: FD via block_invoke_2 (fileDescriptor dup)

    Note over RC,Rem: Pfad 2 — remotectl trampoline (parallel existierend)
    RC->>RSD: remote_service_listen(service_name, queue, callback)
    RSD->>Rem: xpc event stream com.apple.remoted.service
    Rem->>Rem: Trying to listen for new service
    Dev->>Rem: CONNECT_TO_LISTENER (Richtung aus remoted-String)
    Rem-->>RSD: XPC event device + fd
    RSD->>RC: callback(device, fd)
    RC->>RC: posix_spawn(remotectl, command argv, dup2 fd to stdin/stdout)

    Note over App,RC: Keine direkte Kante MD ObserveNotification zu remote_service_listen belegt
```

---

## 6. Pseudocode

### 6.1 `remote_service_listen`

```c
void remote_service_listen(id service, dispatch_queue_t queue,
                         void (^user_cb)(OS_remote_device *, int)) {
    void (^wrapped)(OS_remote_device *, int) = ^(OS_remote_device *d, int fd) {
        user_cb(d, fd);
    };
  remote_service_listen_with_device(service, queue, wrapped);
}

void remote_service_listen_with_device(id service, dispatch_queue_t q, void (^cb)(...)) {
    char *name = strdup(service);  // 0x19c3fe688
    dispatch_async(listener_queue, ^{
        // block_invoke_3 @ 0x19c40573c
        xpc_object_t ev = xpc_copy_event("com.apple.remoted.service");
        register_listener(name, cb, ev);  // _listening_services
    });
}

// Bei remoted-Event (block_invoke.280 @ 0x19c405a04):
void on_remoted_event(xpc_object_t msg, void (^cb)(OS_remote_device *, int)) {
    xpc_object_t dev_desc = xpc_dictionary_get_value(msg, "device");
    OS_remote_device *dev = remote_device_create_from_client_description(dev_desc);
    int fd = xpc_dictionary_dup_fd(msg, "fd");
    _remote_service_accept(cb, dev, fd);  // optional TLS accept
}
```

### 6.2 `remotectl trampoline`

```c
int trampoline_main(int argc, char **argv) {
    os_log_t log = os_log_create("com.apple.RemoteServiceDiscovery", "rsdtrampoline");

    if (argc < 1 || optind < 1) {
        // Parent: wait for children
        dispatch_source_t sigchld = dispatch_source_create(SIGCHLD, ...);
        dispatch_source_set_event_handler(sigchld, ^{ /* reap */ });
        dispatch_activate(sigchld);
        dispatch_main();  // never returns
    }

    int dup_target_fd = -1;
    int opt;
    while ((opt = getopt(argc, argv, "2:")) != -1) {
        if (opt == '2') dup_target_fd = atoi(optarg);
    }

    for each segment separated by "--" {
        char *service_name = argv[optind++];
        char **cmd_argv = copy_argv(argv + optind, ...);

        void (^on_conn)(OS_remote_device *, int) = ^(OS_remote_device *dev, int fd) {
            fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) & ~O_NONBLOCK);
            posix_spawn_file_actions_t fa;
            if (dup_target_fd != -1)
                posix_spawn_file_actions_adddup2(&fa, fd, dup_target_fd);
            posix_spawn_file_actions_adddup2(&fa, fd, 0);
            posix_spawn_file_actions_adddup2(&fa, fd, 1);
            char exe[PATH_MAX];
            _NSGetExecutablePath(exe, ...);
            posix_spawn(..., exe, cmd_argv, ...);  // same remotectl binary path
        };

        remote_service_listen(service_name, dispatch_get_main_queue(), on_conn);
        os_log(log, "Trampoline started for %s -> %s", service_name, cmd_argv[0]);
    }
    goto parent_wait_mode;
}
```

### 6.3 Shim-Namensbildung (`AMDeviceSecureStartService`, RSD-Pfad)

```c
int AMDeviceSecureStartService(AMDeviceRef dev, CFStringRef service, CFDictionaryRef opts, ...) {
    if (!_AMDeviceIsBackedByRSD(dev))
        goto classic_lockdown_path;

    CFBooleanRef skip = CFDictionaryGetValue(opts, CFSTR("SkipAppendServiceName"));
    if (!skip || !CFBooleanGetValue(skip)) {
        if (CFStringHasSuffix(service, ".shim.remote"))
            os_log(warn, "Appending .shim.remote to a service name that already has this suffix.");
        service = CFStringCreateWithFormat(..., CFSTR("%@.shim.remote"), service);
    }
    MDRemoteServiceDeviceRef rsdev = MDRemoteServiceDeviceProviderCopyRemoteDevice(dev->provider);
    proxy = [rsdev proxy startService:service completion:^(NSError *e, NSObject *reply) {
        int fd = dup([reply fileDescriptor]);
        *out_fd = fd;
    }];
}
```

---

## 7. Antworten (nur mit Evidenzgrad)

| Frage | Antwort |
|-------|---------|
| **Ist trampoline ein Listener für vom Gerät initiierte Verbindungen?** | **Teilweise belegt:** trampoline ruft `remote_service_listen` auf; remoted loggt `Accepting device connection`; Callback erhält FD aus remoted-Event. Das spricht für Listener-Modell mit eingehender Geräte-Verbindung. |
| **Muss vorher ein anderer Dienst/Befehl den Rückkanal auslösen?** | **Nicht belegt** welcher konkrete Trigger auf dem Gerät `CONNECT_TO_LISTENER` ausführt. **Belegt:** remoted muss Listener kennen (`Trying to listen for new service`). MobileDevice `startService` auf `.shim.remote`-Namen ist ein **plausibler** Host-seitiger Korrelat, aber keine direkte Kante zu `remote_service_listen` nachgewiesen. |
| **Würde bloßes trampoline-Warten wahrscheinlich still bleiben?** | **Nicht live verifiziert.** **Strukturell belegt:** Callback wird nur bei remoted-Event aufgerufen; Parent blockiert in `dispatch_main` ohne Event-Handler-Output. Ohne eingehende Verbindung kein Spawn, kein Log außer `Trampoline started for…`. |
| **Gibt es einen vorhandenen Apple-Client für genau diesen Shim?** | **Teilweise belegt:** MobileDevice `AMDeviceSecureStartService` + `.shim.remote`-Suffix; Notification-APIs `AMDRemoteObserveNotification` / `AMDSecureObserveNotification`. **Nicht belegt:** dedizierter Apple-CLI in remotectl für `notification_proxy.shim.remote`. devicectl enthält keine `shim.remote`-Strings. |

### Live-Befehl

**Kein Live-Befehl formuliert** — der Geräte-seitige Trigger für `CONNECT_TO_LISTENER` ist in dieser Static Analysis nicht belegt.

---

## 8. Evidence-Dateien (im ZIP)

| Datei | Inhalt |
|-------|--------|
| `evidence/01_remote_service_listen.txt` | Disassembly `remote_service_listen` + `block_invoke.280` |
| `evidence/02_remotectl_trampoline.txt` | Handler, Spawn, Usage |
| `evidence/03_remoted_strings.txt` | Listener-/Connect-Strings |
| `evidence/04_mobiledevice_shim_naming.txt` | `AMDeviceSecureStartService` Shim-Pfad |
| `evidence/05_mobiledevice_notification_api.txt` | Observe/Post, Remote vs Lockdown |
| `evidence/06_framework_shim_inventory.txt` | Framework-String-Suche |

---

## 9. Offene Punkte (explizit nicht als Fakten)

1. Ob `service_name` in trampoline als roher C-String oder als `OS_remote_service`-Objekt funktioniert — `objc_retain` @ `0x19c405ad0` vs. `strdup`/`strcmp` im selben Modul widersprechen sich ohne Header-Dokumentation.
2. Geräte-seitiger Auslöser für `CONNECT_TO_LISTENER` zum Shim-Service.
3. Byte-Level-Protokoll auf dem Shim-Socket vs. klassisches `notification_proxy`.
