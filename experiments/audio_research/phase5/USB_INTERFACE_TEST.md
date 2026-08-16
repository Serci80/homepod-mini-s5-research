# Phase 5 — USB Interface / Audio Class Test

**Test-ID:** HOMEPOD-AUDIO-001-USB-IFACE  
**Datum:** 2026-07-12  
**Mode:** read-only  
**No SecureStart / no Recovery / no Restore**

## Preconditions

| Check | Result |
|-------|--------|
| USB Product | HomePod |
| idProduct | `4784` = **`0x12B0`** (BootedOS) |
| CoreDevice (prior) | connected (no DDI) |

## Method

1. `ioreg -p IOUSB -l` / `ioreg -r -c IOUSBHostDevice -l`
2. `system_profiler SPAudioDataType`
3. Global ioreg scan for `AppleUSBAudio` / `IOAudioEngine` linked to HomePod

## Observed USB interfaces (HomePod@00100000)

| IF | Name | bInterfaceClass | Meaning |
|----|------|-----------------|---------|
| 0 | Apple USB Multiplexor | **255** | Vendor Specific (usbmux/Lockdown) |
| 1 | NCM Control | **2** | CDC Communications |
| 2 | NCM Data | **10** | CDC Data |
| 3 | NCM Control | **2** | CDC Communications (2nd) |
| 4 | NCM Data | **10** | CDC Data (2nd) |

## Audio-specific results

| Probe | Result |
|-------|--------|
| `bInterfaceClass = 1` (USB Audio) | **not observed** |
| Interface name containing Audio/Mic/Speaker | **not observed** |
| `AppleUSBAudio` / `IOAudioEngine` for HomePod | **not observed** |
| `SPAudioDataType` lists HomePod | **no** (only Mac built-in + Teams virtual) |

## Interpretation

On BootedOS USB (`0x12B0`), the HomePod exposes **Multiplexor + dual NCM** only.  
There is **no USB Audio class interface** in this live capture.

This does **not** prove the device has no microphone hardware.  
It **does** show that the **USB BootedOS function set currently enumerated by the host does not include a USB-Audio device/interface**.

## Evidence

`evidence/usb_audio_iface_20260712_164529/`
- `interface_summary.txt`
- `iousbhost_filtered.txt`
- `spaudio_raw.txt` / `spaudio_homepod_hits.txt`
- `audio_class_hits.txt` → `NO_AUDIO_CLASS_HITS`
