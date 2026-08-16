# CONCLUSION G3 escalation

See REASON.md and service_timeline.csv.

## Diff brief
Compare 00_before vs 01_after vs post_mac/post_power for rtsp_ok and flags.

## CSV
label,utc,usb_pid,sink,cd_state,ncm_ifaces,ncm_ioreg,airplay_browse,airplay_resolve,airplay_flags,raop_browse,raop_resolve,raop_sf,companion_resolve,companion_port,hap_resolve,hap_port,rtsp_ok
00_before_update,2026-07-15T20:48:25Z,0x12B0,500,connected,2,1,0,1,0x5a0c04,0,1,0x5a0c04,1,49153,1,63200,0
during_20,2026-07-15T20:50:45Z,0x12B0,500,connected,2,1,0,1,0x5a0c04,0,1,0x5a0c04,1,49153,1,63200,0
during_40,2026-07-15T20:52:47Z,0x12B0,500,connected,2,1,0,1,0x5a0c04,0,1,0x5a0c04,1,49153,1,63200,0
01_after_update,2026-07-15T21:02:43Z,0x12B0,500,none,2,1,0,1,0x5a0c04,0,1,0x5a0c04,1,49153,1,63200,0
post_mac_01,2026-07-15T21:03:39Z,0x12B0,500,none,2,1,0,1,0x5a0c04,0,1,0x5a0c04,1,49153,1,63200,0
post_mac_02,2026-07-15T21:04:14Z,0x12B0,500,none,2,1,0,1,0x5a0c04,0,1,0x5a0c04,1,49153,1,63200,0
post_mac_03,2026-07-15T21:04:49Z,0x12B0,500,none,2,1,0,1,0x5a0c04,0,1,0x5a0c04,1,49153,1,63200,0
post_mac_04,2026-07-15T21:05:25Z,0x12B0,500,none,2,1,0,1,0x5a0c04,0,1,0x5a0c04,1,49153,1,63200,0
post_mac_05,2026-07-15T21:06:00Z,0x12B0,500,none,2,1,0,1,0x5a0c04,0,1,0x5a0c04,1,49153,1,63200,0
post_mac_06,2026-07-15T21:06:36Z,0x12B0,500,none,2,1,0,1,0x5a0c04,0,1,0x5a0c04,1,49153,1,63200,0

