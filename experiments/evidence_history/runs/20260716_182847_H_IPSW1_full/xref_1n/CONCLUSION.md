# H-IPSW-1n — Wer schreibt APSSettings `"enabled"` / Attach→Stop

**Stand:** 2026-07-16  
**Basis:** `xref_1n/` + AirPlaySupport `APSSettingsSetInt64`

## ✔ Speicher-Backend

`APSSettingsSetInt64(key, value)` → `CFNumberCreate` → **`CFPreferencesSetAppValue`**  
App-Domain (Normalfall): **`com.apple.airplay`** (Sonderkey → `com.apple.coremedia`).

Lesen in APR: `APSSettingsGetInt64` / `GetIntWithDefault("enabled", 1)` (1l/1m).

## ✔ Wer *kann* `APSSettingsSet*` im Receiver-Pfad

| Image | `SetInt64` | `SetValue` |
|-------|------------|------------|
| **AirPlayReceiver** | ✔ | ✔ |
| AirPlaySender | — | ✔ |
| AirPlayReceiverKit / APTransport / MediaControlReceiver / TouchRemote | — | — |
| tvairplayd / SoundBoard / HomePodSettingsDaemon | — | — |

→ Master-Key **`"enabled"`** über APSSettings-API praktisch nur aus **AirPlayReceiver** (oder Sender `SetValue`).

## ✔ APR und Key `"enabled"`

Bekannte CFSTR-`enabled`-Sites in APR (1m): nur **GET**  
(`sysInfo_updatePrefs`, `sysInfo_initFromPrefs`).  
Kein belegter APR-`SetInt64("enabled", 0)` an dieser CFSTR.

## ✔ PrefsChanged ohne APSSettingsSet

`notify_post`-fähig u. a.: SoundBoardFramework, HomePodSettingsDaemon, ManagedConfiguration, MediaPlayer, AirPlaySupport, AirPlaySender.  
Die posten `com.apple.airplay.prefsChanged` / verwandte Domains — **ohne** `APSSettingsSet*` zu importieren → vermutlich **CFPreferences/UserDefaults** direkt oder andere Keys (P2P, Privilege, Password).

MDM-Hälfte des Gates (1l): `allowAirPlayIncomingRequests` / `isAirPlayIncomingRequestsAllowed` (ManagedConfiguration) — Attach-Flip **unwahrscheinlich**.

## ⚠ Einordnung Mac-USB

| Label | Aussage |
|-------|---------|
| **BEWIESEN** | Listener-Kill-Mechanik = `IsAirPlayEnabled`→`_StopServers` **oder** `"stopServer"`. |
| **BEWIESEN** | `"enabled"` liegt in `com.apple.airplay` CFPreferences. |
| **❓** | Ob Mac-USB überhaupt `"enabled"` schreibt — **kein Writer gefunden**. |
| **SPEKULATION** | USB-Gate nutzt **anderen** Hebel (`stopServer` / Platform / unbekannter Close) und lässt `IsAirPlayEnabled` unangetastet. |

## Nächster Schritt (1o)

1. DSC-weit: `CFPreferencesSetAppValue` / Defaults-Writer mit Domain `com.apple.airplay` + Key `enabled` (außerhalb APSSettings).  
2. Parallel: alle `"stopServer"`-Command-Produzenten außerhalb Kit (Platform/mcProcessor/…).  
3. Optional Live (kein A/B-Repeat): bei Power→Mac Logzeile **`AirPlay enabled: %s -> %s`** — entscheidet Hypothese Prefs vs. anderer Stop.

## Nachzug (prefsChanged-Xref, background job)

`com.apple.airplay.prefsChanged`-Poster u. a.:

| Quelle | Rolle |
|--------|-------|
| `-[PBSAirPlaySettings setEnabled:]` | `setBool:forKey:` + `notify_post(prefsChanged)` — **expliziter Enabled-Writer** (PineBoardServices) |
| `-[SBSoundBoard enableAirPlay:]` | postet `prefsChanged` |
| `_MCSendAirPlayPreferencesChangedNotification` | MDM-Prefs-Notify |
| `HPSettingsManager` (HomePodSettingsDaemon) | diverse AirPlay-Access/Audio-Settings → prefsChanged |

⚠ PineBoardServices-Importer sind überwiegend tvOS/Siri/HomeKit — **USB-Attach-Caller von `setEnabled:` weiter ❓**.
