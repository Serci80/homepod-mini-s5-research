# 07 — Available Capabilities

Vollständige Capability-Liste aus CoreDevice details (Namen), Stand BootedOS-Sessions 10.–11.07.2026:

1. Acquire Usage Assertion — `com.apple.coredevice.feature.acquireusageassertion`
2. Create Service Connection — `com.apple.dt.serviceconnection.create`
3. Create Service Socket — `com.apple.dt.servicesocket.create`
4. Disconnect from Device — `com.apple.coredevice.feature.disconnectdevice`
5. Enable Developer Disk Image Services — `com.apple.coredevice.feature.enableddiservices`
6. Get Lock State — `com.apple.coredevice.feature.getlockstate`
7. Modify Tags — `com.apple.coredevice.feature.tags`
8. Modify credentials for default users — `com.apple.coredevice.feature.default.user.credentials`
9. Post Darwin Notification — `com.apple.dt.customer.postdarwinnotification`
10. Service Hub Profile — `com.apple.dt.profile`
11. Unpair Device — `com.apple.coredevice.feature.unpairdevice`

### Flags

| Flag | Wert | Stufe |
|------|------|-------|
| `developerModeStatus` | `enabled` | BESTÄTIGT |
| `ddiServicesAvailable` | `false` | BESTÄTIGT |

### Mux-Dienste mit SecureStart RC 0 (Kontext, nicht alles DDI)

u. a. `mobile_image_mounter`, `notification_proxy`, `insecure_notification_proxy`, `heartbeat`, `house_arrest`, `installation_proxy`, `assertion_agent` — siehe `ddi_service_map.md` / service catalog.

### Nicht bestätigt

- Dass gelistete Capabilities alle auf AudioAccessory funktionsfähig sind
- Dass Post Darwin Notification Sleep/Wake steuert (kein Name belegt)
