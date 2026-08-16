# TEST-005 — Active probe responses (benign)

**Target:** <PRIVATE_IP>  
**Zeit:** 2026-07-12 16:38:04–16:38:34 +0200  
**Scope:** TCP connect, HTTP GET /, RTSP OPTIONS, TLS ClientHello — kein Pairing, kein MITM, keine Exploit-Payloads  
**Export:** `exports/test005_pod_probe_response/`

## TCP banner (kein Payload)

Alle Ports `5000 7000 7100 853 49152 49153 49396 62078`: **connect=ok**, **0 Bytes** zurück (kein Banner).

## HTTP GET `/`

| Port | Antwort |
|------|---------|
| 7000 | `HTTP/1.1 404` · `Server: AirTunes/950.7.1` · Apple-Timing-Header |
| 5000 | `HTTP/1.1 404` · `Server: AirTunes/950.7.1` |
| 7100 | `HTTP/1.1 403` · `Server: AirTunes/950.7.1` |
| 62078 | connect ok → **RST**, 0 Bytes |

## RTSP OPTIONS `*` → :7000

```
RTSP/1.0 200 OK
Public: ANNOUNCE, SETUP, RECORD, PAUSE, FLUSH, TEARDOWN, OPTIONS, GET_PARAMETER, SET_PARAMETER, POST, GET, PUT
Server: AirTunes/950.7.1
CSeq: 1
```

## TLS

| Port | Ergebnis |
|------|----------|
| 853 | **TLSv1.3** OK · Cipher TLS_AES_256_GCM_SHA384 · Cert `CN=com.apple.dnssd-proxy …` self-signed, gültig 2026-07-12→2027 |
| 7000 / 5000 / 49153 | Handshake **Timeout** (kein TLS-Serververhalten unter ClientHello) |
| 49396 (HAP) | SSL EOF |
| 62078 | **RST** |

Roh: `probe_results.json`, `raw/tls_cert_853.der`, `raw/tcp_*.bin`
