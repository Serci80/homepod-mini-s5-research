# Protocol Fingerprints — Phase 2 (Read-Only)

**Erzeugt:** 20260710_155722 (UTC)
**Schema:** connect (SecureStart oder TCP) → erste Bytes lesen → Framing → disconnect
**Keine gesendeten Nutzdaten** (Mux-Pfad: recv-only nach SecureStart)

---

## MobileDevice / USB-Mux (`AMDeviceSecureStartService`)

### `com.apple.mobile.insecure_notification_proxy`

| Schritt | Ergebnis |
|---------|----------|
| SecureStart RC | 0 (0x00000000) |
| Socket FD | 10 |
| Socket-Typ | 1 (1=STREAM) |
| Local | AF_INET6 fdba:e42:594e::2:60242 |
| Peer | AF_INET6 fdba:e42:594e::2:60242 |
| recv 500 ms | 0 Bytes |
| recv-Ereignis | EOF_immediate |
| Framing | — |
| first_bytes_hex | `—` |
| disconnect | invalidated |

### `com.apple.mobile.notification_proxy`

| Schritt | Ergebnis |
|---------|----------|
| SecureStart RC | 0 (0x00000000) |
| Socket FD | 11 |
| Socket-Typ | 1 (1=STREAM) |
| Local | AF_INET6 fdba:e42:594e::2:60243 |
| Peer | AF_INET6 fdba:e42:594e::2:60243 |
| recv 500 ms | 0 Bytes |
| recv-Ereignis | EOF_immediate |
| Framing | — |
| first_bytes_hex | `—` |
| disconnect | invalidated |

### `com.apple.mobile.file_relay`

| Schritt | Ergebnis |
|---------|----------|
| SecureStart RC | 0 (0x00000000) |
| Socket FD | 12 |
| Socket-Typ | 1 (1=STREAM) |
| Local | AF_INET6 fdba:e42:594e::2:60246 |
| Peer | AF_INET6 fdba:e42:594e::2:60246 |
| recv 500 ms | 0 Bytes |
| recv-Ereignis | EOF_immediate |
| Framing | — |
| first_bytes_hex | `—` |
| disconnect | invalidated |

### `com.apple.mobile.heartbeat`

| Schritt | Ergebnis |
|---------|----------|
| SecureStart RC | 0 (0x00000000) |
| Socket FD | 13 |
| Socket-Typ | 1 (1=STREAM) |
| Local | AF_INET6 fdba:e42:594e::2:60247 |
| Peer | AF_INET6 fdba:e42:594e::2:60247 |
| recv 500 ms | 0 Bytes |
| recv-Ereignis | EOF_immediate |
| Framing | — |
| first_bytes_hex | `—` |
| disconnect | invalidated |

### `com.apple.mobile.house_arrest`

| Schritt | Ergebnis |
|---------|----------|
| SecureStart RC | 0 (0x00000000) |
| Socket FD | 14 |
| Socket-Typ | 1 (1=STREAM) |
| Local | AF_INET6 fdba:e42:594e::2:60248 |
| Peer | AF_INET6 fdba:e42:594e::2:60248 |
| recv 500 ms | 0 Bytes |
| recv-Ereignis | EOF_immediate |
| Framing | — |
| first_bytes_hex | `—` |
| disconnect | invalidated |

### `com.apple.mobile.mobile_image_mounter`

| Schritt | Ergebnis |
|---------|----------|
| SecureStart RC | 0 (0x00000000) |
| Socket FD | 15 |
| Socket-Typ | 1 (1=STREAM) |
| Local | AF_INET6 fdba:e42:594e::2:60250 |
| Peer | AF_INET6 fdba:e42:594e::2:60250 |
| recv 500 ms | 0 Bytes |
| recv-Ereignis | EOF_immediate |
| Framing | — |
| first_bytes_hex | `—` |
| disconnect | invalidated |

### `com.apple.mobile.ldwatch`

| Schritt | Ergebnis |
|---------|----------|
| SecureStart RC | -402653181 (0xe8000003) |
| Socket FD | none |
| Socket-Typ | — (1=STREAM) |
| Local | — : |
| Peer | — : |
| recv 500 ms | — Bytes |
| recv-Ereignis | — |
| Framing | — |
| first_bytes_hex | `—` |
| disconnect | — |

### `com.apple.mobile.restored`

| Schritt | Ergebnis |
|---------|----------|
| SecureStart RC | -402653181 (0xe8000003) |
| Socket FD | none |
| Socket-Typ | — (1=STREAM) |
| Local | — : |
| Peer | — : |
| recv 500 ms | — Bytes |
| recv-Ereignis | — |
| Framing | — |
| first_bytes_hex | `—` |
| disconnect | — |

### `com.apple.osanalytics.logTransfer`

| Schritt | Ergebnis |
|---------|----------|
| SecureStart RC | -402653181 (0xe8000003) |
| Socket FD | none |
| Socket-Typ | — (1=STREAM) |
| Local | — : |
| Peer | — : |
| recv 500 ms | — Bytes |
| recv-Ereignis | — |
| Framing | — |
| first_bytes_hex | `—` |
| disconnect | — |

### `com.apple.osanalytics.logRelay`

| Schritt | Ergebnis |
|---------|----------|
| SecureStart RC | -402653181 (0xe8000003) |
| Socket FD | none |
| Socket-Typ | — (1=STREAM) |
| Local | — : |
| Peer | — : |
| recv 500 ms | — Bytes |
| recv-Ereignis | — |
| Framing | — |
| first_bytes_hex | `—` |
| disconnect | — |

### `com.apple.mobile.lockdown.remote.untrusted`

| Schritt | Ergebnis |
|---------|----------|
| SecureStart RC | -402653181 (0xe8000003) |
| Socket FD | none |
| Socket-Typ | — (1=STREAM) |
| Local | — : |
| Peer | — : |
| recv 500 ms | — Bytes |
| recv-Ereignis | — |
| Framing | — |
| first_bytes_hex | `—` |
| disconnect | — |

### `com.apple.internal.dt.coredevice.untrusted.tunnelservice`

| Schritt | Ergebnis |
|---------|----------|
| SecureStart RC | -402653181 (0xe8000003) |
| Socket FD | none |
| Socket-Typ | — (1=STREAM) |
| Local | — : |
| Peer | — : |
| recv 500 ms | — Bytes |
| recv-Ereignis | — |
| Framing | — |
| first_bytes_hex | `—` |
| disconnect | — |

### `com.apple.mobile.insecure_notification_proxy.shim.remote`

| Schritt | Ergebnis |
|---------|----------|
| SecureStart RC | -402653181 (0xe8000003) |
| Socket FD | none |
| Socket-Typ | — (1=STREAM) |
| Local | — : |
| Peer | — : |
| recv 500 ms | — Bytes |
| recv-Ereignis | — |
| Framing | — |
| first_bytes_hex | `—` |
| disconnect | — |

### `com.apple.mobile.insecure_notification_proxy.remote`

| Schritt | Ergebnis |
|---------|----------|
| SecureStart RC | -402653181 (0xe8000003) |
| Socket FD | none |
| Socket-Typ | — (1=STREAM) |
| Local | — : |
| Peer | — : |
| recv 500 ms | — Bytes |
| recv-Ereignis | — |
| Framing | — |
| first_bytes_hex | `—` |
| disconnect | — |

---

## RSD lokale Ports (TCP connect + recv, kein send)

### `com.apple.osanalytics.logRelay` — Port 59987

- tcp_connect: ECONNREFUSED
- recv: —
- framing: —
- first_bytes_hex: `—`

### `com.apple.osanalytics.logTransfer` — Port 59986

- tcp_connect: ECONNREFUSED
- recv: —
- framing: —
- first_bytes_hex: `—`

---

## file_relay (separater Protokoll-Lauf, dokumentiert)

Quelle: `docs/file_relay_abgeschlossen.md`

| Source | Send | Empfang | Socket |
|--------|------|---------|--------|
| Network | RC 0 | 0 Bytes | EOF sofort |
| SystemConfiguration | RC 0 | 0 Bytes | ECONNRESET (54) |
| CrashReporter | RC 0 | 0 Bytes | ECONNRESET (54) |

Framing nach Send: `AMDServiceConnectionReceiveMessage` → `0xE8000084`; keine Plist-Antwort.

