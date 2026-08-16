# HomePod Research Tool — V2 / H-BOOT-009

Observation-only USB research platform.

## Build & flash

```bash
bash research_tool/scripts/build_uf2.sh
bash research_tool/scripts/flash_uf2.sh
```

Docs: `docs/H-BOOT-009_USB_HOST_BRINGUP.md` · Policy: `POLICY.md`

## Host bring-up (Phase 4)

1. Flash UF2 (native USB-C)  
2. Serial 115200 → Banner „Waiting for device…“  
3. Plug **stick / mouse / keyboard** into **PIO-USB** (not HomePod)  
4. Confirm VID/PID/Class/Configuration  
5. Only then HomePod on PIO-USB (observe only)

Keys: `b` banner · `j` JSON log · `d` text dump
