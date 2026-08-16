# installation_proxy — Inspection-Probe (Payload/*.app, kein Mach-O)

**Generiert:** 2026-07-10T19:30:06Z
**Log:** `/Users/<USER>/Desktop/LunaPod_Export/logs/phase4/instproxy_inspection_20260710_192958/inspection.stdout.txt`

Fixtures: entpackbare ZIPs mit `Payload/com.luna.probe.inspection.app/`, ohne Binärdatei, ohne Signatur.

| Case | final_error | final_status | persisted | status_chain |
|------|-------------|--------------|-----------|--------------|
| `no_bundle_id_no_client` | APIInternalError | (none) | no |  |
| `no_bundle_id_with_client` | APIInternalError | (none) | no |  |
| `empty_bundle_id` | Error | (none) | no |  |
| `no_exec_key` | Bundle | InspectingPackage | no | CreatingStagingDirectory,ExtractingPackage,InspectingPackage |
| `no_executable` | com.luna.probe.inspection.app | PreflightingApplication | no | CreatingStagingDirectory,ExtractingPackage,InspectingPackage,PreflightingApplication |
| `malformed_plist` | APIInternalError | (none) | no |  |
| `not_dot_app` | Error | (none) | no |  |
| `resources_folder` | APIInternalError | (none) | no |  |
| `no_payload_dir` | Error | (none) | no |  |
| `empty_app` | APIInternalError | (none) | no |  |
| `appletvos_no_exec` | Bundle | InspectingPackage | no | CreatingStagingDirectory,ExtractingPackage,InspectingPackage |
| `zero_byte_exec` | Failed | PreflightingApplication | no | CreatingStagingDirectory,ExtractingPackage,InspectingPackage,PreflightingApplication |
| `bundle_id_integer` | (none) | (none) | no |  |
| `no_bundle_id_user_noclient` | APIInternalError | (none) | no |  |
| `no_bundle_id_reachable` | APIInternalError | (none) | no |  |
| `bundle_id_mismatch` | Failed | PreflightingApplication | no | CreatingStagingDirectory,ExtractingPackage,InspectingPackage,PreflightingApplication |
| `iphone_only_platform` | Failed | PreflightingApplication | no | CreatingStagingDirectory,ExtractingPackage,InspectingPackage,PreflightingApplication |
| `exec_is_directory` | Failed | PreflightingApplication | no | CreatingStagingDirectory,ExtractingPackage,InspectingPackage,PreflightingApplication |
| `two_apps_payload` | Failed | PreflightingApplication | no | CreatingStagingDirectory,ExtractingPackage,InspectingPackage,PreflightingApplication |
| `codesign_folder` | Failed | PreflightingApplication | no | CreatingStagingDirectory,ExtractingPackage,InspectingPackage,PreflightingApplication |
| `uid_family_iphone` | Failed | PreflightingApplication | no | CreatingStagingDirectory,ExtractingPackage,InspectingPackage,PreflightingApplication |

## Status-Kette (Auszug)

response_Error	APIInternalError
response_ErrorDescription	Error Domain=IXErrorDomain Code=13 "Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.lBUxuD/Extracted/Payload/com.luna.probe.inspection.app" UserInfo={NSLocalizedDescription=Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.lBUxuD/Extracted/Payload/com.luna.probe.inspection.app, FunctionName=+[IXPlaceholder _placeholderForBundle:client:withParent:installType:metadata:placeholderType:mayBeDeltaPackage:isFromSerializedPlaceholder:location:error:], SourceFileLine=777, NSLocalizedFailureReason=Missing bundle ID.}
final_error	APIInternalError
response_Error	APIInternalError
response_ErrorDescription	Error Domain=IXErrorDomain Code=13 "Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.KQzGXT/Extracted/Payload/com.luna.probe.inspection.app" UserInfo={NSLocalizedDescription=Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.KQzGXT/Extracted/Payload/com.luna.probe.inspection.app, FunctionName=+[IXPlaceholder _placeholderForBundle:client:withParent:installType:metadata:placeholderType:mayBeDeltaPackage:isFromSerializedPlaceholder:location:error:], SourceFileLine=777, NSLocalizedFailureReason=Missing bundle ID.}
final_error	APIInternalError
response_Error	APIInternalError
response_ErrorDescription	Error Domain=IXErrorDomain Code=44 "Bundle identifier is an empty string, which is not allowed" UserInfo={NSLocalizedDescription=Bundle identifier is an empty string, which is not allowed, FunctionName=+[IXPlaceholder _placeholderForBundle:client:withParent:installType:metadata:placeholderType:mayBeDeltaPackage:isFromSerializedPlaceholder:location:error:], SourceFileLine=787, NSLocalizedFailureReason=Invalid bundle identifier.}
final_error	APIInternalError
final_error_description	Error Domain=IXErrorDomain Code=44 "Bundle identifier is an empty string, which is not allowed" UserInfo={NSLocalizedDescription=Bundle identifier is an empty string, which is not allowed, FunctionName=+[IXPlaceholder _placeholderForBundle:client:withParent:installType:metadata:placeholderType:mayBeDeltaPackage:isFromSerializedPlaceholder:location:error:], SourceFileLine=787, NSLocalizedFailureReason=Invalid bundle identifier.}
response_Status	CreatingStagingDirectory
response_Status	ExtractingPackage
response_Status	InspectingPackage
response_Error	MissingBundleExecutable
response_ErrorDescription	Bundle at path /var/installd/Library/Caches/com.apple.mobile.installd.staging/temp.4g1YhP/extracted/Payload/com.luna.probe.inspection.app has missing or invalid CFBundleExecutable in its Info.plist
final_error	MissingBundleExecutable
final_error_description	Bundle at path /var/installd/Library/Caches/com.apple.mobile.installd.staging/temp.4g1YhP/extracted/Payload/com.luna.probe.inspection.app has missing or invalid CFBundleExecutable in its Info.plist
response_Status	CreatingStagingDirectory
response_Status	ExtractingPackage
response_Status	InspectingPackage
response_Status	PreflightingApplication
response_Error	APIInternalError
response_ErrorDescription	com.luna.probe.inspection.app is missing its bundle executable. Please check your build settings to make sure that a bundle executable is produced at the path "com.luna.probe.inspection.app/DummyExec".
final_error	APIInternalError
final_error_description	com.luna.probe.inspection.app is missing its bundle executable. Please check your build settings to make sure that a bundle executable is produced at the path "com.luna.probe.inspection.app/DummyExec".
response_Error	APIInternalError
response_ErrorDescription	Error Domain=IXErrorDomain Code=13 "Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.9sx8fX/Extracted/Payload/com.luna.probe.inspection.app" UserInfo={NSLocalizedDescription=Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.9sx8fX/Extracted/Payload/com.luna.probe.inspection.app, FunctionName=+[IXPlaceholder _placeholderForBundle:client:withParent:installType:metadata:placeholderType:mayBeDeltaPackage:isFromSerializedPlaceholder:location:error:], SourceFileLine=777, NSLocalizedFailureReason=Missing bundle ID.}
final_error	APIInternalError
response_Error	APIInternalError
response_ErrorDescription	Error Domain=IXErrorDomain Code=10 "Failed to find a ".app" inside the extracted contents at /private/var/tmp/com.apple.appinstall.temp/temp.6YxlKD/Extracted/Payload" UserInfo={NSLocalizedDescription=Failed to find a ".app" inside the extracted contents at /private/var/tmp/com.apple.appinstall.temp/temp.6YxlKD/Extracted/Payload, FunctionName=IXAppURLFromExtractedPayloadDir, SourceFileLine=112, NSLocalizedFailureReason=File not found.}
final_error	APIInternalError
final_error_description	Error Domain=IXErrorDomain Code=10 "Failed to find a ".app" inside the extracted contents at /private/var/tmp/com.apple.appinstall.temp/temp.6YxlKD/Extracted/Payload" UserInfo={NSLocalizedDescription=Failed to find a ".app" inside the extracted contents at /private/var/tmp/com.apple.appinstall.temp/temp.6YxlKD/Extracted/Payload, FunctionName=IXAppURLFromExtractedPayloadDir, SourceFileLine=112, NSLocalizedFailureReason=File not found.}
response_Error	APIInternalError
response_ErrorDescription	Error Domain=IXErrorDomain Code=13 "Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.QdGuY9/Extracted/Payload/com.luna.probe.inspection.app" UserInfo={NSLocalizedDescription=Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.QdGuY9/Extracted/Payload/com.luna.probe.inspection.app, FunctionName=+[IXPlaceholder _placeholderForBundle:client:withParent:installType:metadata:placeholderType:mayBeDeltaPackage:isFromSerializedPlaceholder:location:error:], SourceFileLine=777, NSLocalizedFailureReason=Missing bundle ID.}
final_error	APIInternalError
response_Error	APIInternalError
response_ErrorDescription	Error Domain=IXErrorDomain Code=13 "Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.4DfYBU/Extracted" UserInfo={NSLocalizedDescription=Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.4DfYBU/Extracted, FunctionName=+[IXPlaceholder _placeholderForBundle:client:withParent:installType:metadata:placeholderType:mayBeDeltaPackage:isFromSerializedPlaceholder:location:error:], SourceFileLine=777, NSLocalizedFailureReason=Missing bundle ID.}
final_error	APIInternalError
final_error_description	Error Domain=IXErrorDomain Code=13 "Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.4DfYBU/Extracted" UserInfo={NSLocalizedDescription=Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.4DfYBU/Extracted, FunctionName=+[IXPlaceholder _placeholderForBundle:client:withParent:installType:metadata:placeholderType:mayBeDeltaPackage:isFromSerializedPlaceholder:location:error:], SourceFileLine=777, NSLocalizedFailureReason=Missing bundle ID.}
response_Error	APIInternalError
response_ErrorDescription	Error Domain=IXErrorDomain Code=13 "Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.G73cGT/Extracted/Payload/com.luna.probe.inspection.app" UserInfo={NSLocalizedDescription=Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.G73cGT/Extracted/Payload/com.luna.probe.inspection.app, FunctionName=+[IXPlaceholder _placeholderForBundle:client:withParent:installType:metadata:placeholderType:mayBeDeltaPackage:isFromSerializedPlaceholder:location:error:], SourceFileLine=777, NSLocalizedFailureReason=Missing bundle ID.}
final_error	APIInternalError
response_Status	CreatingStagingDirectory
response_Status	ExtractingPackage
response_Status	InspectingPackage
response_Error	MissingBundleExecutable
response_ErrorDescription	Bundle at path /var/installd/Library/Caches/com.apple.mobile.installd.staging/temp.oYd2PX/extracted/Payload/com.luna.probe.inspection.app has missing or invalid CFBundleExecutable in its Info.plist
final_error	MissingBundleExecutable
final_error_description	Bundle at path /var/installd/Library/Caches/com.apple.mobile.installd.staging/temp.oYd2PX/extracted/Payload/com.luna.probe.inspection.app has missing or invalid CFBundleExecutable in its Info.plist
response_Status	CreatingStagingDirectory
response_Status	ExtractingPackage
response_Status	InspectingPackage
response_Status	PreflightingApplication
response_Error	APIInternalError
response_ErrorDescription	Failed to re-fetch bundle during preflight
final_error	APIInternalError
final_error_description	Failed to re-fetch bundle during preflight
final_error	(none)
response_Error	APIInternalError
response_ErrorDescription	Error Domain=IXErrorDomain Code=13 "Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.PkBy5f/Extracted/Payload/com.luna.probe.inspection.app" UserInfo={NSLocalizedDescription=Failed to get bundle ID from /private/var/tmp/com.apple.appinstall.temp/temp.PkBy5f/Extracted/Payload/com.luna.probe.inspection.app, FunctionName=+[IXPlaceholder _placeholderForBundle:client:withParent:installType:metadata:placeholderType:mayBeDeltaPackage:isFromSerializedPlaceholder:location:error:], SourceFileLine=777, NSLocalizedFailureReason=Missing bundle ID.}

## Interpretation (Phase 2, AFC-fix)

Nach korrektem AFC-Upload: Extract + Inspect laufen. Ziel-Fehler: `MissingBundleIdentifier`, `PackageInspectionFailed`, `MissingBundleExecutable`.

**Keine persistente Installation** (`browse_has_target=no`).

browse_before	no
browse_after	no
FINAL_persisted_installs	0
FINAL_device_alive	yes
