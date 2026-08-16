# installation_proxy — Validierungskette (HomePod mini / audioOS)

**Stand:** 2026-07-10  
**Gerät:** HomePod mini `AudioAccessory5,1` (<REDACTED_NAME>)  
**Log (Phase 3):** `logs/phase4/instproxy_inspection_20260710_192958/inspection.stdout.txt`  
**Voraussetzung:** Korrekter AFC-Upload (siehe `docs/afc_staging_integrity.md`)

---

## Kurzfassung

Auf audioOS mappt `installation_proxy` die meisten Install-Fehler auf **`Error=APIInternalError`**. Die eigentliche Ursache steht in **`ErrorDescription`** (IXErrorDomain / installd). Nur **`MissingBundleExecutable`** erscheint als eigener `Error`-String.

`MissingBundleIdentifier` und `PackageInspectionFailed` (bekannt aus MobileDevice-Strings) werden **nicht** als Top-Level-`Error` zurückgegeben — sie sind in IX-Fehlertexten eingebettet oder durch generische Meldungen ersetzt.

**Keine persistente Installation** in allen Probes (`FINAL_persisted_installs=0`).

---

## Pipeline (belegt)

```
Install(PackagePath)
  │
  ├─ Datei fehlt ───────────────────────────── MissingPackagePath
  │
  ├─ AFC korrupt (historisch) ──────────────── PackageExtractionFailed  [behoben]
  │
  ├─ Extract (ZIP → temp) ──────────────────── Status: ExtractingPackage
  │     IXPlaceholder / Payload-Layout
  │       ├─ kein Payload/*.app ────────────── IX Code 10 (in ErrorDescription)
  │       ├─ kein CFBundleIdentifier ───────── IX Code 13 „Missing bundle ID“
  │       └─ leere Bundle-ID ─────────────── IX Code 44
  │
  ├─ Inspect ───────────────────────────────── Status: InspectingPackage
  │     ├─ CFBundleExecutable-Key fehlt ──── Error: MissingBundleExecutable
  │     └─ Key da, Datei fehlt ───────────── APIInternalError + „missing its bundle executable“
  │
  └─ Preflight ───────────────────────────── Status: PreflightingApplication
        └─ Executable vorhanden (auch 0 B) ─ APIInternalError + „Failed to re-fetch bundle during preflight“
              (Signatur/Mach-O/Policy — ohne echtes Binary nicht passierbar)
```

---

## Error-Feld vs. ErrorDescription

| Case | `Error` (Top-Level) | `ErrorDescription` (Auszug) | Status-Kette |
|------|---------------------|----------------------------|--------------|
| Keine Datei am Pfad | `MissingPackagePath` | — | — |
| Kein Bundle-ID in Plist | `APIInternalError` | IX Code **13** Missing bundle ID | sofort |
| Leere Bundle-ID | `APIInternalError` | IX Code **44** empty string | sofort |
| Kein `Payload/*.app` | `APIInternalError` | IX Code **10** Failed to find ".app" | sofort |
| Kein `CFBundleExecutable`-Key | **`MissingBundleExecutable`** | missing or invalid CFBundleExecutable | Extract→Inspect |
| Key da, Datei fehlt | `APIInternalError` | missing its bundle executable … DummyExec | Extract→Inspect→**Preflight** |
| 0-Byte-Executable | `APIInternalError` | Failed to re-fetch bundle during preflight | →Preflight |
| iPhone-only / two apps / CodeSign-Hülle | `APIInternalError` | Failed to re-fetch bundle during preflight | →Preflight |
| Ungültiger Plist-Typ (Bundle-ID=int) | *(keine Antwort)* | recv timeout (Seite 0) | — |

---

## Mapping zu MobileDevice-Fehlernamen

| MobileDevice-String | Auf <REDACTED_NAME> sichtbar als |
|---------------------|--------------------------|
| `MissingBundleIdentifier` | `APIInternalError` + IX Code 13 / „Missing bundle ID“ |
| `PackageInspectionFailed` | **Nicht getriggert**; Strukturfehler → IX Code 10/13 oder Preflight-Abbruch |
| `MissingBundleExecutable` | **`MissingBundleExecutable`** (explizit) |
| `PackageExtractionFailed` | Nur bei korruptem AFC-Upload |

---

## Extraction-Varianten (.ipa / iTunesMetadata / SINF)

Nach AFC-Fix: alle Varianten mit gültigem `Payload/*.app` erreichen **Preflight** → `APIInternalError` („Failed to re-fetch bundle during preflight“). Metadaten-Hülle ändert die Kette nicht.

Log: `logs/phase4/instproxy_extraction_variants_20260710_192427/`

---

## Hinweise für Luna

1. **Install-Pipeline ist vollständig kartiert** bis Preflight — weiter ohne signiertes Mach-O nicht.
2. **DiagnosticsService** (`com.apple.DiagnosticsService`) ist über Browse/Lookup als System-App sichtbar — separater read-only Pfad (`installation_proxy_extended_probe`).
3. **Für Hardware-Zugriff** bleiben Lockdown, notification_proxy und mobile_image_mounter (Query-only) die relevanten offenen Türen — siehe `docs/open_doors_strategy.md`.

---

## Tools

| Tool | Zweck |
|------|--------|
| `installation_proxy_inspection_probe.c` | 21 Cases, volle Response-Keys + ErrorDescription |
| `installation_proxy_extraction_variant_probe.c` | IPA-Metadaten-Varianten |
| `afc_staging_integrity_probe.c` | Upload-Integrität |
| `run_installation_proxy_inspection_probe.sh` | Build + Live-Lauf + Doc |
