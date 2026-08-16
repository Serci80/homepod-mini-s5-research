# Connection Path Diagram

```
HomePod mini USB-C
        │  BESTÄTIGT (PID 0x12B0 BootedOS)
        ▼
     usbmuxd
        │  BESTÄTIGT (Attach)
        ▼
  MobileDevice / Lockdown
        │  BESTÄTIGT (Session für SecureStart)
        ▼
AMDeviceSecureStartService
  com.apple.mobile.mobile_image_mounter
        │  BESTÄTIGT (RC 0)
        ▼
  XML Plist Queries
   ├─ QueryDeveloperModeStatus → true     BESTÄTIGT
   └─ LookupImage(Developer) → Complete   BESTÄTIGT (Lookup)

Parallel:
  CoreDevice paired + wired tunnel         BESTÄTIGT
   ├─ developerModeStatus: enabled         BESTÄTIGT
   └─ ddiServicesAvailable: false          BESTÄTIGT (Negativ)
```
