# Internal DFU Probe RESULT v2

PROBE_START	internal_dfu_probe
MRE_PRESENT	no
MREPutIntoDFU	NULL
MREAstrisCreateConnection	NULL
EnableExtraDFUDevices	skipped_abi_unsafe
RestorableRegister	1
AMDeviceSubscribe	0
AMDEVICE	<YOUR_UDID>
Connect	0x00000000	kAMDSuccess
StartSession	0x00000000	kAMDSuccess
SENDING	EnterRecovery
EnterRecovery	0x00000000	kAMDSuccess
RESTORABLE	product=AudioAccessory5,1	state=2	usb_pid=0x1281	ecid=<YOUR_ECID>
SWDName	NULL
CopyDFUModeDevice	0x0
GetDFUModeDevice	0x0
SENDING	PutIntoDFU
PutIntoDFU	0x00000000	kAMDSuccess
AFTER	state=2	usb_pid=0x1281
CopyDFUModeDevice_after	0x0
GetDFUModeDevice_after	0x0
SWDName_after	NULL
PROBE_END

## USB
2026-07-18T13:53:38Z None -> 0x12B0
2026-07-18T13:53:42Z 0x12B0 -> none
2026-07-18T13:53:47Z none -> 0x1281
2026-07-18T13:53:57Z 0x1281 -> none

## DFU
none

## final USB
