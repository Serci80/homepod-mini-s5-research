#!/bin/bash
OUT="$1"
IFACE=en0
/usr/sbin/tcpdump -i "$IFACE" -nn -tttt -s 256 -w "$OUT/capture.pcap" host <PRIVATE_IP> >"$OUT/tcpdump_stdout.txt" 2>"$OUT/tcpdump_stderr.txt" &
echo $! > "$OUT/tcpdump.pid"
sleep 600
kill "$(cat "$OUT/tcpdump.pid")" 2>/dev/null
wait 2>/dev/null
/usr/sbin/tcpdump -nn -tttt -r "$OUT/capture.pcap" >"$OUT/packets_replay.txt" 2>/dev/null
wc -l < "$OUT/packets_replay.txt" > "$OUT/packet_count.txt"
date -u +%Y-%m-%dT%H:%M:%SZ > "$OUT/CAPTURE_END.txt"
