# AFC Staging — Integritätsprobe

**Generiert:** 2026-07-10T19:20:14Z
**Log:** `/Users/<USER>/Desktop/LunaPod_Export/logs/phase4/afc_integrity_20260710_192010/integrity.stdout.txt`
**Fixture:** `/Users/<USER>/Desktop/LunaPod_Export/tools/fixtures/extraction_variants/payload_itunes_sinf.zip`

## Host

- bytes: 1852
- sha256: `bb081b0ec77745bd3fdefa31a303ce01d0bbfe0644c8c6d840df2672b1d3b5d5`

## Gerät (AFC read-back)

local_path	/Users/<USER>/Desktop/LunaPod_Export/tools/fixtures/extraction_variants/payload_itunes_sinf.zip
remote_path	PublicStaging/com.luna.probe.integrity.check
local_bytes	1852
local_sha256	bb081b0ec77745bd3fdefa31a303ce01d0bbfe0644c8c6d840df2672b1d3b5d5
upload	ok
remote_st_size	1852
remote_bytes	1852
remote_sha256	bb081b0ec77745bd3fdefa31a303ce01d0bbfe0644c8c6d840df2672b1d3b5d5
local_prefix	504b03040a00000000002fa9ea5c0000
remote_prefix	504b03040a00000000002fa9ea5c0000
integrity	PASS	bit_exact
install_error	APIInternalError
FINAL_device_alive	yes

## Schlussfolgerung

Upload **bitgenau** (SHA256 `bb081b0e…` = `bb081b0e…`, Prefix `504b0304` = ZIP magic).

**Ursache der früheren `PackageExtractionFailed`-Flut:** unser AFC-Upload schickte ein zweites AFC-DATA-Paket statt Raw-Bytes — die Datei auf dem Gerät enthielt `CFA6LPAA`-Header statt `PK\x03\x04`.

**Nach Upload-Fix:** Install erreicht `CreatingStagingDirectory` → `ExtractingPackage` → `InspectingPackage` → Fehler u.a. `MissingBundleExecutable` / `APIInternalError` (kein Extract-Fehler mehr).
