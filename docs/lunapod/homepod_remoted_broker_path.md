# remoted Broker-Pfad — lokale Rekonstruktion

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Zeitstempel:** `20260710_145206`  
**Scope:** nur lokale Analyse von `remotectl`, `remoted`, RSD/RemoteXPC, launchd; **keine** Live-Anfrage an remoted; **kein** HomePod-Zugriff; **kein** Codesign/Entitlement-Kopieren

---

## 1. Antwort: Direkt-Framework oder IPC?

**Beides, geschichtet:**

| Schicht | Beleg |
|---------|--------|
| `remotectl` ruft **RSD-Framework-APIs** auf | `otool -L` → RemoteServiceDiscovery; `nm -u` → `remote_device_*` / `remote_service_*` |
| `remotectl` spricht **nicht selbst** Mach/XPC zu remoted | `nm -u`: **kein** `xpc_connection_create_mach_service` |
| RSD öffnet **IPC zu remoted** | `remoted_conn` → `xpc_connection_create_mach_service("com.apple.remoted", …, 2)` |
| Flag `2` | `XPC_CONNECTION_MACH_SERVICE_PRIVILEGED` (SDK `xpc/connection.h`) |

`remotectl` ist also ein RSD-Client; der Broker ist `remoted` hinter dem Mach-Service `com.apple.remoted`.

---

## 2. launchd / Mach-Services

Aus `/System/Library/LaunchDaemons/com.apple.remoted.plist`:

| Feld | Wert |
|------|------|
| Label | `com.apple.remoted` |
| Program | `/usr/libexec/remoted` |
| MachServices | `com.apple.remoted`, `com.apple.remoted.compute-platform`, `com.apple.remoted.control`, `com.apple.remoted.coredevice`, `com.apple.remoted.virtualization`, `com.apple.remoted.watchdog` |
| PublishesEvents | u. a. `com.apple.remoted.service`, `com.apple.remoteservicediscovery.events` |

Weitere remoted-interne Service-Namen (Strings): `com.apple.remoted.identity`, `com.apple.remoted.timesync`, `com.apple.xpc.remoted`.

---

## 3. Belegter Ablauf (Geräte-/Service-Lookup)

```text
remotectl
  → RemoteServiceDiscovery API
       z.B. remote_device_copy_device_matching / copy_unique_of_type
            / copy_device_with_name / copy_service / copy_service_names
  → RSD intern:
       A) remoted_conn:
            xpc_connection_create_mach_service("com.apple.remoted",
                queue, XPC_CONNECTION_MACH_SERVICE_PRIVILEGED)
            activate
            send_message_with_reply_sync({cmd: "get_device"|"get_unique_device", …})
       B) nach vorhandenem OS_remote_device:
            device.connection  (objc connection)
            send_message_with_reply_sync({cmd: "get_service"|"list_services"|…})
  → remoted
       wertet cmd aus; bei get_service: device_get_service + Entitlement-Check
  → Antwort-Dictionary (result / service / …)
  → RSD baut OS_remote_device / OS_remote_service
  → zurück an remotectl
```

**get_service-Privileg (remoted-Strings):**  
`device_get_service: Client lacks privilege to find service with name …`  
Entitlement-Check via `xpc_copy_entitlement_for_token` auf  
`com.apple.private.RemoteServiceDiscovery.device-admin` (otool-Callsites in remoted).  
Das erklärt den Unterschied: `remotectl` (mit device-admin) vs. eigener Prozess (ohne) bei gleichem `remote_device_copy_service`.

---

## 4. Belegte Request-Namen und XPC-Keys

### cmd-Werte mit RSD-Client-Callsite

| cmd | API / Pfad |
|-----|------------|
| `get_device` | `remote_device_copy_device_matching` → `remoted_conn` |
| `get_unique_device` | `remote_device_copy_unique_of_type` → `remoted_conn` |
| `get_service` | `remote_device_copy_service` → `device.connection` |
| `list_services` | `remote_device_copy_service_names` → `device.connection` |
| `check_service` | `remote_device_check_service` → `device.connection` |

### Weitere Request-Namen nur als remoted-Strings

`get_connectable`, `get_heartbeat_stats`, `get_latest_connect_error`, `get_local_device_description`, `get_local_device_identity`, `list_local_device_services`, `list_local_services`, `authenticate_device`, `disconnect_device`, `connect_loopback`, `connect_network_peer`, `create_local_device_identity`, `heartbeat`, `timesync`, `reset`, `set_alias`, `browse`, `listen*` …

### XPC-Keys (Client-Disassembly / remotectl)

`cmd`, `name`, `result`, `service`, `device_type`, `DeviceName`, `DeviceUUID`, `DeviceType`, `AvailableService`, `properties`, `endpoint`

**Keine dieser Anfragen wurde in diesem Auftrag gesendet.**

---

## 5. remotectl-Unterbefehle (Metadaten / RemoteXPC / Broker)

Aus Usage + Strings (inkl. nicht in der Kurz-Usage stehende Varianten):

| Befehl | Rolle (belegt) |
|--------|----------------|
| `list` / `show` / `dumpstate` / `get-property` | Metadaten über RSD (Broker), **kein** RemoteXPC-Open |
| `browse` | Geräte-Browse über RSD |
| `echo` / `echo-file` | `xpc_remote_connection_create_with_remote_service` + Nachrichten |
| `netcat` | `create_connected_socket` + stdin/stdout-Relay (kein RemoteXPC-create) |
| `relay` | TCP-Listen + Socket-Relay |
| `trampoline` | Socket öffnen, FD an Kindprozess |
| `heartbeat` / `synctime` / `alias` / `reset` / `identity` | Geräte-Steuerung über RSD |
| Strings zusätzlich | `bonjour`, `compute`, `loopback`, `network`, `setup-ssh`, `ssh-tunnel` |

**Metadaten ohne Remote-Dienst-Open:** `list`, `show`, `dumpstate`, `get-property`, `dump-local-ports`.  
**RemoteXPC-Open:** `echo` / `echo-file` (mit Send).  
**Über remoted statt Roh-Socket zum Gerät:** alle RSD-Lookups; der eigentliche Geräte-Transport danach je nach Befehl (`netcat` Socket vs. `echo` RemoteXPC).

---

## 6. Pseudocode — lokaler Broker-Client (nicht ausgeführt)

Struktur lokal belegt; **nicht** live gegen remoted laufen lassen in diesem Auftrag.

```text
# Nur Pseudocode — keine Ausführung hier

conn = xpc_connection_create_mach_service(
         "com.apple.remoted",
         queue,
         XPC_CONNECTION_MACH_SERVICE_PRIVILEGED)
xpc_connection_set_event_handler(conn, handler)
xpc_connection_activate(conn)

# Geräte auflisten / holen (Äquivalent get_device / get_unique_device)
req = {
  "cmd": "get_device",          # oder get_unique_device + device_type
  # Matching-Keys wie von RSD gesetzt, z.B.:
  "DeviceName": "<DEVICE_NAME>",
  "DeviceType": "ncm-device",
  # optional: "AvailableService": "<service>"
}
reply = xpc_connection_send_message_with_reply_sync(conn, req)
# reply: result, device-Objektfelder — nur lesen

# Genau einen Service-Metadatensatz (Äquivalent list_services / get_service
# über device.connection — Privilege: device-admin)
# OHNE create_connected_socket / create_with_remote_service / send_message an RemoteXPC:
meta_req = { "cmd": "list_services" }   # oder get_service + name
# meta_req über die device.connection senden (wie RSD)
# aus Antwort: name, properties (z.B. UsesRemoteXPC), version — nur Metadaten

xpc_connection_cancel(conn)
# sauber schließen; keine Remote-Dienst-Session
```

Hinweis: Ohne `com.apple.private.RemoteServiceDiscovery.device-admin` liefert remoted laut eigenen Log-Strings für `get_service` Privilege-Fehler — konsistent mit früheren Client-Läufen (errno=3 / null).

---

## 7. Nicht ausgeführt / nicht belegt

| Thema | Status |
|-------|--------|
| Live-XPC an remoted | **nicht** ausgeführt |
| HomePod RemoteXPC-Nachricht | **nicht** |
| Exakte Reply-Schema-Felder jenseits `result`/`service`/`properties`/`endpoint` | nur teilweise aus Disassembly |
| NSXPCConnection in remotectl | nicht als Import gefunden; Pfad ist C-XPC/Mach |
| bootstrap_look_up | nicht als remotectl-Import; Mach-Lookup über `xpc_connection_create_mach_service` |

---

## 8. Export

`exports/homepod_remoted_broker_path.zip`: dieser Bericht, Suchlogs, Symbol-/String-Fundstellen, Pseudocode; keine Binaries, keine Payloads, keine Gerätekennungen.
