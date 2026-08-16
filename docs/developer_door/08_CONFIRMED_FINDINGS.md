# 08 — Confirmed Findings (BESTÄTIGT)

1. HomePod mini BootedOS USB-PID `0x12B0` erreichbar.
2. CoreDevice: Gerät paired; wired tunnel in relevanten Läufen verbunden.
3. Service `com.apple.mobile.mobile_image_mounter` startet per `AMDeviceSecureStartService` mit RC 0.
4. Read-only Query `QueryDeveloperModeStatus` → `DeveloperModeStatus=true`.
5. CoreDevice `developerModeStatus: enabled`.
6. `LookupImage` für Developer / Personalized / DeveloperDiskImage / Cryptex → `Status=Complete` und Key `ImageSignature`.
7. `QueryNonce` / `QueryPersonalizationIdentifiers` liefern Datenstrukturen (Nonce length 48; 8 Identifier-Keys).
8. `QueryPersonalizationManifest` für DeveloperDiskImage → `InternalError` (Invalid ImageSignature).
9. `ddiServicesAvailable: false`; Text: Developer Disk image Services are not enabled.
10. Host: kein passendes AudioAccessory/audioOS-DDI-Input; Auto-Mount MissingVariant `0xe800010f`.
11. Erwartete DDI-RSD-Dienste per SecureStart nicht startbar (`0xe8000003`).
12. Image-Mounter-Queries mehrfach reproduziert (mehrere stdout-Logs gleichen Inhaltskerns).
