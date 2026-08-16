# USB/Syslog-Tooling (Live)

**Stand:** 2026-07-16

## Installiert ✔

| Paket | Ort | Version |
|-------|-----|---------|
| **pymobiledevice3** | `.venv_mobile/` | **9.36.0** |

**venv:** `/Users/<USER>/Desktop/HomePod_Recovery_Research/.venv_mobile`  
`tools/env_mobile.sh` ist bash+zsh-tauglich (Fix: leeres `BASH_SOURCE` unter zsh zeigte fälschlich auf `~/Desktop/.venv_mobile`).

```bash
cd ~/Desktop/HomePod_Recovery_Research
source tools/env_mobile.sh
# erwartet: python/pymobiledevice3 unter .../HomePod_Recovery_Research/.venv_mobile/bin/

pymobiledevice3 usbmux list   # im normalen Terminal (nicht Agent-Sandbox)

# Live-Syslog (InsufficientPower / AirPlay)
pymobiledevice3 syslog live --udid <REDACTED_DEVICE_ID> 2>&1 | \
  rg -i 'insufficientPower|AirPlay enabled|Prefs changed|Starting HTTP server|Listening on port'
```

`idevicesyslog` ist **nicht nötig** — `pymobiledevice3 syslog live` ersetzt es.

## libimobiledevice (brew) — noch offen

`brew install libimobiledevice` schlägt fehl: `/opt/homebrew` ist für den Agent-Prozess nicht beschreibbar (auch mit elevated perms).

**Einmalig im normalen Terminal (außerhalb Cursor):**

```bash
sudo chown -R "$(whoami)" /opt/homebrew /Users/<USER>/Library/Logs/Homebrew
brew install libimobiledevice
# danach: ideviceinfo, idevicesyslog, …
```

## Syslog auf audioOS 26 (HomePod)

`usbmux list` reicht nicht. `syslog live` ohne Tunnel kann **0 Zeilen** liefern (nur urllib3-Warnung) — typisch, wenn `os_trace_relay` über klassisches Lockdown nicht streamt.

**Probe (Terminal):**
```bash
cd ~/Desktop/HomePod_Recovery_Research
./tools/homepod_syslog_probe.sh
```

**Manuell — Reihenfolge:**
```bash
source tools/env_mobile.sh
export PYTHONWARNINGS=ignore
UDID=<REDACTED_DEVICE_ID>

# 1) Legacy-Relay
pymobiledevice3 syslog live-old --udid "$UDID"

# 2) Userspace-Tunnel (kein sudo; audioOS 17+/26)
pymobiledevice3 syslog live --udid "$UDID" --userspace

# 3) Falls 2 scheitert: privilegierten Tunnel in anderem Fenster
#    sudo pymobiledevice3 remote start-tunnel
#    pymobiledevice3 syslog live --tunnel
```

Filter erst **nachdem** Rohzeilen kommen:
```bash
pymobiledevice3 syslog live --udid "$UDID" --userspace \
  --match-insensitive insufficientPower \
  --match-insensitive 'AirPlay enabled'
```

