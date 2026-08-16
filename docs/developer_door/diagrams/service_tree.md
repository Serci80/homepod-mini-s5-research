# Service Tree

```
Mux SecureStart RC0
├─ mobile_image_mounter          BESTÄTIGT (Queries)
├─ notification_proxy / insecure BESTÄTIGT (andere Spur)
├─ installation_proxy            BESTÄTIGT (Browse)
├─ heartbeat / house_arrest      BESTÄTIGT (Socket; idle/EOF)
└─ assertion_agent               BESTÄTIGT (Stub/EOF)

CoreDevice Capabilities (gelistet)
├─ enableddiservices             BESTÄTIGT gelistet / Enable OFFEN
├─ serviceconnection.create      BESTÄTIGT gelistet
├─ servicesocket.create          BESTÄTIGT gelistet
└─ postdarwinnotification        BESTÄTIGT gelistet

DDI RSD Daemons (erwartet)
├─ debugserverproxy / appservice / diagnostics / fileservice …
└─ SecureStart FAIL 0xe8000003   BESTÄTIGT Negativ
```
