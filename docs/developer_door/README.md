# HomePod Developer Door Research

## Research Summary

**Device:** HomePod mini / `AudioAccessory5,1` / `B520AP`

**OS:** 26.5 / `23L471`

**Transport paths:**
- USB BootedOS
- Lockdown pairing
- CoreDevice wired tunnel
- `mobile_image_mounter` service connection (Mux SecureStart)

**Confirmed:**
- SecureStart succeeds
- `QueryDeveloperModeStatus = true`
- `LookupImage` returns `Status=Complete` and `ImageSignature`
- `ddiServicesAvailable = false`
- matching host-side AudioAccessory DDI is missing
- Recovery entry through `AMDeviceEnterRecovery` is confirmed

**Not proven:**
- Developer image mounted
- Developer services enabled
- usable DDI for AudioAccessory5,1
- software recovery exit without Restore
- Sleep/Wake control
- USB audio enumeration (not captured in this repository)

USB audio enumeration was not captured in this repository and remains untested here.

**Primary blocker:**  
No compatible host-side AudioAccessory DDI variant; MissingVariant `0xe800010f`.

### Audit matrices

- [CLAIM_MATRIX.md](docs/CLAIM_MATRIX.md)
- [REPRODUCTION_MATRIX.md](docs/REPRODUCTION_MATRIX.md)
- [ERROR_CODE_REGISTER.md](docs/ERROR_CODE_REGISTER.md)
- [NEGATIVE_RESULTS.md](docs/NEGATIVE_RESULTS.md)
- [evidence/INDEX.md](evidence/INDEX.md)


Vollständige lokale Dokumentation der **Developer-/Image-Mounter-Spur** am eigenen HomePod mini
(`AudioAccessory5,1` / `B520AP`).

## Ziel

Den belegten Pfad nachvollziehbar machen:

USB / CoreDevice / Service Connection → `mobile_image_mounter` → DeveloperModeStatus → LookupImage → mögliche nachgelagerte Developer-Dienste

**Eigene Hardware · nur lokale Forschung · keine neuen Gerätetests in diesem Export.**

## Kernstatus

| Bereich | Status |
|---------|--------|
| USB BootedOS | bestätigt |
| CoreDevice Pairing | bestätigt |
| Wired Tunnel | bestätigt |
| mobile_image_mounter erreichbar | bestätigt |
| DeveloperModeStatus=true | bestätigt |
| LookupImage Developer=Complete | bestätigt (Lookup-Antwort) |
| Developer Image tatsächlich gemountet | **offen** (nicht gleichzusetzen mit Lookup=Complete) |
| Developer Services nutzbar (`ddiServicesAvailable`) | **nicht bestätigt** — belegt als `false` / „not enabled“ |
| Recovery Entry | bestätigt (separater Forschungsstrang) |
| Recovery Exit ohne Restore | nicht bestätigt |

## Bestätigter Verbindungspfad (kurz)

```
HomePod USB-C (BootedOS PID 0x12B0)
  → usbmuxd / MobileDevice
  → AMDeviceConnect + AMDeviceStartSession
  → AMDeviceSecureStartService(com.apple.mobile.mobile_image_mounter) RC=0
  → XML-Plist Queries (QueryDeveloperModeStatus, LookupImage, …)
```

Parallel (CoreDevice-Ebene):

```
CoreDevice paired + wired tunnel
  → developerModeStatus: enabled
  → ddiServicesAvailable: false
  → Capability enableddiservices gelistet, DDI-Services nicht aktiv
```

## Wichtige Trennung

| Stufe | Bewertung |
|-------|-----------|
| A Developer Mode enabled | **bestätigt** |
| B Developer Image bekannt (Lookup + ImageSignature) | **bestätigt** als Lookup-Ergebnis |
| C Personalization-Daten abrufbar (Nonce/Identifiers) | **bestätigt** für Query; Manifest teils Fehler |
| D Developer Image aktiv gemountet | **offen** — `Status=Complete` ≠ Mount-Beweis |
| E Developer Services verfügbar | **widerlegt / negativ belegt** (`ddiServicesAvailable: false`) |

## Sicherheitsgrenzen

- Kein MountImage / UnmountImage / RollPersonalizationNonce in diesem Dokumentationslauf
- Kein Restore/Update
- Keine neuen Befehle an das Gerät durch diesen Export
- `evidence/raw/` und `PRIVATE_NOTES.md` nicht für Git

## Struktur

- `docs/` — 13 Kapitel
- `evidence/raw/` + `evidence/redacted/`
- `source/` — C-/Shell-Quellen
- `diagrams/` — Pfad / Service-Tree / State-Flow
