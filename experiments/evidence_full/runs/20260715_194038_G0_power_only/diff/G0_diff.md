# G0 Diff Power-only vs Mac-USB

## USB Host present
- Power-only: kein HomePod USB (erwartet)
- Mac-USB baseline/reconnect: idProduct 4784, Sink 500 (BEWIESEN in baseline)

## AirPlay <DEVICE_NAME> / AudioAccessory
### Power-only resolve:
1:Lookup <DEVICE_NAME>._airplay._tcp.local.
4:19:46:56.383  <DEVICE_NAME>\032(2)._airplay._tcp.local. can be reached at <DEVICE_NAME>-2.local.:7000 (interface 11)
5: acl=0 btaddr=<MAC_REDACTED> deviceid=<MAC_REDACTED> c=1 fex=AMp/StBrNTwQoS54 features=0x4A7FCA00,0x3C356BD0 flags=0x80404 gid=<UUID_REDACTED>+<UUID_REDACTED> igl=1 gcgl=1 model=AudioAccessory5,1 protovers=1.1 pi=<UUID_REDACTED> psi=<UUID_REDACTED> pk=24d15c8c6ae6a7dcb1e47054041b5fb6d9cd2fdee87ab93fb92dd2b3ba98ac13 srcvers=950.7.1 osvers=26.5 vv=1
### Mac baseline: kein WZ2 AirPlay (BEWIESEN)

## HAP HomePodSensor
### Power-only:
/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/20260715_194038_G0_power_only/steps/01_power_only/hap_resolve.txt:4:19:47:01.391  HomePodSensor\032138543._hap._tcp.local. can be reached at <DEVICE_NAME>-2.local.:60826 (interface 11)
/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/20260715_194038_G0_power_only/steps/01_power_only/mdns_hap.txt:5:19:46:40.360  Add        2  11 local.               _hap._tcp.           HomePodSensor 138543

## Companion <DEVICE_NAME>
### Power-only:
/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/20260715_194038_G0_power_only/steps/01_power_only/companion_resolve_wz2.txt:5: rpMac=2 rpHN=039e677087a5 rpFl=0x62792 rpHA=f231b8e13510 rpMd=AudioAccessory5,1 rpVr=715.2 rpAD=ed5d83a48e08 rpHI=9b03ec653ac0 rpBA=<MAC_REDACTED>
/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/20260715_194038_G0_power_only/steps/01_power_only/mdns_companion.txt:5:19:46:48.371  Add        3  11 local.               _companion-link._tcp. <DEVICE_NAME>
/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/20260715_194038_G0_power_only/steps/01_power_only/mdns_companion.txt:6:19:46:48.371  Add        3   1 local.               _companion-link._tcp. MacBook Air von <USER>
/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/20260715_194038_G0_power_only/steps/01_power_only/mdns_companion.txt:7:19:46:48.371  Add        3  11 local.               _companion-link._tcp. MacBook Air von <USER>
/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/20260715_194038_G0_power_only/steps/01_power_only/mdns_companion.txt:8:19:46:48.371  Add        3  11 local.               _companion-link._tcp. <DEVICE_NAME>
/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/20260715_194038_G0_power_only/steps/01_power_only/mdns_companion.txt:9:19:46:48.371  Add        2  11 local.               _companion-link._tcp. Samuel
