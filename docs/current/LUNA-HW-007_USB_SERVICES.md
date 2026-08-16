# LUNA-HW-007 – USB Hardware-Control Deep Dive (Evidenz)

**Gerät:** <DEVICE_NAME> · AudioAccessory5,1 · B520AP · 26.5/23L471 · paired · DevMode on · **kein DDI**  
**Constraint:** kein Restore/Flash/Reset/Unpair · Manus HomePod unversehrt  
**Capture:** `evidence/luna_hw007/` · TS in `raw/LATEST_TS.txt`

USB-HID/USB-Audio: abgeschlossen (nicht erneut). Fokus = vermittelte Dienstekette.

---

## Phase 1 – Service-Inventar (live + prior)

### CoreDevice / Tunnel
| Signal | Befund |
|---|---|
| Transport | wired USB + NCM + CoreDevice-Tunnel `fd33:d626:c7e4::1` (`utun5`) |
| `ddiServicesAvailable` | **false** |
| DDI-Mount | **FAIL** `0xe800010f` MissingVariant · `boardID:34` · `chipID:32774` (0x8006) · image=`tvOS_DDI` |
| process list / displays / authListing / sysdiagnose | benötigen DDI-Enable → **blockiert** |
| lockState | **OK** read-only: passcodeRequired=false, unlockedSinceBoot=true |

### RSD ncm-1 (en12) – sichtbare Services
- `com.apple.internal.dt.coredevice.untrusted.tunnelservice`
- `com.apple.mobile.lockdown.remote.untrusted`
- `com.apple.mobile.insecure_notification_proxy(.remote|.shim.remote)`
- `com.apple.osanalytics.logTransfer` / `logRelay` (local)

### Tunnel (utun5) – relevante *gelistete* Shims (start ≠ freigegeben)
u.a. `diagnostics_relay`, `iosdiagnostics.relay`, `syslog_relay`, `os_trace_relay`, `sysdiagnose.remote`, `file_relay`, `pcapd`, `notification_proxy`, `companion_proxy`, `afc`, `MCInstall`, `image_mounter` — praktisch erst nach DDI.

### Prior SecureStart (Developer-Door, bestätigt)
| Service | Ergebnis |
|---|---|
| notification_proxy / insecure_notification_proxy / heartbeat / house_arrest / file_relay / mobile_image_mounter | Start **0**, oft 0 Byte recv |
| logTransfer / many RSD | **0xe8000003** |
| DDI debug services | **FAIL** |

### Lockdown Domains (Audio Research)
| Domain | Ergebnis |
|---|---|
| `com.apple.mobile.audio` | OK, **keys=0** |
| audio/siri/voice Domains | leer / kein Mic-Stream |

---

## Phase 2 – Frameworks (Host)

- `AudioAccessoryServices.framework` existiert (Shared-Cache, kein extrahiertes Binary lokal).
- `audioaccessoryd` läuft auf dem Mac.
- `homed` / `mediaremoted` / `AirPlayXPCHelper` aktiv.
- MobileDevice service-ID-Strings: Standard-Lockdown/AFC/… — **keine** LED/Touch/HDC/Factory-Test-Service-IDs als öffentliche `com.apple.mobile.*Hardware*`-Namen extrahiert.
- Keine Belege für offenen Factory-„SpeakerTest/LEDTest“-Endpoint ohne Entitlement/DDI.

---

## Phase 3 – Logs

**Nicht ausgeführt** bis DDI/logRelay-Pfad steht: `process list` und voller Geräte-Logstream sind DDI-blockiert.  
Host-prozesse (`audioaccessoryd`, `homed`, `mediaremoted`) sind Orakel-Kandidaten für spätere Korrelation bei Nutzer-Gesten.

---

## Phase 4 – NCM / mDNS (lokal)

| Dienst | Instanz | Hinweis |
|---|---|---|
| `_hap._tcp` | **HomePodSensor 138543** | Temp/Feuchte-Proxy · Port **54164** |
| `_airplay._tcp` / `_raop._tcp` | <DEVICE_NAME> | Lautsprecher-Pfad (Wi‑Fi if11 + ggf. weiter) |
| `_companion-link._tcp` | <DEVICE_NAME> | **en13 (if21)** · `rpMd=AudioAccessory5,1` · Port **49153** |

### Praxis: HAP TCP über USB-NCM
`connect()` erfolgreich auf:
- **en12 (if20)** und **en13 (if21)** → `<DEVICE_NAME>-2.local:54164`
- zusätzlich WLAN/LAN

**Payload:** bewusst **kein** HAP-Pairing/Write — nur TCP-Beweis. Sensor-Characteristics laufen über HomeKit-Pairing (`homed`).

---

## Phase 5 – Diagnostik / Factory

| Pfad | Status |
|---|---|
| Personalized DDI AudioAccessory5,1 (board 34 / chip 32774) | **fehlt auf Host** |
| `diagnostics_relay` / `iosdiagnostics` / sysdiagnose | im Tunnel **gelistet**, Start/Nutz → DDI-Fehler |
| Factory/Acoustic strings als nutzbarer Dienst | **nicht** als startbarer paired Endpoint belegt |

Kleinste fehlende Baustein: **DDI-Variant** für B520AP → dann RSD debug/diagnostics/file/process/log.

---

## Phase 6 – Ein harmloser Praxisnachweis

| Versuch | Aktion | Wirkung | Risiko |
|---|---|---|---|
| **HAP TCP über en12/en13** | `connect` Port 54164, kein HAP-Write | TCP Accepted | vernachlässigbar |
| AirPlay-Testton | **nicht** ausgelöst (Host-UI/Route nötig; optional später) | — | gering, bewusst ausgelassen |
| Sensorwert-CHAR read | erfordert HomeKit Session | — | pending über `homed`/Home-App |

---

## Ergebnis je Komponente

### LED
- **Pfad:** ? → audioOS UI-Daemon (intern) — **kein** Host-USB-Dienst gefunden
- **Status:** 🔴 kein vermittelbarer Steuerpfad ohne DDI/Entitlement
- **Barriere:** kein LED-Service in Lockdown/RSD; keine dokumentierte Notification gepostet

### Lautsprecher
- **Pfad (korrigiert 20260715_183432):** HomePod wirbt **kein** `_airplay`/`_raop`.  
  „<DEVICE_NAME>“ AirPlay = **AppleTV14,1** (Verwechslung). Companion :49153 über NCM = TCP OK, kein Amp.
- **Status:** 🔴 aktuell kein HomePod-AirPlay; 🟡 Companion/MediaRemote als Restkandidat
- **Barriere:** kein USB-PCM; kein advertisiertes HomePod-AirPlay im USB-versorgten Zustand  
- Details: `docs/LUNA-HW-007_PATH_MATRIX.md`

### Mikrofone
- **Pfad:** keiner für Capture über Lockdown/CoreDevice
- **Status:** 🔴
- **Barriere:** leere `mobile.audio`-Domain; kein Mic-Service; DDI fehlt für tiefere Diagnose

### Touch
- **Pfad:** intern audioOS; Host kein Event-Stream
- **Status:** 🔴 über USB-Dienste
- **Barriere:** kein Touch-HID/RSD-Channel ohne DDI/Instrumente

### Sensoren (Temp/Feuchte)
- **Pfad:** USB → NCM → **HAP `HomePodSensor`** → (HomeKit/`homed`) → HDC2010 via S5  
- **Status:** 🟡 TCP über NCM **bewiesen**; Characteristic-Wert nicht in diesem Lauf ausgelesen
- **Barriere:** HAP-Verschlüsselung/Pairing (legitim über Home) — nicht DIY-Lockdown
- **Nächster Schritt:** Read-only Charakteristik über bestehende Home-App/`homed`-Session (kein neues Pairing)

### Umgebungslicht / Diagnose-Amp
- **Status:** 🔴
- **Barriere:** kein Endpoint; DDI/diagnostics fehlt

---

## Abschlussfragen

1. **Vermittelter USB-Pfad?**  
   **JA, eingeschränkt:** HAP-Sensor-Dienst über **NCM**; Companion-Link über NCM; AirPlay/RAOP über Netzwerk (nicht Amp-USB). Kein LED/Mic/Touch-Host-Dienst.

2. **Praktisch kontrolliert/ausgelesen?**  
   In diesem Lauf: **HAP-TCP-Erreichbarkeit** der Sensor-Instanz über USB-NCM. Kein LED/Mic/Touch. Lautsprecher nur als AirPlay-Fähigkeit dokumentiert (kein Ton abgespielt).

3. **Interne Kontrolle?**  
   LED/Touch/Amp/Mic: audioOS-Prozesse auf dem Gerät (S5). Host sieht das über mediäre Stacks (HomeKit, AirPlay, ggf. Companion) — nicht als Raw-Bus.

4. **Letzte Barriere je Komponente:** siehe Tabelle oben; **gemeinsam dominant = fehlende AudioAccessory-DDI-Variant (0xe800010f)**.

5. **Geschlossene reversible Luna-Anbindung über USB?**  
   **TEILWEISE** — Sensoren via HAP/NCM realistisch; Audio via AirPlay (nicht USB-PCM); LED/Touch/Mic über USB-Dienste derzeit **NEIN** ohne Apple-DDI/ entitlements.

---

## Nächster kleinster Schritt (sicher)
1. Home-App: Temp/Feuchte von „<DEVICE_NAME>“ ablesen und Screenshot/Log (User)  
2. Optional: **ein** kurzer AirPlay-Testton (User bestätigt)  
3. Kein DDI-Hack; warten/suchen auf **offizielle** Personalized DDI für B520AP falls jemals veröffentlicht
