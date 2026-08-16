# H-IPSW-1l — Wer ruft `_StopServers` / Server-Suppress

**Stand:** 2026-07-16  
**Basis:** Disasm/Xref `AirPlayReceiver` + Kit-Importer (`xref_1l/`)

## ✔ Kernkette (Listen an/aus)

```
APSSettings key "enabled"  +  MCProfileConnection.isAirPlayIncomingRequestsAllowed
        │
        ▼
sysInfo_updatePrefs  →  schreibt IsAirPlayEnabled (SystemInfo+0x40)
        │  (bei Änderung)
        ▼
CMNotification "EnableAirPlayStatusChanged"
        │
        ▼
__HandleEnableAirPlayStatusChanged
        │
        ▼
__StartOrStopServersIfNeeded
        │
        ├─ IsAirPlayEnabled ≠ 0  →  __CreateHTTPServerForPort (+ Advertiser-Pfad)
        └─ IsAirPlayEnabled == 0 →  __StopServers   ← RTSP/HTTP Listener weg
```

## ✔ Direkte `_StopServers`-Caller (in-image)

| Caller | Trigger |
|--------|---------|
| `__StartOrStopServersIfNeeded` (Zero-Branch) | Property-Gate `IsAirPlayEnabled` |
| `_AirPlayReceiverServerControl + 532` | CFString-Befehl **`"stopServer"`** |
| `__Finalize` | Server-Teardown |

## ✔ Parallel: Kit → Control

| Symbol | Rolle |
|--------|-------|
| `-[APRKStreamRenderingManager stopReceiverServer]` | ruft `AirPlayReceiverServerControl(..., "stopServer")` |
| `_startReceiverServerWithSupportedModesMask:` | **`"startServer"`** |
| Kit-Importer | **nur** `/usr/libexec/tvairplayd` |

`tvairplayd`-Strings zeigen primär `startReceiverServerWithSupportedRenderingModes:` (Launch/KeepAlive). Expliziter `stopReceiverServer`-Caller in tvairplayd-Strings **nicht** sichtbar → Suppress unter Mac-USB eher über **IsAirPlayEnabled / `_StopServers`**, nicht über Kit-Stop.

## ✔ Weitere Hebel (nicht USB-bewiesen)

| Hebel | Einordnung |
|-------|------------|
| `AirPlayReceiverServerControl` + `"updatePrefs"` / `"prefsChanged"` | Prefs-Refresh → `sysInfo_updatePrefs` |
| `__HandleSimulateUserStop` | ruft ServerControl-Pfad |
| `disableAdvertiser` / `APAdvertiserStop` | Browse/Advertising (1k); Listener separat über `_StopServers` |
| `SoundBoard` `enableAirPlay:` | nur `SoundBoard.app` importiert Framework — parallel, nicht Kit |

## ⚠ Zum Mac-USB-Gate

| Label | Aussage |
|-------|---------|
| **BEWIESEN** | Mechanischer Listener-Kill = `__StopServers` nach `IsAirPlayEnabled==0` oder `"stopServer"`. |
| **BEWIESEN** | `IsAirPlayEnabled` wird in `sysInfo_updatePrefs` aus APSSettings **`"enabled"`** und MDM **`isAirPlayIncomingRequestsAllowed`** gesetzt. |
| **❓** | Ob Mac-USB (0x12B0 / wiredEthernet) diese Prefs/MDM-Flags flippt — **nicht** in 1l belegt. Sensor-Kette NCM→wiredEthernet (1g–1j) endet weiter **vor** diesem Writer. |
| **WAHRSCHEINLICH** | Zweistufiges Live-Verhalten (RTSP früh zu, Browse später): Listener=`_StopServers`; Browse=`disableAdvertiser`/`APAdvertiserStop` (1k). |

## Artefakte

| Datei | Inhalt |
|-------|--------|
| `StartOrStop_disass.txt` / `StartOrStop_zero_branch.txt` | Gate → `__StopServers` |
| `cfstr_StartOrStop_key.txt` | Property = **`IsAirPlayEnabled`** |
| `sysInfo_updatePrefs_Enable.txt` | Writer + Notify `EnableAirPlayStatusChanged` |
| `updatePrefs_setting_keys.txt` | APSSettings `"enabled"` |
| `callers_StartOrStop_named.txt` | ServerControl + EnableAirPlay-Handler |
| `ARK_importers.txt` | nur `tvairplayd` |

## Nächster Schritt (1m)

Writer/Sensor → `APSSettings("enabled")` bzw. wer `updatePrefs`/`sysInfo_updatePrefs` unter USB-Attach triggert; Xref von `wiredEthernet` / NCM **in** Prefs- oder Platform-Pfad (nicht nur mediaremoted-Monitor).
