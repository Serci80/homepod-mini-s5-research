# Phase 1 — Lokale Kandidaten (read-only)

## Treffer-Register

| Exact string | Source | Offset/Line | Context | Classification |
|--------------|--------|-------------|---------|----------------|
| `com.apple.corecaptured.remoteservice` | `LunaPod_Export/logs/raw/20260710_135247_remotectl_dumpstate.stdout.txt` | L69 | Under **Local device** (Mac), **not** under `ncm-1` | RSD-Service (**Host**) |
| `com.apple.corecaptured.remoteservice` | `/System/Library/LaunchDaemons/com.apple.corecaptured.plist` → `RemoteServices` | plist | Host LaunchDaemon; entitlement `…-access` | RSD-Service name (Mac) |
| `com.apple.corecaptured` | same plist `MachServices` | plist | Host Mach service | Mach-Service (Host) |
| `com.apple.mobile.audio` | `LunaPod_Export/docs/lockdown_domain_map.md` L64; lockdown sweeps | DOMAIN lines | `AMDeviceCopyValue`; OK, **keys=0** | Lockdown-**Domain** (not StartService) |
| `com.apple.mobile.siri` | `lockdown_domain_map.md` L65 | DOMAIN | CopyValue OK, keys=0 | Lockdown-Domain |
| `com.apple.mobile.voice` | `lockdown_domain_map.md` L66 | DOMAIN | CopyValue OK, keys=0 | Lockdown-Domain |
| `com.apple.ScreenCapture` | MobileDevice strings | offset `0x3eb0f5` | Adjacent to SRP/pairing/lockdown strings | Framework-String — **not** confirmed StartService |
| `AudioAccessory5,1` / `AudioAccessory` | MobileDevice / CoreDevice | many | ProductType / device class | Device identity — **NOT A SERVICE** |
| `com.apple.mediaremoted` / `com.apple.mediaremoted.xpc` | Host `com.apple.mediaremoted.plist` | MachServices | Host media remote daemon | Host Mach/Prozess |
| `mediaremoted` / `audioaccessoryd` | `exports/homepod_pid_12b0_map_latest.txt` | host `ps` | Mac processes | Prozessname (**Host**) |
| `com.apple.coredevice.feature.capturesysdiagnose` | CoreDevice strings | capability | Sysdiagnose — not mic | Capability / Feature ID |
| CoreDevice `audio` / `System audio output` | CoreDevice strings | — | Host API wording | Framework text — **NOT A SERVICE** on HomePod |
| `AudioAnalytics` | unified log / lldb dumps | host | Host framework while AMPDevicesAgent runs | Framework (Host) |

## ncm-1 (HomePod) RSD Services — inventoried

1. `com.apple.mobile.insecure_notification_proxy.remote`
2. `com.apple.mobile.lockdown.remote.untrusted`
3. `com.apple.osanalytics.logTransfer`
4. `com.apple.internal.dt.coredevice.untrusted.tunnelservice`
5. `com.apple.mobile.insecure_notification_proxy.shim.remote`

**None** match audio / mic / speech / siri / mediaremote / corecapture.

## MobileDevice `com.apple.mobile.*` StartService-like strings (host binary)

assertion_agent, file_relay, heartbeat, house_arrest, insecure_notification_proxy, installation_proxy, ldwatch, lockdown*, mobile_image_mounter, notification_proxy, ramrod, restored, storage_mounter_proxy.bridge, wireless_lockdown.

**No** `…audio` / `…siri` / `…voice` / `…microphone` as StartService in that list.
