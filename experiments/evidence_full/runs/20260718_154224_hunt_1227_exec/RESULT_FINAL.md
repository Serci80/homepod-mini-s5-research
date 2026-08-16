# FINAL 1227 HUNT

## PutIntoDFU
PROBE_START	put_into_dfu_from_recovery
MRE_DYLIB_PRESENT	no
MREPutIntoDFU_DLSYM	NULL
RegisterForNotifications	1
MATCH	product=AudioAccessory5,1	state=4	usb_pid=0x12B0	ecid=<YOUR_ECID>	chip=0x8006	board=0x22
SENDING	AMRestorableDevicePutIntoDFU
AMRestorableDevicePutIntoDFU	0x00000000	kAMDSuccess
PUT_INTO_DFU_SENT	yes
PUT_INTO_DFU_RC	0x00000000
AFTER	state=4	usb_pid=0x12B0
PROBE_END	rc=0x00000000

## USB changes
2026-07-18T13:48:10Z None -> 0x12B0

## DFU file
none

## final USB
0x12B0	HomePod
