# OTA-Nachrichten & Update-Ankündigungen — HomePod mini

**Stand:** 2026-07-12  
**Gerät:** `AudioAccessory5,1` · Build-Ziel aktuell **26.5 / 23L471**  
**Ziel dieser Spur:** Welche **OTA-/Update-Ankündigungen** akzeptiert der HomePod, und **wie reagiert** er (State, Domains, Notifications, Netzwerk) — **ohne** gefälschte Firmwares zu flashen und ohne Exploits.

---

## 1. Forschungsfrage

> Welche Nachrichten/Ankündigungen (Apple-Server, Home-App, Lockdown, MobileAsset, Host-Restore) nimmt der HomePod mini an, und welche beobachtbare Reaktion folgt?

**Nicht-Ziele (vorerst):** gefälschte Update-Zips installieren, MITM mit Fake-Assets, Unsigned-Payloads, erzwungenes Downgrade.

---

## 2. Bekannte Kanäle (Stand Inventar)

| Kanal | Was wir wissen | Beobachtbare Reaktion | Stufe |
|-------|----------------|----------------------|-------|
| **A. Full IPSW / Finder / AMP** | Host lädt IPSW, AuthInstall, Recovery→RestoreOS→BootedOS | USB-PID `12B0→1281→12AC→12B0`; AMP-Logs | **[OK]** mehrfach |
| **B. Lockdown-Domain `com.apple.mobile.software_update`** | Domain existiert, GetValue → **`{}` (0 Keys)** in allen Phase-4-Sweeps | Keine Keys = keine Ankündigung über dieses Domain-GetValue | **[OK]** leer |
| **C. Lockdown `com.apple.mobile.software_behavior`** | Flags (`NoWiFi`, `Valid`, …) — **kein** Update-Catalog | Behavior-Flags, nicht OTA-Announce | **[OK]** |
| **D. MobileAsset `com_apple_MobileAsset_SoftwareUpdate`** | Öffentliche Delta-Zips für AudioAccessory5,1 (ipsw.me OTA-API, **1038** Assets) | Gerät würde Asset pullen (nicht lokal beobachtet) | **[OK]** CDN existiert |
| **E. Home-App / HomeKit Hub** | UI „Softwareupdate“; Pfad nicht RE’d | LED/Neustart/OS-Bump | **[~]** |
| **F. notification_proxy** | Catalog ohne Update-spezifische Events bisher | rename/reboot Events belegt | **[~]** |
| **G. mesu.apple.com Roh-Catalog** | Root oft **403** ohne Client-Headers | — | **[~]** |

### Wichtiger Befund: OTA-Deltas vs. 26.x

| Typ | Quelle | Befund für `AudioAccessory5,1` |
|-----|--------|--------------------------------|
| **Full Restore IPSW** | api.ipsw.me device | **50** Builds; neueste **26.5 / 23L471 signed=true** |
| **MobileAsset OTA Zips** | api.ipsw.me `?type=ota` | **1038** Assets; Versionen wie `9.9.18.x` / Builds **`22*`** |
| **OTA Builds `23*` / Version `26.*`** | dieselbe API | **0 Treffer** (Stand 2026-07-12) |

**Interpretation [~]:** Für die aktuelle Generation (**audioOS 26 / Build 23L…**) scheint der öffentlich indexierte Pfad vor allem **Full Restore** (Finder/Home/AMP) zu sein. Klassische **MobileAsset-Delta-OTAs** in der ipsw.me-Liste enden in der **18.x / 22\***-Ära. Ob Apple intern andere AssetTypes für 26.x nutzt, ist **offen**.

URL-Muster Delta-OTA (historisch):

```text
https://updates.cdn-apple.com/.../patches/.../com_apple_MobileAsset_SoftwareUpdate/<hash>.zip
```

---

## 3. Was der Pod „akzeptiert“ — Arbeitshypothesen

| ID | Hypothese | Testbar wie? |
|----|-----------|--------------|
| H-OTA1 | Ankündigungen laufen **nicht** über Lockdown-GetValue `software_update` (Domain bleibt leer) | Live-Requery nach Home-App „Nach Update suchen“ |
| H-OTA2 | Home-App → Apple-Cloud → Gerät; Mac sieht nur Nebenwirkungen (Reboot, Version) | Diff ProductVersion/Build vor/nach |
| H-OTA3 | USB-„Aktualisieren“ = Host-gesteuerter Restore, **keine** Geräte-OTA-Nachricht | AMP-Logs (bereits belegt) |
| H-OTA4 | Delta-MobileAsset nur wenn Prerequisite-Build passt und Asset **signed** | Nur Metadaten; **kein** Flash ohne Freigabe |
| H-OTA5 | Gefälschte/unsigned Ankündigungen werden abgelehnt (TSS/Personalization) | Nur beobachten, nicht selbst fälschen |

---

## 4. Experiment-Matrix (sicher → riskanter)

### Phase 0 — Baseline (jetzt / sobald USB wieder `available`)

| # | Aktion | Erwartung | Artefakt |
|---|--------|-----------|----------|
| 0.1 | USB verbinden, BootedOS `0x12B0` | paired | ioreg / devicectl |
| 0.2 | GetValue `com.apple.mobile.software_update` | `{}` oder neue Keys | plist+json |
| 0.3 | Global keys: ProductVersion, BuildVersion, ProductType | 26.5 / 23L471 | lockdown |
| 0.4 | AirPlay TXT `osvers`/`srcvers` | 26.5 / 950.7.1 | dns-sd -L |
| 0.5 | notification_proxy 60 s idle | 0 Events | observe log |

### Phase 1 — Nur Ankündigung beobachten (kein Install)

| # | Aktion | Erwartung | Artefakt |
|---|--------|-----------|----------|
| 1.1 | Home-App: HomePod → Softwareupdate → **suchen** (nicht installieren) | ggf. UI „aktuell“ / „verfügbar“ | Screenshot + Zeitstempel |
| 1.2 | Parallel: Lockdown-Requery software_update + software_behavior | Diff Keys | before/after plist |
| 1.3 | Parallel: notification observe 120 s | Events? | log |
| 1.4 | Optional: `log stream` Host nur lesen (Home/AMP) | Cloud-Check-URLs | unified redacted |

### Phase 2 — Metadaten-Analyse (kein Geräte-Schreib)

| # | Aktion | Erwartung | Artefakt |
|---|--------|-----------|----------|
| 2.1 | OTA-Asset-Liste archivieren (ipsw.me) | JSON | `exports/ota_catalog_…` |
| 2.2 | Full-Restore-Liste archivieren | JSON | dasselbe |
| 2.3 | Ein **historisches** Asset-Zip nur **Header/Info.plist** lesen (Range), kein Transfer zum Pod | AssetType, SupportedDevices, PrerequisiteBuild | `exports/ota_asset_meta_…` |
| 2.4 | Host-Frameworks strings: MiniSoftwareUpdate / MobileAsset | Hinweis AssetType-Namen für 26.x | txt dump |

### Phase 3 — Host-gesteuertes Update (nur mit User-OK)

| # | Aktion | Erwartung | Risiko |
|---|--------|-----------|--------|
| 3.1 | Finder „Aktualisieren“ wenn neuer Build signed | bekannte Restore-Kette | mittel (wie 2026-07-12) |
| 3.2 | Home-App Update installieren | Reboot + Version | mittel |

### Explizit **nicht** in dieser Spur

- MITM mit Fake-`SoftwareUpdate`-Zips  
- Unsigned Assets an den Pod pushen  
- Prerequisite umgehen / Downgrade erzwingen  
- OTA als DFU-Ersatz missbrauchen  

---

## 5. Akzeptanzkriterien (was „akzeptiert“ heißt)

| Signal | Bedeutung |
|--------|-----------|
| Lockdown-Domain bekommt Keys | Gerät/Host spiegelt Update-State nach Lockdown |
| notification_proxy Event | Soft-Ankündigung lokal relayed |
| `ProductVersion`/`BuildVersion` ändert sich | Update wirklich angewendet |
| Nur UI in Home-App, Domains leer | Ankündigung **außerhalb** Lockdown (Cloud/HomeKit) |
| USB-Restore-Trace ohne Domain-Änderung | Host-Pfad, keine Geräte-OTA-Nachricht |

---

## 6. Aktueller Geräte-/Messstatus

| Check | 2026-07-12 ~15:32 |
|-------|-------------------|
| CoreDevice | **`unavailable`** — Live-Lockdown-OTA-Baseline **blockiert** |
| WLAN Mini | zuletzt `<PRIVATE_IP>` / AirPlay „<DEVICE_NAME>“ |
| software_update Archiv (2026-07-10) | `{}` |

**Nächster Operator-Schritt:** USB anschließen → Phase 0 ausführen.

---

## 7. Archiv-Quellen (bereits im Repo)

- `logs/phase4/**/com_apple_mobile_software_update*.json` → durchgängig `{}`
- `logs/phase4/**/com_apple_mobile_software_behavior*.json` → Behavior-Flags
- `exports/recovery_trace_20260711_142207/` → Host SoftwareUpdate/MobileAsset während **Finder-Restore**
- `docs/IPSW_ANALYSIS.md` → Full-Restore-Bundle, nicht Delta-OTA
- `docs/CHATGPT_PROJECT_STATUS.md` §3.6 — OTA bisher „nicht tief RE’d“

---

## 8. Kurzfazit für die Spur

1. **Lockdown allein zeigt keine OTA-Ankündigung** (leere Domain).  
2. **Öffentliche Delta-OTAs** existieren historisch als `com_apple_MobileAsset_SoftwareUpdate`, aber **nicht** (indexiert) für Build **23L/26.x**.  
3. **Aktueller Update-Pfad 26.x** ist stark **Host/Full-Restore** (Finder/AMP) und vermutlich **Home-App/Cloud** — beides messbar über Version/Trace, nicht über `software_update`-Keys.  
4. Forschung startet mit **Phase 0+1** (lesen/beobachten), sobald USB wieder da ist.

---

## 9. Befehls-Skizze Phase 0 (wenn Gerät available)

```bash
# Beispiel — konkrete Runner folgen tools/lockdown_getvalue_live bzw. domain sweep
OUT=exports/ota_announce_baseline_$(date +%Y%m%d_%H%M%S)
mkdir -p "$OUT"
# GetValue domains + global version keys → $OUT
# dns-sd -L "<DEVICE_NAME>" _airplay._tcp local. → $OUT/airplay_txt.txt
# notification observe 60s → $OUT/notif.txt
```

---

## 10. TEST-001 — OTA Live Baseline (Passiv) · 2026-07-12 ~15:57

**Rahmen:** nur WLAN, kein USB · Rohdaten: `exports/ota_test001_baseline_20260712_155717/`  
**Vergleich:** Snapshot `homepod_network_probe_20260712_145408`

### Neu / Diff (nur Abweichungen)

| Feld | Vorher (~14:56) | TEST-001 (~15:58) |
|------|-----------------|-------------------|
| AirPlay-Host | `<DEVICE_NAME>-F434F0779F9A.local` | **`<DEVICE_NAME>-2.local`** (beide → `<PRIVATE_IP>`) |
| `btaddr` | `62:37:92:…` | rotiert (`57:13:0B:…`) — kein Firmware-Signal |
| `gid` | UUID-Paar A | UUID-Paar B — rotiert |
| Companion `rpHN`/`rpHA`/`rpBA`/… | Set A | Set B — ephemer |
| HAP TCP `65204` | offen (nmap-Zeit) | in Known-Port-Check **closed** (dyn. HAP-Port) |

### Unverändert (OTA-relevant)

- Dienste: AirPlay, RAOP, Companion, HAP `HomePodSensor 138543` — **keine neuen Typen**
- `model=AudioAccessory5,1` · `osvers=26.5` · `srcvers=950.7.1` · `features`/`flags`/`deviceid`
- IP `<PRIVATE_IP>` · MAC `<MAC_ADDRESS>`
- Ports 5000/7000/7100/62078/49152/49153/853 weiterhin offen

### Verdict TEST-001

**Keine OTA-Hinweise.** Nur Hostname-Alias + Privacy/ephemere TXT-Rotation. Test abgebrochen → nächstes Experiment.

## 11. TEST-002 — Idle Outbound (Passiv) · 2026-07-12 ~16:04

**Rahmen:** nur beobachten · Filter `host <PRIVATE_IP>` · kein MITM/TLS-Rewrite · Capture gestoppt.  
**Artefakte:** `exports/ota_test002_idle_20260712_160327/` (`capture.pcap`, `RESULT.txt`)

### Sichtbar (13 Frames, ≈16:04–16:12 lokal)

| Ziel | Port | Häufigkeit | Art |
|------|------|------------|-----|
| `224.0.0.251` | 5353 | 9 | mDNS multicast |
| `<PRIVATE_IP>` (dieses Mac) | 5353 | 1 | mDNS unicast Companion-PTR |
| ARP who-has `.82` | — | 1 | LAN |

**Kein** unicast-DNS `:53`, **kein** Internet-Ziel, **keine** Apple-/CDN-/SoftwareUpdate-/MobileAsset-Verbindung in dieser Capture.

### Limitation

Sibling-WLAN sieht HomePod→Internet-Unicast typischerweise nicht (AP-Isolation / 802.11 Pairwise). Für echte Idle-Egress: Router-Log / SPAN.

### Verdict TEST-002

**Keine Cloud-OTA-Signale beobachtbar** vom Mac aus. Nur bekannte Bonjour-Idle-Aktivität (`model=B520AP`). Capture **STOPPED**.
