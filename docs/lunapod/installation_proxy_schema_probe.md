# installation_proxy — Schema-Probe (korrigiertes PackagePath)

**Generiert:** 2026-07-10T18:51:41Z
**Log:** `/Users/<USER>/Desktop/LunaPod_Export/logs/phase4/instproxy_schema_20260710_185138/schema_probe.stdout.txt`

| Case | Command | final_status | final_error | pages | alive |
|------|---------|--------------|-------------|-------|-------|
| `Install_PackagePath_only` | `Install` | (none) | MissingPackagePath | 1 | yes |
| `Install_PackagePath_full_media` | `Install` | (none) | MissingPackagePath | 1 | yes |
| `Install_PackagePath_plus_bundle` | `Install` | (none) | MissingPackagePath | 1 | yes |
| `Install_PackagePath_plus_system_type` | `Install` | (none) | MissingPackagePath | 1 | yes |
| `Install_wrong_PackagePath_in_ClientOptions` | `Install` | (none) | MissingPackagePath | 1 | yes |
| `Upgrade_PackagePath_only` | `Upgrade` | (none) | MissingPackagePath | 1 | yes |
| `Upgrade_PackagePath_plus_bundle` | `Upgrade` | (none) | MissingPackagePath | 1 | yes |
| `Uninstall_dummy_app` | `Uninstall` | Complete | (none) | 3 | yes |
| `Uninstall_existing_Music` | `Uninstall` | GeneratingApplicationMap | APIInternalError | 3 | yes |
| `Uninstall_existing_DiagnosticsService` | `Uninstall` | GeneratingApplicationMap | APIInternalError | 3 | yes |

## MissingPackagePath — Bedeutung

Top-Level-`PackagePath` war in allen Install-Fällen gesetzt; trotzdem `MissingPackagePath`.
Staged-Probe (`docs/installation_proxy_staged_probe.md`): Mit AFC-Datei in `PublicStaging/` folgt **`PackageExtractionFailed`** statt `MissingPackagePath`.

**Schluss:** `MissingPackagePath` = **Paketdatei am Gerätepfad fehlt**, nicht fehlender XML-Key.
