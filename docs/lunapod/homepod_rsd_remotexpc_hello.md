# RSD RemoteXPC Hello — create_with_remote_service

**Datum:** 2026-07-10  
**Zeitstempel:** `20260710_144852`  
**Quellcode:** `tools/rsd_remotexpc_hello.c`  
**Dienst:** `com.apple.mobile.insecure_notification_proxy.remote`  
**Gerät:** `ncm-1` / `AudioAccessory5,1`

## Gewählter Pfad (wie beauftragt)

1. Apple-Lookup: `remote_device_copy_device_matching` (DeviceType/DeviceName/AvailableService), Fallback `copy_device_with_name` / `copy_unique_of_type`
2. `remote_device_copy_service` → `remote_service_t` behalten
3. **kein** `remote_service_create_connected_socket`, **kein** netcat
4. `xpc_remote_connection_create_with_remote_service(service, queue, 0)` (remotectl-echo-Callsite)
5. Event-Handler → `activate` → 3 s lauschen → `cancel`

## Live-Ergebnis (ein Lauf)

| Feld | Wert |
|------|------|
| Gerät gefunden | ja (`copy_device_with_name(ncm-1)`, state=connected) |
| Interface | (nicht gesetzt) |
| Dienst gefunden | **nein** |
| copy_service | null, **errno=3** |
| UsesRemoteXPC | nicht gelesen (kein Service-Objekt) |
| RemoteXPC erstellt | nein (Schritt nicht erreicht) |
| activate / Events | n/a |
| sauberes Schließen | ja |
| Exit | 3 |

`create_with_remote_service` wurde nicht aufgerufen, weil kein `remote_service_t` vorlag.

## Build

```text
clang -fblocks -O0 -g -o tools/rsd_remotexpc_hello tools/rsd_remotexpc_hello.c \
  -F/System/Library/PrivateFrameworks \
  -framework RemoteServiceDiscovery \
  -framework RemoteXPC \
  -framework CoreFoundation \
  -lobjc
```
