# State Flow (Developer Door)

```
[BootedOS]
    │
    ├─ QueryDeveloperModeStatus ──► true ──────────► A enabled     BESTÄTIGT
    │
    ├─ LookupImage(*) ──► Complete+Signature ──────► B bekannt     BESTÄTIGT (Lookup)
    │                         │
    │                         └─► D gemountet? ──── OFFEN
    │
    ├─ QueryNonce/Identifiers ──► Daten ───────────► C teilweise   BESTÄTIGT/Hinweis
    │   QueryManifest ──► InternalError
    │
    └─ ddiServices / enable ──► false / not enabled ► E services   NEGATIV BESTÄTIGT

Host DDI missing ──► MissingVariant ──► Enable blockiert           BESTÄTIGT
```
