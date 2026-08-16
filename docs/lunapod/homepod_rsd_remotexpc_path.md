# RSD / RemoteXPC-Pfad — lokale Rekonstruktion

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Zeitstempel der Logs:** `20260710_143152`  
**Scope:** nur lokale Framework-/Binary-Analyse; **keine** Live-Verbindung; **kein** Client; **kein** Tunnel-Handshake

---

## 1. Verfügbarkeit der Binaries

| Komponente | Status |
|------------|--------|
| `RemoteServiceDiscovery.framework` | Bundle vorhanden; Mach-O liegt im dyld shared cache (kein separates `…/RemoteServiceDiscovery`-File) |
| `RemoteXPC.framework` | ebenso (shared cache) |
| `RemotePairingDevice.framework` | separates Mach-O vorhanden |
| `CoreDevice.framework` | unter `/Library/Developer/PrivateFrameworks/…` vorhanden |
| `/usr/libexec/remoted` | vorhanden; linkt RSD **202.60.3** + RemoteXPC **3089.60.7** (`otool -L`) |
| `/usr/libexec/remotectl` | vorhanden; linkt dieselben Frameworks (`otool -L`) |

Export-Tabellen gelesen via `dyld_info -exports` gegen die Framework-Pfade (shared cache).

---

## 2. APIs / Symbole nach Aufgabe

### 2.1 RSD-Gerät finden

| Symbol | Quelle |
|--------|--------|
| `_remote_device_start_browsing` | RSD exports |
| `_remote_device_start_browsing_matching` | RSD exports |
| `_remote_device_browse_present` / `_remote_device_browse_present_matching` | RSD exports |
| `_remote_device_browser_cancel` | RSD exports |
| `_remote_device_copy_device_with_name` / `_uuid` / `_matching` | RSD exports |
| `_remote_device_copy_unique_of_type` | RSD exports |
| `_OBJC_CLASS_$_OS_remote_device` / `_OS_remote_device_browser` | RSD exports |

**Importiert von:** `remoted`, `remotectl`, `MobileDevice`, `CoreDevice` (`nm -u`).

### 2.2 Service-Namen auswählen

| Symbol | Quelle |
|--------|--------|
| `_remote_device_copy_service_names` | RSD exports |
| `_remote_device_copy_service` | RSD exports |
| `_remote_device_check_service` | RSD exports |
| `_remote_device_copy_local_services` | RSD exports |
| `_remote_service_get_name` | RSD exports |
| `_remote_service_copy_properties` / `_copy_property` | RSD exports |
| `_remote_service_get_version` | RSD exports |
| `_remote_service_supports_feature` | RSD exports |
| `_OBJC_CLASS_$_OS_remote_service` | RSD exports |
| IVAR `OS_remote_service.name` / `.properties` | RSD exports |

Property-String **`UsesRemoteXPC`**: Treffer im dyld shared cache (`strings …/dyld_shared_cache_arm64e | grep UsesRemoteXPC`).  
String **`RSDCheckin`**: `MobileDevice` (`strings`).

### 2.3 RSD-Service-Verbindung / Transport öffnen

| Symbol | Quelle |
|--------|--------|
| `_remote_service_create_connected_socket` | RSD exports; **importiert von remotectl** (`nm -u`) |
| `_remote_service_connect_socket` | RSD exports; **importiert von CoreDevice** (`nm -u`) |
| `_remote_service_set_connect_timeout` | RSD exports |
| `_remote_socket_poll_connect_sync` / `_async` | RSD exports |
| `_remote_device_get_connectable` / `_get_latest_connect_result` | RSD exports |

### 2.4 RemoteXPC-Verbindung erzeugen

| Symbol | Quelle |
|--------|--------|
| `_xpc_remote_connection_create_with_remote_service` | RemoteXPC exports; **importiert von remotectl + MobileDevice** |
| `_xpc_remote_connection_create_with_connected_fd` | RemoteXPC exports; **importiert von remoted + CoreDevice** |
| `_xpc_remote_connection_create_with_nw_connection` | RemoteXPC exports; **importiert von remoted** |
| `_xpc_remote_connection_activate` | RemoteXPC exports; remoted/remotectl/MobileDevice/CoreDevice |
| `_xpc_remote_connection_set_event_handler` | RemoteXPC exports |
| `_xpc_remote_connection_get_remote_service_version` | RemoteXPC exports; remotectl |
| `_OBJC_CLASS_$_OS_xpc_remote_connection` | RemoteXPC exports |
| `_XPC_REMOTE_CONNECTION_PROTOCOL_VERSION_CURRENT` | RemoteXPC exports |

### 2.5 Schließen

| Symbol | Quelle |
|--------|--------|
| `_xpc_remote_connection_cancel` | RemoteXPC exports; remoted/remotectl/MobileDevice |
| `_remote_device_disconnect` | RSD exports; remotectl |
| `_remote_device_cancel` | RSD exports; remoted |
| `_remote_device_browser_cancel` | RSD exports |

---

## 3. Klassen / Namensräume (belegt)

| Name | Framework |
|------|-----------|
| `OS_remote_device` | RemoteServiceDiscovery |
| `OS_remote_device_browser` | RemoteServiceDiscovery |
| `OS_remote_service` | RemoteServiceDiscovery |
| `SocketRemoteXpcProxy` | RemoteServiceDiscovery |
| `RemoteDeviceQuery` | RemoteServiceDiscovery |
| `OS_xpc_remote_connection` | RemoteXPC |
| `OS_xpc_remote_channel` / `_listener` / `_message` / `_stream` | RemoteXPC |

Gesuchte Namen **`OpenService`** / **`ServicePort`** als Export-Symbole: in den `dyld_info -exports`-Auszügen von RSD/RemoteXPC **nicht** gefunden.  
**`CreateConnection`**: nicht als exakter Exportname; belegt sind `*_create_*connection*` / `*_create_connected_*`.  
**`Connect`**: belegt als Teil von `remote_service_connect_socket`, `remote_control_connect_*`, usw.  
**`RSDDevice` / `RSDService`**: als exakte Typnamen nicht exportiert; funktional entsprechen `OS_remote_device` / `OS_remote_service` bzw. `remote_device_*` / `remote_service_*`.

---

## 4. Nutzen remoted / remotectl dieselben Framework-APIs?

**Ja — belegt durch Linkage und Imports.**

| Binary | `otool -L` | Relevante `nm -u`-Imports |
|--------|------------|---------------------------|
| `remoted` | RemoteServiceDiscovery, RemoteXPC | u. a. `remote_device_start_browsing*`, `xpc_remote_connection_activate/cancel/create_with_*` |
| `remotectl` | RemoteServiceDiscovery, RemoteXPC | u. a. `remote_device_copy_service`, `remote_service_create_connected_socket`, `xpc_remote_connection_create_with_remote_service` |

`remotectl`-Usage-String: `usage: remotectl netcat (type|name|uuid|trait) service` sowie `Unable to find service` — Serviceöffnung über RSD-Service-Namen, nicht über `AMDeviceStartService`.

---

## 5. Pseudocode (nur Rekonstruktion aus Symbolen; nicht ausgeführt)

```text
# Find device
browser = remote_device_start_browsing(...)          # or browse_present / copy_device_with_name|uuid
device  = remote_device_copy_device_with_uuid(...)    # or matching / unique_of_type
# optional: wait until remote_device_get_connectable / connected_callback

# Select service
names   = remote_device_copy_service_names(device)
service = remote_device_copy_service(device, "com.apple.…")
# optional: props = remote_service_copy_properties(service)
#           # property key "UsesRemoteXPC" exists in shared cache strings

# Open transport
# path A (seen imported by remotectl):
sock_or_handle = remote_service_create_connected_socket(service, ...)
# path B (seen imported by CoreDevice):
#            remote_service_connect_socket(service, ...)

# Create RemoteXPC connection (do not send application messages in a future probe)
# path A:
conn = xpc_remote_connection_create_with_remote_service(service, ...)
# path B:
#      xpc_remote_connection_create_with_connected_fd(fd, ...)

xpc_remote_connection_set_event_handler(conn, ...)
xpc_remote_connection_activate(conn)

# Explicitly: no xpc_remote_connection_send_message* in this assignment

# Close
xpc_remote_connection_cancel(conn)
remote_device_disconnect(device)   # and/or remote_device_cancel / browser_cancel
```

---

## 6. Warum `AMDeviceStartService` hier der falsche Transportweg war (nur Belege)

Belegte Fakten:

1. Die sichtbaren HomePod-Dienste mit **`UsesRemoteXPC=true`** (aus früherem RSD-`dumpstate`) liegen im RSD-Katalog; der Property-Name `UsesRemoteXPC` existiert im dyld shared cache.
2. `remotectl` öffnet Services über **`remote_device_copy_service` → `remote_service_create_connected_socket` → `xpc_remote_connection_create_with_remote_service`** (`nm -u` + RSD/RemoteXPC-Exports) — nicht über `_AMDeviceStartService`.
3. `_AMDeviceStartService` / `StartService` sind Symbole/Strings in **`MobileDevice`** und gehören zum klassischen Lockdown-`StartService`-Request-Pfad (`strings` enthält `StartService`, `RSDCheckin`, `kAMDStartServiceError`).
4. Im Live-Lauf zuvor lieferten `AMDeviceStartService` / `AMDeviceSecureStartService` für die RSD-Dienstnamen **`0xe8000003`** ohne Socket — konsistent mit „Dienst nicht über diesen API-Pfad gestartet“, ohne den `kAMD*`-Alias hier festzulegen.
5. `MobileDevice` importiert zwar RSD/RemoteXPC-Symbole (`remote_device_copy_service`, `xpc_remote_connection_create_with_remote_service`), aber die **aufgerufene** API `AMDeviceStartService` ist ein anderer Einstieg als der von `remotectl` genutzte `remote_service_*` / `xpc_remote_connection_create_with_remote_service`-Pfad.

Zusätzlicher `MobileDevice`-String (Kontext RemoteXPC, nicht als alleinige Ursache des Fehlers behauptet):  
`Starting a session over RemoteXPC is not supported for this device.`

---

## 7. Nicht ermittelt / nicht ausgeführt

| Thema | Status |
|-------|--------|
| Exakte C-Signaturen / Header der `remote_service_*` / `xpc_remote_*` | nicht öffentlich als Header-Datei gefunden |
| Live-Öffnung eines RSD-Dienstes | **nicht** ausgeführt |
| Tunnel-Handshake | **nicht** ausgeführt |
| Ob `UsesRemoteXPC=false` (lockdown.remote.untrusted) denselben Socket→RemoteXPC-Schritt braucht | nicht durch Live-Test geklärt; RSD-`copy_service`/`create_connected_socket` bleiben die belegten RSD-Öffnungs-APIs |

---

## 8. Export

`exports/homepod_rsd_remotexpc_path.zip`: dieser Bericht + lokale Suchlogs; keine Binaries, keine Gerätedaten, keine Payloads.
