# H-BOOT-004 — Kurz-Kommandozettel (USB-Zustand)

Siehe Vollreferenz: `docs/H-BOOT-004_USB_STATE_REFERENCE.md`

```bash
source /Users/<USER>/Desktop/HomePod_Recovery_Research/tools/env_mobile.sh

# PID
python3 - <<'PY'
import subprocess, re
out = subprocess.check_output(["ioreg","-p","IOUSB","-l","-w0"], text=True, errors="replace")
for b in re.split(r"\+-o\s+", out):
    mvid = re.search(r'"idVendor"\s*=\s*(\d+)', b)
    if not mvid or int(mvid.group(1)) != 0x05AC: continue
    mpid = re.search(r'"idProduct"\s*=\s*(\d+)', b)
    mprod = re.search(r'"USB Product Name"\s*=\s*"([^"]*)"', b)
    pid = int(mpid.group(1)) if mpid else -1
    print(f"0x{pid:04X}  {mprod.group(1) if mprod else '?'}")
PY

# BootedOS
pymobiledevice3 usbmux list
xcrun devicectl list devices

# Recovery
irecovery -q
```

| PID | Name |
|-----|------|
| `0x12B0` | BootedOS |
| `0x1281` | Recovery |
| `0x12AC` | RestoreOS |
| `0x1227` | SecureROM DFU — **nicht bestätigt** |
