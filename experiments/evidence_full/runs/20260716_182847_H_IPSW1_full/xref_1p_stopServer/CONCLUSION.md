# H-IPSW-1p — Nicht-Kit-`stopServer` / `__StopServers`-Produzenten

**Stand:** 2026-07-16  
**Basis:** DSC 23L471 · AirPlayReceiver + Kit · `xref_1p_stopServer/`  
**Hypothese:** Mac-USB (Wandnetzteil) killt RTSP über `"stopServer"` / `__StopServers` **ohne** Prefs-`"enabled"`.

---

## ✔ Geschlossene Caller-Menge `__StopServers`

Genau **3** In-Image-Caller (Xref):

| # | Caller | Rolle |
|---|--------|-------|
| 1 | `__StartOrStopServersIfNeeded` (Zero-Branch) | `IsAirPlayEnabled==0` ← Prefs/MDM-Kette (1l) |
| 2 | `_AirPlayReceiverServerControl` + CFEqual **`"stopServer"`** | expliziter Control-Befehl |
| 3 | `__Finalize` | Server-Teardown |

`__StartOrStopServersIfNeeded` nur von:
- `__HandleEnableAirPlayStatusChanged`
- `AirPlayReceiverServerControl` (andere Commands / prefs-Pfad)

→ **Kein vierter magischer Stop.** Entweder Prefs-Gate oder `"stopServer"` oder Finalize.

---

## ✔ Produzenten von `"stopServer"` (ServerControl)

| Produzent | Trigger | USB-Bezug |
|-----------|---------|-----------|
| `-[APRKStreamRenderingManager stopReceiverServer]` | Kit → `CFObjectControl*(…, "stopServer")` | Importer: **nur** `tvairplayd` — kein HostAttached/NCM-String |
| `__HandleSimulateUserStop` | CMNotification **`SimulateUserStop`** | ❌ Group / TightSync (s.u.) |
| Sonstige ServerControl-Caller (AVAudioSession, Session Terminate, Valeria, …) | andere Commands / Session | ❌≠ Listener-Prefs-Gate belegt |

### SimulateUserStop — Poster (APR-intern)

| Site | Log / Kontext |
|------|----------------|
| `sysInfo_register…_block_invoke` | *„In a group -- Simulating UserStop to break away from the group.“* |
| `…_block_invoke_6` | *„TightSync buddy … Simulating UserStop UI event.“* |
| `sysInfo_updatePrefs` (+Post) | benachbarte Pfade (u. a. TightSync/Buddy) |

**Verdict:** SimulateUserStop = Multi-Room/Group — **kein** Mac-USB/NCM/HostAttached-Pfad.

---

## ❌ Abbruch: USB → `stopServer`

- `ConnectedOverUSB` / `APTransportDeviceIsConnectedOverUSB` = **Session-<SESSION_REDACTED>** (Dict-Key), ❌≠ `__StopServers`.
- `playbackPrevent` Darwin-Notify nur in APR registriert — kein FS-weiter Poster mit USB-Literals gefunden; ohnehin Session-/Platform-Flag, nicht in `__StopServers`-Caller-Menge.
- Kein zusätzlicher nicht-Kit-Produzent außerhalb der Tabelle oben.

---

## Einordnung Mac-USB-Gate

| Label | Aussage |
|-------|---------|
| **BEWIESEN** | Listener-Kill ohne Finalize = **nur** `IsAirPlayEnabled==0` **oder** Control `"stopServer"`. |
| **BEWIESEN** | Nicht-Kit-`"stopServer"`-Pfad = SimulateUserStop (Group/TightSync) — **≠** Mac-USB. |
| **BEWIESEN** | Kit-`stopReceiverServer` nur über `tvairplayd` — USB-Kante **nicht** belegt. |
| **❌** | Hypothese „Mac-USB → stopServer ohne Prefs“ für diesen IPSW. |
| **→** | Mac-USB+Wandnetzteil muss **`IsAirPlayEnabled` flippen** (Writer noch unklar jenseits InsufficientPower) **oder** Listener **nie starten** / Bind fail — nächster Schritt 1q. |

---

## Artefakte

| Datei | Inhalt |
|-------|--------|
| `xref_StopServers.txt` | 3 Caller |
| `xref_ServerControl.txt` | interne Control-Sites |
| `Kit_stopReceiverServer.txt` | Kit → Control |
| `xref_cf_SimulateUserStop.txt` / `sysInfo_*Simulate*` | Group/TightSync-Poster |
| `APR_net_strings.txt` | ConnectedOverUSB, bind-fail, IsWiredLink |

## Nächster Schritt (1q)

1. Wann `__CreateHTTPServerForPort` / Bind unter Multi-Iface (NCM+WiFi) scheitert — bleibt Advertiser/Resolve, Listener absent?  
2. Wer außer bekannten Writern `updatePrefs` / `EnableAirPlayStatusChanged` unter Attach triggert (Darwin: `prefsChanged`, `psgInfoChanged`, …).  
3. Optional Live: Logzeile `AirPlay enabled:` bzw. `IsAirPlayEnabled` bei Mac-Attach mit Wandnetzteil.
