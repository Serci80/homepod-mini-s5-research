# Next candidate selection (service names only)

## Constraint

- Only locally proven **service** names (RSD inventory / MobileDevice StartService / prior SecureStart catalogs)
- No broad domain search
- No guessed / invented names
- Do not repeat `com.apple.mobile.audio` CopyValue

## Inventory of proven HomePod services (ncm-1 / Mux catalogs)

| Proven service name | On HomePod? | Audio/mic name? | Prior result |
|---------------------|-------------|-----------------|--------------|
| `com.apple.mobile.insecure_notification_proxy` (+ `.remote` / `.shim.remote`) | yes | no | SecureStart OK (notifications) |
| `com.apple.mobile.lockdown.remote.untrusted` | yes (RSD) | no | used for GetValue path |
| `com.apple.osanalytics.logTransfer` | yes (RSD) | no (diagnostics) | Mux SecureStart FAIL (`0xe8000003` class) |
| `com.apple.internal.dt.coredevice.untrusted.tunnelservice` | yes (RSD) | no | tunnel plane |
| `com.apple.mobile.mobile_image_mounter` | yes (Mux) | no | SecureStart OK |
| `com.apple.mobile.file_relay` | Mux catalog | no (crash/diag files) | SecureStart OK; sources Reset/EOF |
| `com.apple.mobile.heartbeat` / `house_arrest` / `installation_proxy` / `notification_proxy` / `assertion_agent` | Mux | no | prior probes |
| `com.apple.corecaptured.remoteservice` | **host Mac only** | capture diag, not mic stream | not on ncm-1 |

Explicitly **not** eligible as StartService candidates here:
- `com.apple.mobile.audio` / `…siri` / `…voice` → Lockdown **domains** (audio domain closed empty)
- `com.apple.ScreenCapture` → weak MobileDevice string only

## Verdict

**No remaining locally proven service name is an audio or microphone service on the HomePod.**

Therefore there is **no valid next Audio-/Mic-StartService candidate** under the stated rules.

### Selected next candidate

| Field | Value |
|-------|-------|
| **Name** | — **NONE** |
| **Type** | — |
| **Reason** | After closing empty `com.apple.mobile.audio` domain, zero proven HomePod service names are audio/mic-specific; host-only `corecaptured.remoteservice` must not be treated as a HomePod service |
| **Do not do** | Invent names · SecureStart host-only names against the Pod · re-query audio/siri/voice domains as a “next audio service” |

### If research continues (non-service, still local-only)

Not a service start — optional later branch only if explicitly approved: compare this BootedOS USB interface set to any archived Recovery/`0x1281` USB dumps **already on disk** for Audio class (read-only file compare, no device action).
