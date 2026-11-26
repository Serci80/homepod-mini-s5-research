# FIRST CODE — harte Grenzen & offene Pforte (2026-11-26)

**FIRST CODE EXECUTION:** **NEIN**

## Blocker-Hierarchie (neu verifiziert)

| Rang | Gate | Status | Konsequenz |
|------|------|--------|------------|
| **1** | **Apple Developer Portal** — UDID als **„iPod“** | **BEWIESEN** (User + Xcode) | Kein tvOS-Profil; Xcode: *no devices from which to generate profile* auch mit `-allowProvisioningDeviceRegistration` |
| **2** | **Installd / IX** | **BEWIESEN** | `0xe800800d` bei iOS-Wildcard auf tvOS-Metadaten-Bundle |
| **3** | **installroot / spawn / DYLD** | **BEWIESEN policy** | ActionError 5, `configuration` Dict, kein DarwinUp ohne signierten Root |
| **4** | **Mac USB usbliter8** | **Architektur** | `raw_token_data` ≠ libusb (Pico-Pfad entfällt laut Auftrag) |

**Schluss:** Ohne Zusatzhardware führt nur **Pfad 1** zuverlässig zu signiertem Code auf dem Gerät. Technische Umgehung von Installd ohne Profil ist am Bench **nicht** aufgetreten.

---

## installroot — neue Erkenntnis

Quelle: gemountete tvOS-DDI (`dtappserviced`):

- Felder: `rootPoint`, `pathOnRemoteDevice` **oder** Host-Pfad, `configuration` (**NSDictionary**, nicht String)
- DarwinUp / `registerRootContentForBundles` — **nicht** Ersatz für normale App-Signatur
- `listroots`: **ActionError 5** auf AudioAccessory5,1 trotz Feature-Flag
- Artefakt: `installroot_host_20261126.json`

---

## Freigabe-Anfrage (reversibel, kein Flash)

**Portal-Korrektur:** Gerät `00008006-001C83020C03402E` im Developer Account **entfernen** und als **Apple TV / tvOS** neu anlegen (nicht iPod).

Danach automatisch:

```bash
python3 experiments/luna_native_exec/first_code_autonomous_tracker.py
```

Pipeline: tvOS-Profil → Device-Build → `devicectl install` → `launch_application` → Prozessnachweis.

**Ohne diese Freigabe** bleibt FIRST CODE an Gate 1 hängen — nicht an fehlenden Experimenten.

---

## Werkzeuge (Mission)

- `first_code_autonomous_tracker.py` — End-to-End bis FIRST CODE
- `installroot_host_probe.py` — Root-Install-Schema
- `provision_stage_probe.py` — jetzt mit `--allow-device-registration`
- `no_pico_runs/NO_PICO_FIRST_CODE_REPORT.md`