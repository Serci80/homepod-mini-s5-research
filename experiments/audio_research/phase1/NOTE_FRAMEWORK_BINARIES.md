# Note: MediaRemote / CoreCapture binaries

On this host, `MediaRemote.framework/.../MediaRemote` and `CoreCapture.framework/.../CoreCapture`
are not present as on-disk Mach-O (dyld shared cache). Service names were taken from:

- LaunchDaemon plists (`com.apple.corecaptured.plist`, `com.apple.mediaremoted.plist`)
- MobileDevice strings (on-disk binary)
- Prior remotectl dumpstate / lockdown archives
