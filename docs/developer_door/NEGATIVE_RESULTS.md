# Negative Results

| # | Versuch | Ziel | Ergebnis | Bedeutung | Nicht zulässige Schlussfolgerung | Evidence |
|---|---------|------|----------|-----------|----------------------------------|----------|
| 1 | Interpret LookupImage `Complete` as mount | Prove image mounted | Only Lookup keys Status+ImageSignature | Query finished successfully | “DDI is mounted” | MIM query/extended/sweep redacted logs; `docs/05_DEVELOPER_IMAGE_STATUS.md` |
| 2 | Equate Developer Mode with DDI services | Services usable | `developerModeStatus=enabled` but `ddiServicesAvailable=false` | Mode flag ≠ service plane | “enabled means debugstack up” | `homepod_details.json`; ddiServices TXT |
| 3 | Use host tvOS_DDI for AudioAccessory5,1 | Enable DDI | MissingVariant `0xe800010f` | Wrong/missing host variant | “HomePod cannot use DDI” | host_ddi_verdict; timeline; failed attempts |
| 4 | Find AudioAccessory DDI on host | Locate input | `TOOLS_OK_INPUT_MISSING` | Tools present, Apple input absent locally | “DDI does not exist anywhere” | `host_ddi_verdict.txt` |
| 5 | Check ddiServicesAvailable | Expect true after Lookup | Remains `false` | Second plane off | “Lookup failed” | details JSON/TXT |
| 6 | SecureStart expected DDI RSD daemons | Start debug/apps/fileservices | `0xe8000003` | Daemons not exposed | “Mux broken” | ddi_service_map / discovery |
| 7 | QueryPersonalizationManifest | Fetch manifest | InternalError Invalid ImageSignature | Manifest path blocked | “Nonce path broken” (Nonce OK) | extended probe |
| 8 | ReceiveBytes probe | Full upload | Ack/errors only | Handshake ≠ install | “Image installed” | receivebytes md |
| 9 | exit_recovery_once | Leave Recovery without Restore | RC=0, stayed Recovery | Success code insufficient | “Reboot API broken always” | exit_recovery_failed_redacted |
|10 | irecovery setenv/saveenv/reboot/go/-n | BootedOS | Stayed Recovery | Same class of failure | “irecovery never talks to device” | exit_recovery_failed_redacted |
|11 | USB Audio interface | Audio device via USB | No archived SPAudio positive hit in this repo | Claim unsupported here | Strong global claim without log | Claim NOT TESTED IN THIS REPOSITORY in matrix; no local audio evidence file |
|12 | Sleep/Wake via notification post | Sleep/Wake control | Capability listed; no name; no successful post | No proven path | “Capability means Sleep works” | `docs/10_FAILED_ATTEMPTS.md`; capabilities docs |
