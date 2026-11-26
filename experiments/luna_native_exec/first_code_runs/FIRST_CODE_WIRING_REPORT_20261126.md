# FIRST CODE — Verdrahtung (2026-11-26)

## Drei aussichtsreichste Kombinationen (Belegbasis)

| Rang | Kombination | Fehlende Fähigkeit | Voraussetzungen (vorhanden) |
|------|-------------|-------------------|-----------------------------|
| **1** | `FileService.TEMPORARY` + `spawn_executable` | Eigenes Mach-O starten ohne LS-Install | Staging roundtrip **ok** |
| **2** | `SoundBoard` Launch + `DYLD_INSERT_LIBRARIES` | Eigener Code im Prozesskontext | CoreDevice Launch **ok**, Dylib bauen/sign |
| **3** | `devicectl install` (frische Bundle-ID) + `launch_application` | LS-Record + Start | DDI-Services, signiertes App-Bundle |

**Nicht gewählt (keine neue Fähigkeit ohne erfüllte Vorstufe):** IX erneut messen; LLDB/debugserver (Handshake tot); audioOS-TSS ohne Ticket.

## Zyklus: `first_code_exec_bridge.py` (Kombination 1+2)

| Schritt | Ergebnis | Stufe |
|---------|----------|-------|
| Staging Dylib + LunaProbe + Marker nach `/private/var/tmp/com.apple.CoreDevice/...` | **ok** | A |
| `spawn_executable(staged LunaProbe)` | **ActionError 5** — identisch zu Systempfaden | **B:** Staging **entkräftet nicht** Spawn-Policy |
| `launch SoundBoard` + `DYLD_INSERT_LIBRARIES` + Marker-Env | Launch **ok**, Marker-Datei **leer** | **B:** Kein nachweisbarer Dylib-Load (AMFI/Env-Strip) |
| `FIRST_CODE_EXECUTION` | **NEIN** | — |

Artefakt: `exec_bridge_20261126_141840.json`

## Zyklus: frische Bundle-ID (Kombination 3)

| Schritt | Ergebnis | Stufe |
|---------|----------|-------|
| `prepare_tvos_probe_app` → `com.luna.exec.bridge01` | signiert + embedded profile | A |
| `devicectl device install app` | **0xe800800d** / `ApplicationVerificationFailed` (kein IX-Handler-5) | **B:** Pfad erreicht **MI-Verifier**, blockiert bei **Profil/Platform** — nicht IX-Stuck |

## Abgrenzung IX vs Install (ohne neue IX-Schleife)

- `processwatch01` + devicectl: **IXRemoteErrorDomain 5** (bekannte Bundle-Historie).
- `com.luna.exec.bridge01`: **Profil-Gate** — anderer Mechanismus, gleiches Ziel (kein LS).

## FIRST CODE

**Status: NEIN.** Kein eigener Prozess, kein Dylib-Marker.

## Strategie (→ `FEASIBILITY_DECISION_20261126.md`)

InstallRoot / Profil-Varianten / IX-Schema: **zurückgestellt**. Stufe C nur nach neuer Voraussetzung (tvOS-Profil, echte AA-DDI-Cryptex, oder neuer Mechanismus mit Beleg).