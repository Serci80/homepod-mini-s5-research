# H-IPSW-1m — Brücke USB/wired → `IsAirPlayEnabled` / Prefs

**Stand:** 2026-07-16  
**Basis:** `xref_1m/` (AirPlayReceiver, AirPlaySupport, SoundBoardFramework, HomePodSettingsDaemon)

## ✔ Prefs-Refresh-Pfad (Listener-Steuerung)

```
notify "com.apple.airplay.prefsChanged"
  → (registriert in AirPlayReceiverServerCreate / sysInfo_registerForNotificationsAsNeeded)
  → ServerControl("prefsChanged") / Platform-Init-Block
  → sysInfo_updatePrefs
  → APSSettings("enabled") + MCProfileConnection.isAirPlayIncomingRequestsAllowed
  → IsAirPlayEnabled (± Notify EnableAirPlayStatusChanged)
  → __StartOrStopServersIfNeeded → __StopServers | HTTP-Listen
```

Initialisierung: `sysInfo_initFromPrefs` liest `APSSettingsGetIntWithDefault("enabled", 1)` → SystemInfo+0x40.

## ✔ Was USB/DirectLink **nicht** ist

| Befund | Label |
|--------|-------|
| `_APSIsDirectLinkInterface` (AppleUSBNCMData / „USB DirectLink“) | ✔ existiert in AirPlaySupport; APR importiert es |
| Aufruf in APR | ✔ nur `__HandleHTTPConnectionMessage` — **Session-<SESSION_REDACTED>** („direct wired link on %@“) |
| Listener-Gate | ❌ **kein** Xref zu `__StopServers` / `IsAirPlayEnabled` / `sysInfo_updatePrefs` |

→ NCM/DirectLink erklärt Session-<SESSION_REDACTED>, **nicht** RTSP-:7000-zu.

## ✔ `disableAdvertiser` (Präzisierung zu 1k)

CFSTR nur in `__StartOrStopServersIfNeeded`: auf **Internal Builds** `APSSettingsGetInt64("disableAdvertiser")` — wenn gesetzt, **kein** `APAdvertiserStart`.  
Consumer-Browse-Gate unter Mac-USB ≠ dieser Internal-Key allein (Release-Pfad startet Advertiser normal, solange `IsAirPlayEnabled`).

## ⚠ Kandidaten, die Prefs anfassen (USB-Kovarianz unbewiesen)

| Komponente | Relevanz |
|------------|----------|
| `HomePodSettingsDaemon` | `com.apple.airplay` / `prefsChanged`; AirPlay-P2P/Privilege/Password — **kein** USB-Literal in Strings |
| `SoundBoardFramework` | `prefsChanged`; `setAirPlaySettings…` / P2P / „restricted to same network“ — **kein** Master-`enabled`-USB-Pfad belegt |
| `ManagedConfiguration` | `prefsChanged` + `isAirPlayIncomingRequestsAllowed` (MDM) — Attach-Flip **unwahrscheinlich** |
| `AirPlayReceiverPlatform` AVAudioSession | ServerControl mit `partnerProcessDeath` / MediaServices — ❌≠`stopServer` |

## ❌ Noch FEHLT (Kernlücke)

**Kein Writer** gefunden, der unter Mac-USB-Enum (`0x12B0` / NCM / wiredEthernet) APSSettings **`"enabled"`** auf 0 setzt oder `sysInfo_updatePrefs` triggert.

Alternativen für 1n (ohne Live-A/B-Wiederholung):

1. Xref **`APSSettingsSetInt64`/`SetValue`** mit Key `"enabled"` über gesamte DSC (wer schreibt).  
2. Andere Listener-Kill-Pfade neben `IsAirPlayEnabled` (bereits: `"stopServer"`, Finalize, Valeria Stop) — wer sie unter Attach aufruft.  
3. Ob Browse-Verzögerung nur mDNS-Settle ist, während Listener sofort über dieselbe `StartOrStop`-Funktion fällt.

## Artefakte

| Datei | Inhalt |
|-------|--------|
| `ServerCreate_prefsNotify.txt` | `notify_register_dispatch(com.apple.airplay.prefsChanged)` |
| `ServerCreate_enabled_init.txt` | Initial `enabled` → +0x40 |
| `HandleHTTP_wired.txt` / `APSIsDirectLinkInterface_disass.txt` | DirectLink = Session |
| `StartOrStop_disableAdvertiser.txt` | Internal Advertiser-Skip |
| `APR_undef_APS.txt` | APR imports DirectLink + APSSettings* |
| `SBF_airplay_settings.txt` / `HPSD_strings.txt` | Prefs-Poster-Kandidaten |
