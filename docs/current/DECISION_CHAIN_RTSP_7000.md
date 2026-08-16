# Hauptmission: Entscheidungskette RTSP :7000 unter Mac-USB

**Erteilt:** 2026-07-15  
**Aktualisiert:** 2026-07-15 (Konsolidierung G5→Matrix#7)  
**Symptom:** unter Mac-USB kein aktiver RTSP-Listener auf Port 7000 (ECONNREFUSED); unter Power-only: `AirTunes/950.7.1` antwortet (RTSP 200).

## Auftrag
Nicht bei einem Prozessnamen stoppen. Die **vollständige Entscheidungskette** rekonstruieren:

```
Port 7000 geschlossen ← RTSP-Listener ← AirPlay/AirTunes ← Launch ← Framework ← Policy ← USB/Power/Host-Zustand
```

Regel: Unbekannte Stelle → **neue Messmethode**. Labels: **BEWIESEN** · **WAHRSCHEINLICH** · **SPEKULATION** · **FEHLT**

---

## Quellen (diese Runde)

| Artefakt | Rolle |
|---|---|
| `docs/LUNA-HW-009_ARBITER_THROTTLE.md` | Phänomen Mac-USB (Service offen + Consumer gedrosselt); T1 Power-only gefordert |
| `evidence/runs/20260715_201912_G5_gatekeeper_hunt/CONCLUSION.md` | HostAttached allein ≠ AirPlay-tot; Browse vs Resolve |
| `evidence/runs/20260715_202450_G5b_matrix_timing/` | A/B Mac↔Power↔Mac; RTSP closed/open/closed **reproduzierbar** |
| `…/212244_coldboot_5` | Kaltboot Netzteil → RTSP sofort ok |
| `…/213428_coldboot_6` | Kaltboot Mac → RTSP sofort zu; Browse später weg |
| `…/214213_runtime_8_11` | mux/CD/Finder/NCM-Aktivität ändert Gate **nicht** |
| `…/215024_method_cd_ncm_gate` | :7000 zu auf WiFi **und** NCM fe80; Companion offen |
| `…/215409_method_ncm_flicker` | Host-NCM down/up ändert Gate **nicht** |
| `…/215857_matrix7_attach_consumer` | Attach während Consumer: RTSP→0 vor Browse→0 |

---

## Reverse Chain (Arbeitsdiagramm)

### Mermaid

```mermaid
flowchart LR
  A["USB Host enum\n0x12B0 · Mux+NCM\nsink=500"] --> B["? Zustandsvariable\nHostAttached / TrustedHost\nExternalConnected / ?"]
  B --> C["? Policy / Profil\norange Consumer-Drossel\nwired/Demo-Profil"]
  C --> D["AirPlay / AirTunes Stack\nResolve bleibt\nBrowse unterdrückt\nflags oft 0x180404"]
  D --> E["listen:7000 ABSENT\nECONNREFUSED WiFi+NCM\nCompanion/HAP bleiben"]
```

### ASCII

```
USB host enum (BootedOS 0x12B0, Composite Mux+2×NCM, Sink 500)
        │
        ▼
  ? state var  (HostAttached/TrustedHost/ExternalConnected bekannte Korrelate;
               einzelne Flag-Hypothese HostAttached⇒tot WIDERLEGT als Absolute — G5)
        │
        ▼
  ? policy / Profil  (WAHRSCHEINLICH geräteinterne Zustandsmaschine;
                     parallel Power/UI orange; NICHT Host-NCM-Link, NICHT mux/Finder idle)
        │
        ▼
  AirPlay stack   Resolve/TXT bleiben · Browse später weg · Companion/HAP offen
        │
        ▼
  listen(:7000) ABSENT   (RTSP closed auf WiFi <PRIVATE_IP> UND NCM fe80 — Gate transport-global)
```

**Zeitordnung (BEWIESEN, coldboot#6 + matrix#7):**  
`Mac-attach / USB enum` → **RTSP :7000 zu (früh)** → **Browse weg (verzögert, ~30–60+ s)** → Resolve bleibt.

---

## Fragen 1–8

### 1. Welche Software-Komponente trifft die **erste** Entscheidung?

| Label | Aussage |
|---|---|
| **BEWIESEN** | Die sichtbare Kette beginnt mit **USB-Host-Enumeration** am Mac (PID `0x12B0`, Composite, Sink 500) — nicht mit Finder/mux-Aktivität (#8–#11) und nicht mit Host-NCM-ifconfig (flicker). |
| **WAHRSCHEINLICH** | Erste *Policy*-Entscheidung sitzt **auf dem Pod** (Zustandsmaschine), nicht in einem einzelnen Mac-Host-Prozess (G5: kein Gatekeeper-Prozess belegt). |
| **SPEKULATION** | Konkreter Daemon (`mediaremoted` / AirTunes / audioaccessoryd / powerd) als Erstentscheider. |
| **FEHLT** | Device-seitiger Prozess/Launch-Job, der `listen(7000)` unterdrückt oder den Listener beendet — ohne Recovery/Shell auf dem Pod nicht direkt messbar. |

### 2. Welche **Zustandsvariable** ändert sich?

| Label | Aussage |
|---|---|
| **BEWIESEN** | Unter Mac-USB (Messungen): `HostAttached=true`, `TrustedHostAttached=true`, `ExternalConnected=true`, `UsbPowerSinkAllocation=500`, NCM ifaces da, CoreDevice `connected`. Power-only: USB=`none`, NCM=0, CD oft `available`. |
| **BEWIESEN** | `HostAttached` allein schaltet AirPlay **nicht** dauerhaft aus (G5: HostAttached true + Resolve OK). |
| **WAHRSCHEINLICH** | Zusammengesetzter Zustand „USB-Datenhost steckt / BootedOS enum“ triggert den Gate (kausal näher als einzelne Lockdown-Key). |
| **SPEKULATION** | Flag-Bit `0x100000` in AirPlay-TXT (`0x80404`→`0x180404`) = wired-Markierung (G5); in G5b oft **beide** Phasen `0x180404` → Bit ≠ Listener-Gate. |
| **FEHLT** | Lockdown-/Internal-Key, der **mit RTSP open/closed kovariiert** (HostAttached tut das nicht als Absolute); Time-series Lockdown während Attach. |

### 3. Welche **Dienste** reagieren?

| Label | Aussage |
|---|---|
| **BEWIESEN** | Consumer-AirPlay: **Browse** unterdrückt (nach Settle); **RTSP :7000** closed; **Resolve**/TXT oft weiter erreichbar. |
| **BEWIESEN** | Companion-Link + HAP TCP bleiben unter Mac-USB offen (auch NCM fe80). |
| **BEWIESEN** | CoreDevice paired/connected ändert Gate nicht (#9); NCM down ändert Gate nicht (flicker). |
| **WAHRSCHEINLICH** | Zwei Stufen im Stack: früher Listener-Gate, später Advertising/Browse-Gate (coldboot#6, matrix#7). |
| **FEHLT** | Welche Pod-Daemons den Listener droppen vs. mDNS annullieren. |

### 4. Wer startet den RTSP-Listener / startet ihn nicht?

| Label | Aussage |
|---|---|
| **BEWIESEN** | Unter Power-only / Kaltboot-Netzteil: Listener aktiv (`AirTunes/950.7.1`, RTSP 200). Unter Mac-USB: **kein** akzeptierendes `listen` auf :7000 (Refused auf WiFi + NCM). |
| **WAHRSCHEINLICH** | Mac-USB-Pfad **verhindert Start oder reißt Listener**, statt Firewall nur auf einem Interface. |
| **SPEKULATION** | AirTunes/mediaremote-Pfad prüft Wired/Host-Profil und skippt Bind. |
| **FEHLT** | Prozessname + LaunchDaemon-Plist auf Device. |

### 5. Wer beendet ihn / verhindert `listen()`?

| Label | Aussage |
|---|---|
| **BEWIESEN** | Effekt ist **schnell nach USB-Attach**: matrix#7 `02_attach_01` schon `rtsp_ok=0` bei noch `Browse=1`; coldboot#6 RTSP zu ab immediate sample. |
| **BEWIESEN** | Nicht verursacht durch: mux idle/active, CD-activity, Finder open/close, NCM used/unused (#8–#11), Host-NCM link down (flicker), soft CD-disrupt ohne Disconnect. |
| **WAHRSCHEINLICH** | Policy nach USB-Enum bindet **vor** Browse-Unterdrückung. |
| **FEHLT** | Ob close() eines laufenden Sockets vs. nie again listen() — bräuchte Gerätelog/ netstat (kein Zugang ohne invasive Mittel). |

### 6. Welche **LaunchDaemon / Framework / Runtime-Policy**?

| Label | Aussage |
|---|---|
| **BEWIESEN** | Host-Framework-Strings existieren (`mediaremoted`: `isUsingWiredEthernet`, `homepodDemoMode`) — **Wirkung auf diesen Pod nicht belegt** (G5). |
| **WAHRSCHEINLICH** | Interne „restricted / wired / demo“ Consumer-Policy gekoppelt an USB-Host+Power-Profil (HW-009 Phänomen). |
| **SPEKULATION** | Apple spezifiziert absichtliches „Service offen / Consumer gedrosselt“. |
| **FEHLT** | Konkrete LaunchDaemon-Identity, Entitlement, oder Runtime-Assertion auf audioOS. |

### 7. Reversibel oder dauerhaft?

| Label | Aussage |
|---|---|
| **BEWIESEN** | **Reversibel** ohne Recovery: Power-only → RTSP+Browse offen; Mac wieder → zu (G5b mac1/power/mac2b; coldboot#5 vs #6; matrix#7 power→attach). |
| **BEWIESEN** | Bleibt unter Mac-USB über Minuten/ Sampler stabil closed (runtime #8–#11, method CD). |
| **FEHLT** | Ob Soft-Methoden (ohne Kabel ziehen) den Listener wieder öffnen können. |

### 8. Softwareseitig beeinflussbar?

| Label | Aussage |
|---|---|
| **BEWIESEN** | Beeinflussbar durch **physikalischen Strom-/Host-Pfad**: USB-Datenhost weg (nur Netzteil) öffnet Listener. |
| **BEWIESEN** | Bisherige Soft-Hebel auf dem Host (mux/CD/Finder/NCM-ifconfig) **nicht** wirksam. |
| **WAHRSCHEINLICH** | Ohne Pod-Shell/Pairing-API kein softwareseitiger Toggle bekannt. |
| **SPEKULATION** | Unbekannte Lockdown-/devicectl-API könnte Profil umschalten. |
| **FEHLT** | Gezielter Soft-Hebel; ggf. Lockdown-Domain-Diff Mac vs Power (Power unplug nötig für Diff — optional Operator). |

---

## Zeitachse / Attach-Ordnung (konsolidiert)

| Ereignis | Beobachtung | Label | Quelle |
|---|---|---|---|
| Power-only | Browse=1, RTSP=1 | BEWIESEN | G5b power, coldboot#5, matrix#7 `01_power_consumer` |
| Mac attach t≈0–~30s | USB 0x12B0, CD connected, **RTSP=0**, Browse noch 1 | BEWIESEN | matrix#7 `02_attach_01/02`; coldboot#6 immediate |
| Mac attach t≈60s+ | Browse=0, RTSP=0, Resolve=1 | BEWIESEN | matrix#7 `02_attach_03+`; coldboot#6 settle |
| NCM fe80 :7000 | closed; Companion open | BEWIESEN | method_cd_ncm_gate |

**matrix#7 Status:** **ABGESCHLOSSEN** (`03_final`). Kernaussage **RTSP vor Browse** bestätigt (attach_01/02: RTSP=0 Browse=1; ab attach_03: beide 0).

---

## Was ausgeschlossen ist (für :7000-Gate)

| Faktor | Status |
|---|---|
| HostAttached allein als Absolute | **widerlegt** (G5) |
| mux / CoreDevice-Aktivität / Finder / NCM-Traffic | **nicht entscheidend** (#8–#11) |
| Host-NCM-Link up/down | **nicht entscheidend** (flicker) |
| Nur „falsches Interface“ (WiFi zu, NCM offen) | **widerlegt** (beide zu) |
| Dauerhafter Brick nach USB | **widerlegt** (reversibel Power-only) |

---

## Größte FEHLT-Lücke (nach Live-Messung + H-IPSW-1)

| Priorität | Lücke | Stand 2026-07-16 |
|---|---|---|
| **1** | Mac-USB → `enabled=0` | ✔ **IDENTIFIZIERT** (Mini): VBUS/SMC `ACSt`→`HPAInsufficientPower`→`enableAirPlay:` (1o+1p–1r Negativpfade + HW-008 ein Port). Live-Log-Bestätigung soft-BLOCKED ohne syslog-Tooling |
| **2** | Fremdhost vs Apple-Host | **BLOCKED** (keine HW) |
| **3** | Soft-Hebel ohne Kabel | negativ ausgeschöpft |

### H-IPSW-1b Kurz (2026-07-16)
- ✔ `isUsingWiredEthernet` = `MRDNetworkMonitor` ← `NWPathMonitor` / `.wiredEthernet` (nicht HostAttached)
- ✔ `homepodDemoMode` = `MRUserSettings` Ivar — Canned-Demo; ❌ kein USB in Accessor
- ⚠ `AirPlayReceiver.IsWiredLink` Property-Key vorhanden; Setter-Kette ❓
- Details: `evidence/runs/…/xref_1b/CONCLUSION.md`

---

## Live-Messung dieser Runde (Soft, kein Unplug)

### `tools/run_decision_chain_probe.sh`
- Neu: High-Res CSV + optional paralleles `usb_fast_poll`; Lockdown HostAttached Refresh.
- Live-Run: `evidence/runs/20260715_221106_decision_chain_probe_live/`
  - 3 Samples (~18s Abstand inkl. dns-sd): durchgängig `USB=0x12B0 sink=500 NCM=2/1 CD=connected`
  - `HostAttached=true` · `TrustedHostAttached=true` · `ExternalConnected=true`
  - `Browse=0` · `Resolve=1` · `flags=0x180404` · `RTSP wifi=0` · `RTSP ncm_fe80=0` · `companion_ncm=1`
  - (Sandbox-Lauf `…_220938_…` ungültig: mDNS/USB-ifaces kastriert — ignorieren)

### Lockdown domain sweep (`…_221107_lockdown_domain_macusb_extended/`)
| Domain | Ergebnis |
|---|---|
| (global) | HostAttached/TrustedHostAttached **true** (45 keys) |
| battery | ExternalConnected **true**, HasBattery false |
| wireless_lockdown | SupportsWifi true (4 keys) |
| software_behavior | NoWiFi false, Valid true (kein AirPlay-Gate-Signal) |
| airplay / power / network / wireless / audio / accessory / hub / media / home / developer / debug / lockdown | **status=OK, keys=0** |

**BEWIESEN (live):** Unter aktuell gestecktem Mac-USB koexistieren HostAttached=true und RTSP:7000 closed (WiFi+NCM); Companion auf NCM offen. Erweiterte Lockdown-Domänen liefern **keinen** zusätzlichen sichtbaren Policy-Schalter für AirPlay.

### matrix#7 — **fertig**
`evidence/runs/20260715_215857_matrix7_attach_consumer/` (`03_final` vorhanden)

| Phase | t (UTC) | Browse | RTSP |
|---|---|---|---|
| power_consumer | 20:03:20 | 1 | **1** |
| attach_01 | 20:05:32 | 1 | **0** |
| attach_02 | 20:06:02 | 1 | **0** |
| attach_03…final | 20:06:34→20:09:35 | **0** | **0** |

**BEWIESEN:** Auch bei Attach *während* Consumer-Betrieb: RTSP schließt **vor** Browse-Unterdrückung (~0–30s vs ~60s+).



---

## Fortschritt 2026-07-15 (abends)

### Matrix #7 DONE
Attach während Consumer: RTSP=0 ab attach_01; Browse=0 ab attach_03 (~62s). Bestätigt zweistufige Reaktion.

### Host-Framework-Scan (`evidence/runs/20260715_221325_host_framework_airplay_usb/`)
- **BEWIESEN:** Gesuchte Host-Daemons enthalten **keinen** `HostAttached`-Gate und **kein** Port-7000-Listen für den Pod.
- **BEWIESEN:** `/usr/libexec/airplayd` existiert auf dem Mac nicht — Receiver-Stack liegt auf audioOS.
- **BEWIESEN (1j):** HomePod-Receiver-Entry = **`tvairplayd`** → `AirPlayReceiverKit.startReceiverServer…` (`KeepAlive`); `airplayd` = Client/Browser, nur USB-Host-Match `0x12AD`/`0x12AE`.
- **WAHRSCHEINLICH:** Policy für Browse/RTSP sitzt **device-seitig** im Receiver-Stack (`AirPlayReceiver`/`Kit`), nicht im `airplayd`-USB-Launch.
- **FEHLT:** Extrahierbares AudioAccessory-IPSW (vorhandenes Image ~1,4GB ohne Central Directory).

### Nächste Messmethode
`tools/run_decision_chain_unplug_diff.sh` — High-Res Service+Lockdown+host log stream über Unplug→Power→Replug (füllt Kovarianz FEHLT #2).
Operator-Cues: `dc unplug` / `dc replug`.

### Unplug-Diff (`20260715_221854_decision_chain_unplug_diff`)
- Mac: flags=`0x180404` RTSP=0 · Power: flags=`0x5a0c04` RTSP=1 — **stärkste bisherige Kovarianz** für Listener-Gate
- Replug-Phase unvollständig (USB blieb none während Samples)


### Replug2 (`20260715_223213_decision_chain_replug2`)
- USB zurück `0x12B0`, NCM 2/1, CD connected, **RTSP=0**
- flags bleiben **`0x5a0c04`** (nicht zurück zu `0x180404`)
- **BEWIESEN:** flags kovariieren **nicht** zuverlässig mit RTSP; USB-Enum reicht als Trigger zum Schließen des Listeners


## G3 Official Update — post-update persistence (2026-07-15)

Run: `evidence/runs/20260715_224825_G3_update_escalation` (Finder **Update**, kein Restore).

| Check | before (`00_before`) | after (`01_after_update`) | post_mac_01..06 |
|---|---|---|---|
| ProductVersion / Build | 26.5 / 23L471 | 26.5 / 23L471 | (same session) |
| USB | 0x12B0 | 0x12B0 | 0x12B0 |
| AirPlay Browse / Resolve | 0 / 1 | 0 / 1 | 0 / 1 |
| flags | 0x5a0c04 | 0x5a0c04 | 0x5a0c04 |
| RTSP :7000 | **0** | **0** | **0** |

**BEWIESEN (Mac-USB, post-Update):** Offizielles Update auf bereits aktuellem Build ändert **nicht** den Mac-USB-Zustand: RTSP bleibt zu, Browse bleibt 0, flags bleiben `0x5a0c04`. Persistenz nach Update bestätigt für die Mac-Post-Matrix; Power-only / Re-Mac (`post_power` / `post_mac2`) noch ausstehend.

---

## Device-IPSW Konsolidierung (2026-07-16) — H-IPSW-1…1d

Full IPSW `AudioAccessory5,1` 26.5 / 23L471 (`evidence/runs/20260716_182847_H_IPSW1_full/`).

| Glied | Label | Befund |
|-------|-------|--------|
| Kernel USB/Power | **BEWIESEN** | `HostAttached` in **AppleUSBDeviceNCM** (Link Up/Down); `HasWiredEthernetLinkActive` = **TimeSync**-Key ❌≠Gate (1g/1h) |
| Receiver-Entry | **BEWIESEN** | `tvairplayd` → AirPlayReceiverKit (1j); `airplayd` ≠ :7000-Listener |
| Advertiser-Suppress | **BEWIESEN** API | `disableAdvertiser` / `_StopServers` / `APAdvertiserStop` in AirPlayReceiver (1k) |
| Listener-Stop Caller | **BEWIESEN** (1l) | `__StopServers` ← `IsAirPlayEnabled==0` (`__StartOrStopServersIfNeeded`) **oder** Control `"stopServer"` (Kit `stopReceiverServer` / Finalize) |
| `IsAirPlayEnabled` Writer | **BEWIESEN** (1l) | `sysInfo_updatePrefs`: APSSettings **`"enabled"`** + `MCProfileConnection.isAirPlayIncomingRequestsAllowed` → Notify `EnableAirPlayStatusChanged` |
| USB→Prefs-Brücke | **❌ HostAttached/NCM** · **✔ Power/SMC** (1o) | Writer=`-[SBSoundBoard enableAirPlay:]` via `HPAInsufficientPower`←AppleSMC `'ACSt'`; PBS `setEnabled:` ohne USB-Caller; HostAttached/NCM **kein** Code-Edge zum Writer |
| Policy-Kandidat | **SPEKULATION** abgeschwächt | `mediaremoted` besitzt Monitor ✔, aber **kein** anderer ObjC-Consumer von `isUsingWiredEthernet` im Dump (1i) |
| Lockdown HostAttached | **BEWIESEN** existiert | `liblockdown` `_kLockdownHostAttachedKey` — parallel, **nicht** in mediaremoted-Strings |
| Demo-Mode | **SPEKULATION** verworfen als Gate-Ursache | `homepodDemoMode` = Ivar/Canned-Demo, nicht HostAttached |
| AirPlay RTSP Impl | **BEWIESEN** | `AirPlayReceiver` · `listeningPort` / AirTunes — **ohne** HostAttached-Literale |
| Session Transport | **BEWIESEN** API | `NetTransportType` in `APReceiverRequestProcessorAirPlayCreate`; Logs „direct wired link“ / „P2P WiFi“ |
| `IsWiredLink` Writer | **BEWIESEN** | `-[APRKStreamRenderer setIsWiredLink:]` (Kit) |
| `ConnectedOverUSB` | **WAHRSCHEINLICH** Pairing-Flag | Cluster mit `BLEPaired`/`UserConnected` — **nicht** bewiesen als RTSP-Schalter |
| Consumer-DFU `0x1227` | **BEWIESEN** negativ | Soft + Finder-Restore (H-DFU-4) |

**Kette (aktualisiert, 1l):**

```
USB enum 0x12B0 → AppleUSBDeviceNCM HostAttached/LinkUp
  → ifnet → Network.InterfaceType.wiredEthernet
  → mediaremoted MRDNetworkMonitor (Sensor)
  → (? Prefs-Writer: HostAttached/NCM ❌ · SMC/InsufficientPower ✔ — 1o; Mac-USB bei Netzteil ❓)
  → sysInfo_updatePrefs → IsAirPlayEnabled
  → EnableAirPlayStatusChanged → __StartOrStopServersIfNeeded
  → IsAirPlayEnabled==0 → __StopServers → listeningPort/RTSP ABSENT

// parallel Session (nicht Gate):
APSIsDirectLinkInterface(AppleUSBNCMData) ← __HandleHTTPConnectionMessage

// parallel explizit:
tvairplayd → Kit stopReceiverServer → ServerControl("stopServer") → __StopServers
// parallel unrelated:
lockdown HostAttached | TimeSync HasWiredEthernetLinkActive | airplayd@0x12AD/AE
```

Details: `xref_1b`…`xref_1m/CONCLUSION.md`.
