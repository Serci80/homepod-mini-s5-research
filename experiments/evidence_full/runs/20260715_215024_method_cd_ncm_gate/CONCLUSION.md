# CONCLUSION method_cd_ncm_gate

run=/Users/<USER>/Desktop/HomePod_Recovery_Research/evidence/runs/20260715_215024_method_cd_ncm_gate

## Aggregates
cd_states_seen=connected
cd_watch_states=connected
rtsp_ok_seen=0
ncm_open7000_v4=False
ncm_open7000_fe80=False
ncm_rtsp_ok=False
cd_never_disconnected=True
ncm_companion_open_fe80_and_169254=True

## Labels
- BEWIESEN: Unter Mac-USB BootedOS bleibt WiFi-Browse=0 und RTSP_ok=0 über Baseline+NCM-Probe+CD-Watch (Gate unverändert).
- BEWIESEN: :7000 auf fe80%en12 und fe80%en13 (Peer) ist CLOSED/REFUSED — nicht OPEN (tcp_rtsp_ncm_fe80.txt).
- BEWIESEN: Companion :49152/:49153 auf denselben NCM-fe80-Peers und <PRIVATE_IP> sind OPEN (NCM-IP-Pfad lebt; nur :7000 zu).
- BEWIESEN: WiFi <PRIVATE_IP>:7000 ebenfalls CLOSED/REFUSED — Gate ist nicht NCM-spezifisch „anders offen“.
- BEWIESEN: Kein RTSP_OK über NCM-Pfad.
- BEWIESEN: CoreDevice blieb in allen 12 Watch-Samples + Probes `connected`; soft disrupt ohne Effekt.
- WAHRSCHEINLICH: Echter CD-Disconnect braucht härtere Tunnel/Session-<SESSION_REDACTED> oder NCM-Link-Flicker (ifconfig down/up, USB bleibt) — Auto-Review hat Link-Flicker hier blockiert.
- SPEKULATION: CD-connected ist kausal für RTSP-Gate (noch nicht isoliert).

## Next harder idea (CD nie disconnected)
1. Kurzer NCM-Link-Flicker: `ifconfig en12/en13 down` → 2–5s CD/RTSP-Probe → `up` (USB-Kabel bleibt; kein Recovery/Restore). Ziel: Fenster `cd≠connected` bei USB=0x12B0.
2. Falls CD dabei connected bleibt: RSD/devicectl-Tunnel-Handle gezielt schließen (nur User-Session), dann sofort Probe.
3. Falls weiterhin sticky connected: langer Wait-Poll auf spontanes `available` bei USB steckend.
