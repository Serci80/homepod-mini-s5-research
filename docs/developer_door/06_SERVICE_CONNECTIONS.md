# 06 — Service Connections

## Image-Mounter-Verbindung

| Aspekt | Beleg |
|--------|-------|
| Mechanismus | `AMDeviceSecureStartService` → Service Connection Objekt → Socket via `AMDServiceConnectionGetSocket` |
| Nicht verwendet für diese Queries | CoreDevice `Create Service Connection` CLI (Capability existiert, Aufruf für MIM nicht belegt) |

## CoreDevice Capabilities (gelistet)

Aus `devicectl device info details` / JSON:

| Name | Identifier | Nur gelistet? | Aufgerufen in dieser Spur? | Bezug |
|------|------------|---------------|----------------------------|-------|
| Acquire Usage Assertion | `…acquireusageassertion` | nein | ja (ddiServices-Lauf: „Acquired usage assertion“) | Tunnel/Info |
| Create Service Connection | `com.apple.dt.serviceconnection.create` | ja | nicht als MIM-Transport belegt | generisch |
| Create Service Socket | `com.apple.dt.servicesocket.create` | ja | nicht belegt für MIM | generisch |
| Enable Developer Disk Image Services | `…enableddiservices` | ja | erfolgreicher Enable **nicht** belegt; Auto-Mount fail | zentrale Tür |
| Get Lock State | `…getlockstate` | ja | separat genutzt möglich | Nebenpfad |
| Post Darwin Notification | `…postdarwinnotification` | ja | observe ja / post sleep nein | nicht MIM |
| Service Hub Profile | `com.apple.dt.profile` | ja | nicht belegt | Instruments-Nähe |
| Disconnect / Unpair / Tags / Credentials | diverse | ja | nicht Teil MIM-Spur | — |

## Erwartete DDI-Dienste (nicht erreichbar)

Aus `ddi_service_map.md`: 13 RSD-Namen (debugserverproxy, appservice, diagnosticsservice, fileservice, …) — SecureStart **FAIL** `0xe8000003`, nicht in dumpstate Services-Liste.

Stufe: **BESTÄTIGT** (Negativbefund)
