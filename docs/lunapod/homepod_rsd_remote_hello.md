# HomePod RSD Remote Hello — einmaliger Live-Lauf

**Datum:** 2026-07-10  
**Projekt:** LunaPod_Export  
**Zeitstempel:** `20260710_144154`  
**Quellcode:** `tools/rsd_remote_hello.c`  
**Zielservice:** `com.apple.mobile.insecure_notification_proxy.remote`  
**Gerät:** ProductType `AudioAccessory5,1`, RSD-Typ `ncm-device`, Name `ncm-1`

---

## Ergebnis (Kurz)

Gerät gefunden und `connected`.  
`remote_device_copy_service` für den exakten Dienstnamen lieferte **null** mit **errno=3**.  
Transport und RemoteXPC wurden **nicht** geöffnet.  
Es wurde **keine** Nachricht gesendet. Kein anderer Dienst getestet.

---

## Protokollfelder

| Feld | Wert |
|------|------|
| Gerät gefunden | ja |
| Interface | (nicht gesetzt) — `remote_device_copy_property`/`copy_properties` lieferten keinen `InterfaceName`-String |
| Dienst gefunden | nein |
| UsesRemoteXPC | nicht gelesen (kein Service-Objekt) |
| Transport geöffnet | nein |
| Rückgabecode / errno | `copy_service` → null, errno=3 (`No such process` / ESRCH) |
| Socket-Dateideskriptor | (keiner) |
| RemoteXPC-Verbindung erstellt | nein |
| Aktivierungsstatus | n/a |
| spontane Events (3 s) | n/a (keine Verbindung) |
| Event-Typen | n/a |
| empfangene Datenlänge | n/a |
| sauberes Schließen | ja (nur Device-Release / Prozessende nach Fehler) |
| Prozess-Exit | 3 |

---

## Ablauf im Client (belegt)

1. `remote_device_type_parse("ncm-device")` → **8**
2. `remote_device_copy_device_matching` mit `DeviceType`/`DeviceName`/`AvailableService` → null
3. Fallback `remote_device_copy_unique_of_type(8)` → Gerät, ProductType-Match `AudioAccessory5,1`
4. State **2** (`connected`)
5. `remote_device_copy_service(device, "com.apple.mobile.insecure_notification_proxy.remote")` → null, errno=3  
   (RSD-Disassembly: bei „service not found“ wird errno auf 3 gesetzt)
6. Abbruch — kein `remote_service_create_connected_socket`, kein RemoteXPC, kein Send

---

## Signaturen (lokal abgeleitet, nicht geraten)

| API | Ableitung |
|-----|-----------|
| `int remote_service_create_connected_socket(remote_service_t)` | remotectl-Wrapper `@0x1000067b4`; Rückgabe fd, Fehler `-1` |
| `xpc_remote_connection_create_with_connected_fd(fd, queue, version_flags, mode_flags)` | remoted-Callsite: `failsafe_version_flags`, `mode_flags=0` |
| `xpc_remote_connection_create_with_remote_service(service, queue, flags)` | remotectl echo: `flags=0` |
| `xpc_remote_connection_set_event_handler(conn, void(^)(xpc_object_t))` | remotectl-Handler mit `xpc_get_type` / `XPC_TYPE_ERROR` |
| `remote_device_copy_service(device, const char *name)` | `xpc_dictionary_set_string(..., "name", ...)`; errno=3 bei not found |

Geplanter Transport-/RemoteXPC-Pfad bei erfolgreichem Service-Objekt (nicht erreicht):  
`create_connected_socket` → `create_with_connected_fd` → `set_event_handler` → `activate` → 3 s lauschen → `cancel`.

---

## Beobachtung zu `remotectl` (lokal, kein weiterer Hello-Lauf)

`codesign -d --entitlements` auf `/usr/libexec/remotectl` zeigt u. a.:

- `com.apple.private.RemoteServiceDiscovery.device-admin`
- `com.apple.private.RemoteServiceDiscovery.compute-platform`
- `com.apple.security.network.client`

Das Hello-Binary ist ad-hoc gebaut **ohne** diese Entitlements.  
Ob fehlende Entitlements die Ursache von errno=3 sind, ist hier **nicht** durch einen signierten Gegenversuch belegt (Codesign-/Retest wurde nicht ausgeführt).

Separat (nur Property-Lesezugriff über `remotectl get-property`):  
`UsesRemoteXPC` für denselben Dienstnamen auf `ncm-1` → `true`. Damit ist der Dienst unter dem privilegierten `remotectl`-Kontext sichtbar; unser Client erhielt ihn über `copy_service` nicht.

---

## Build

```text
clang -fblocks -O0 -g -o tools/rsd_remote_hello tools/rsd_remote_hello.c \
  -F/System/Library/PrivateFrameworks \
  -framework RemoteServiceDiscovery \
  -framework RemoteXPC \
  -framework CoreFoundation \
  -lobjc
```

---

## Dateien im Export

- `homepod_rsd_remote_hello.md` (dieser Bericht)
- `tools/rsd_remote_hello.c`
- `build_cmd.txt`
- `live_stdout_redacted.txt`
- `signature_basis.txt`
- keine Binärdatei, keine Roh-XPC-Payloads, keine privaten Gerätekennungen
