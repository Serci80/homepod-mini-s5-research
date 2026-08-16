# notification_proxy.shim.remote — lokale Analyse + einmaliger Connect-Test

**Datum:** 2026-07-10  
**Zeitstempel:** `20260710_150651`  
**Zielservice:** `com.apple.mobile.insecure_notification_proxy.shim.remote`  
**Gerät:** `ncm-1` (ncm-device, connected)

---

## Phase 1 — Lokale Rekonstruktion

### netcat vs. trampoline: Socket-API

| Befehl | Service-Lookup | Transport-API | Fundstelle |
|--------|----------------|---------------|------------|
| **netcat** | `remote_device_copy_service` (`0x1000059b0`) | **`remote_service_create_connected_socket`** (`0x1000067b4` → stub `0x10001d66c`) | `lldb_netcat_trampoline.txt` @ `0x1000030fc` |
| **trampoline** | `remote_device_copy_service` (gleicher Pfad) | **`remote_service_listen`** (`0x100003d54` → stub `0x10001d68c`) | `otool_trampoline_fd_pass.txt` |

**Fazit (belegt):** netcat und trampoline nutzen **nicht** dieselbe API. netcat öffnet einen Connected Socket; trampoline registriert einen Listen-Callback und übergibt eingehende FDs per `posix_spawn`/`dup2` an ein Kind.

### trampoline: FD-Weitergabe

Ablauf (`symbol617` @ `0x100006ca4`, aus Listen-Callback):

1. `fcntl(fd, F_GETFL/F_SETFL)` — Non-blocking
2. `posix_spawn_file_actions_init`
3. Wenn `-2 <fd>` gesetzt (`w2 != -1`): `posix_spawn_file_actions_adddup2(conn_fd, fd)` — Ziel-fd aus `-2`
4. `posix_spawn_file_actions_adddup2(conn_fd, 0)` — stdin
5. `posix_spawn_file_actions_adddup2(conn_fd, 1)` — stdout
6. `posix_spawn` des Kindbefehls (`symbol614` @ `0x1000069c8`, Pfad über `NSGetExecutablePath` → eingebettetes **`rsdtrampoline`**)

`-2 fd` (getopt-String `"2:"` @ `0x100003bd0`, Option `2` = `0x32`):

- `atoi(optarg)` → gespeichert in Block-Feld `[x20+0x48]`
- Im Spawn-Callback: wenn ≠ `-1`, `adddup2(verbindungs-fd, <fd>)` zusätzlich zu stdin/stdout

**rsdtrampoline:** String in `remotectl` @ `0x100003ab4`, `0x100006ecc`; kein separates Binary unter `/usr/local/bin` oder `/usr/libexec` auf diesem System gefunden — wird als eingebetteter/relativer Spawn-Pfad aus `remotectl` gestartet.

### relay (nicht trampoline): anderer Pfad

`relay` (`symbol563` @ `0x10000321c`) nutzt ebenfalls `create_connected_socket` @ `0x100003454`, dann lokales `socket`/`bind`/`listen` und `socat`-ähnliches Relay via `remotectl relay-child` — separater Codepfad.

### Shim-Service in Framework-Strings

| Quelle | Treffer |
|--------|---------|
| **MobileDevice** | `ObserveNotification`, `PostNotification`, `com.apple.mobile.insecure_notification_proxy`, `%@.shim.remote`, `.shim.remote`, `Proxy shutdown complete..` |
| **remotectl** | `rsdtrampoline`, `%@.shim.remote`, `.shim.remote`, `ObserveNotification`, `PostNotification` (in `shim_strings_system.txt`) |
| **RemoteServiceDiscovery** | keine Treffer für `shim` / `notification_proxy` |
| **CoreDevice** | keine Treffer |

### Klassisches notification_proxy-Protokoll?

In **MobileDevice** sind die Strings `ObserveNotification`, `PostNotification` und `com.apple.mobile.insecure_notification_proxy` vorhanden — dieselben Begriffe wie beim klassischen Lockdown-`notification_proxy`. Der Shim-Name folgt dem Muster `%@.shim.remote` (Basisdienst + `.shim.remote`). **Ob** der Shim-Transport byte-identisch zum USB-lockdown-Protokoll ist, ist aus Strings allein **nicht** belegt; die Namens-/API-Nähe zu `notification_proxy` ist belegt.

---

## Phase 2 — Einmaliger Live-Test (remotectl netcat)

### Exakter Befehl

```bash
/usr/libexec/remotectl netcat ncm-1 com.apple.mobile.insecure_notification_proxy.shim.remote </dev/null
```

Ausführung: Python-Wrapper, `communicate(timeout=3.0)`, stdin=`/dev/null`, **ein Lauf**, kein Retry.

### Ergebnis

| Feld | Wert |
|------|------|
| Service in RSD-Inventar sichtbar | **ja** (`get-property … UsesRemoteXPC` → `false`, exit 0) |
| UsesRemoteXPC | **false** |
| Transport geöffnet | **nein** |
| Exit-Code | **69** (`0x45`, `errx` „Unable to connect“ nach `create_connected_socket == -1`) |
| errno in stderr | **nicht ausgegeben** (remotectl druckt hier kein errno) |
| Dauer | ~0,004 s |
| Server sendet zuerst | **nein** (0 stdout-Bytes) |
| Empfangene Bytes | **0** |
| Framing/Magic erkannt | **nein** (keine Daten) |
| Sauberes Schließen | Verbindung nicht etabliert; Prozess endete mit exit 69 |

stderr:

```
remotectl: Unable to connect to ncm-1/com.apple.mobile.insecure_notification_proxy.shim.remote
```

**Abgrenzung Fehlerpfad:** Exit **65** (`0x41`) = „Unable to find service“; Exit **69** = Service gefunden, `create_connected_socket` fehlgeschlagen (`0x100003200`).

### trampoline (nicht live ausgeführt)

Da netcat scheiterte: trampoline **nicht** getestet.

Technisch (Disassembly): trampoline nutzt **`remote_service_listen`**, nicht `create_connected_socket`. Ob listen bei UsesRemoteXPC=false erfolgreich wäre, ist **nicht** belegt — nur dass der Codepfad ein anderer API-Einstieg ist.

---

## Pseudocode (nur Referenz, nicht ausgeführt)

```text
# netcat
service = remote_device_copy_service(device, "…shim.remote")
fd = remote_service_create_connected_socket(service)  # scheiterte: -1 → exit 69
relay_stdin_stdout(fd)

# trampoline (alternativer Pfad)
remote_service_listen(service, callback) {
  on_incoming_fd(fd):
    posix_spawn(..., dup2(fd,0), dup2(fd,1), [dup2(fd, opt_-2_fd)])
}
```

---

## Export

Logs unter `logs/raw/20260710_150651_*` und `logs/redacted/20260710_150651_shim_live_combined.txt`. Keine Binaries, keine Payloads, keine Gerätekennungen im Export.
