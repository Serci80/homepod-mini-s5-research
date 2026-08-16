# 02 — Connection Path

Belegter Pfad zur Image-Mounter-Ebene. Stufen ohne direkten Beleg sind als **OFFEN** markiert.

## Pfad (Mux / MobileDevice) — BESTÄTIGT

| Stufe | Komponente | Tool/API | Transport | Identifier | Rückgabe | Beweis | Unsicherheit |
|-------|------------|----------|-----------|------------|----------|--------|--------------|
| 1 | HomePod USB BootedOS | ioreg / system_profiler | USB | PID `0x12B0` | Product HomePod | USB-Docs / Traces | — |
| 2 | usbmuxd | System-Daemon | USB Mux | Device attach | Attach-Logs | unified/usbmux traces | interne Mux-Details OFFEN |
| 3 | MobileDevice Gerät | `AMDeviceNotificationSubscribe*` | Mux | UDID | <REDACTED_DEVICE_ID> | `image_mounter_query_probe.c` | — |
| 4 | Connect | `AMDeviceConnect` | Mux/Lockdown | — | erwartet 0 (Probe baut Session) | Tool-Quellcode + erfolgreiche Queries | Einzel-RC in Query-Logs nicht separat gedruckt |
| 5 | Session | `AMDeviceStartSession` | Lockdown | — | Session für SecureStart | Tool | wie oben |
| 6 | Service Start | `AMDeviceSecureStartService` | SSL-Service über Mux | `com.apple.mobile.mobile_image_mounter` | RC **0** | secure_start sweep; probe `AMDeviceSecureStartService 0` | — |
| 7 | Send/Recv | `AMDServiceConnectionSendMessage` + Socket recv | XML Plist (magic `xml`, len-prefix) | Command/ImageType Keys | Antworten mit Status/Keys | probe stdout | Wire-Format an libimobiledevice angelehnt |
| 8 | Queries | siehe Kap. 03 | — | — | DeveloperModeStatus / Lookup Complete | stdout logs | — |

## Pfad (CoreDevice) — BESTÄTIGT für Status, nicht für DDI-Enable

| Stufe | Komponente | API/CLI | Rückgabe | Beweis | Unsicherheit |
|-------|------------|---------|----------|--------|--------------|
| A | Pairing | CoreDevice | `paired` | details JSON/TXT | — |
| B | Wired Tunnel | CoreDevice / remotepairing | connected / „Acquired tunnel“ | ddiServices log 18:27:28 | genaue Tunnel-IP redigiert |
| C | Usage Assertion | acquireusageassertion | „Acquired usage assertion“ | ddiServices log | — |
| D | Info Details | `devicectl device info details` | capabilities + developerMode + ddiServicesAvailable | details files | — |
| E | ddiServices | `devicectl … ddiServices --no-auto-mount-ddis` | „not enabled“ | ddiServices TXT | — |
| F | Enable DDI Services | feature `enableddiservices` | Capability **gelistet**; erfolgreicher Enable **nicht** belegt | capabilities; Host MissingVariant bei Auto-Mount | Ob manuelles Enable ohne Image möglich: OFFEN |

## Was nicht als Tatsache behauptet wird

- Dass LookupImage=Complete einen aktiven Kernel-Mount beweist → **nicht belegt**
- Dass Create Service Connection für Image-Mounter genutzt wurde → Image-Mounter-Pfad nutzt **SecureStart/Mux**; CoreDevice Service Connection ist separate Capability-Liste
