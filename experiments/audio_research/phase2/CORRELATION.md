# Phase 2 — Correlation matrix

| Candidate | Type | Local evidence | Seen on HomePod | Confidence |
|-----------|------|----------------|-----------------|------------|
| `com.apple.mobile.audio` | Lockdown domain | Domain map + sweeps: OK, keys=0 | Domain accepted; **empty** | CONFIRMED DOMAIN NAME; **NOT A SERVICE** for SecureStart |
| `com.apple.mobile.siri` | Lockdown domain | same | empty OK | same |
| `com.apple.mobile.voice` | Lockdown domain | same | empty OK | same |
| `com.apple.corecaptured.remoteservice` | RSD remote service | dumpstate Local Mac; host plist | **No** (Local Mac only) | CONFIRMED SERVICE NAME (**host**) |
| `com.apple.ScreenCapture` | ambiguous string | MobileDevice near SRP | not in ncm-1; never SecureStarted in archives | WEAK STRING ONLY |
| `com.apple.mediaremoted.xpc` | Host Mach | mediaremoted.plist | host only | NOT A SERVICE (device remote) |
| `audioaccessoryd` | Host process | host ps | host only | NOT A SERVICE |
| CoreDevice `capturesysdiagnose` | Capability | CoreDevice strings | not audio stream | NOT A SERVICE (mic) |
| USB audio interface | USB class | prior claim matrices | NOT TESTED historically | open / not MD service |
| Audio-named RSD on ncm-1 | RSD/Mux | dumpstate ncm-1 list | **absent** | absent |

## SecureStart history

Prior Mux successes (non-audio): mobile_image_mounter, notification proxies, heartbeat, house_arrest, installation_proxy, file_relay.  
`ddiServicesAvailable=false` — no DDI audio/debug plane.
