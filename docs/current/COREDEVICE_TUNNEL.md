# CoreDevice / Tunnel

## Beobachtungen (BootedOS)

- Gerät in CoreDevice **paired**
- Wired tunnel **connected** (wenn USB/NCM + Pairing ok)
- Capability u. a. `com.apple.dt.customer.postdarwinnotification` (Post Darwin Notification)
- `devicectl device notification post|observe` in Help vorhanden
- **Observe** wurde getestet; **Post** mit Sleep-/Wake-Namen **nicht** belegt

## DDI

- tvOS_DDI-Mount für AudioAccessory schlägt fehl (`MissingVariant`)
- Kein öffentliches `audioOS_DDI` unter DeveloperDiskImages gefunden

## Evidence

Redigierte Details: `evidence/coredevice_details_redacted.json`
