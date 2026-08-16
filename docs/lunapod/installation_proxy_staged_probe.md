# installation_proxy — Staged Probe (AFC + Install/Uninstall)

**Generiert:** 2026-07-10T18:55:23Z
**Log:** `/Users/<USER>/Desktop/LunaPod_Export/logs/phase4/instproxy_staged_20260710_185522/staged_probe.stdout.txt`
**Payload:** `/Users/<USER>/Desktop/LunaPod_Export/tools/fixtures/luna_probe_dummy.zip` (minimales leeres ZIP, kein echtes IPA)

## AFC

AFC_START	StartService	rc=0	fd=11
afc_via	StartService
afc_make_dir	PublicStaging	ok=1	code=0
payload_bytes	24
afc_open_handle	1
afc_write	bytes=24	ok=1
staged	no

## Install / Uninstall

| Phase | final_status | final_error | pages |
|-------|--------------|-------------|-------|
| `Install_no_staging_control` | (none) | PackageExtractionFailed | 1 |
| `Uninstall_dummy` | Complete | (none) | 3 |

## Browse (dummy in inventory?)

- `before_all`: no
- `after_install`: no
- `before_uninstall`: no
- `after_uninstall`: no

## Gerät

FINAL_device_alive	yes
