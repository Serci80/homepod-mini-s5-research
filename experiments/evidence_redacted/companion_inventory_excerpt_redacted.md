# Companion Inventory (TEST-003) — redacted public excerpt

**Datum:** 2026-07-12 · **Fenster:** 16:26:59–16:27:55 (+0200) · **Methode:** `dns-sd -B/-L/-Z/-G` · **Modus:** passiv, read-only  
**Export:** `exports/test003_companion_inventory/` (local; not required for Recovery claims)  
**Neustart-Vergleich:** nicht ausgeführt

## 1. `_companion-link._tcp` Services (Browse)

| Instance | if | Hostname (SRV) | IP | Port | A-TTL | SRV/TXT-TTL |
|----------|-----|----------------|----|------|-------|-------------|
| <REDACTED_DEVICE_NAME> | 11 / en0 | <REDACTED_HOSTNAME> | <REDACTED_LOCAL_IP> | 49153 | 4500 | nicht von dns-sd gemeldet |
| <REDACTED_DEVICE_NAME> | 11 / en0 | <REDACTED_HOSTNAME> | <REDACTED_LOCAL_IP> | 49156 | 4500 | nicht gemeldet |
| <REDACTED_DEVICE_NAME> | 11 / en0 | <REDACTED_HOSTNAME> | <REDACTED_LOCAL_IP> | 49153 | 4500 | nicht gemeldet |
| <REDACTED_DEVICE_NAME> | 1, 11 | <REDACTED_HOSTNAME> | <REDACTED_LOCAL_IP> | 49585 | — | nicht gemeldet |

## 2. HomePod mini — TXT keys (target AudioAccessory5,1)

**Reihenfolge (dns-sd -L / -Z identisch):**  
`rpMac` → `rpHN` → `rpFl` → `rpHA` → `rpMd` → `rpVr` → `rpAD` → `rpHI` → `rpBA`

**Raw (identifiers redacted):**  
`rpMac=2 rpHN=<REDACTED> rpFl=0x62792 rpHA=<REDACTED> rpMd=AudioAccessory5,1 rpVr=715.2 rpAD=<REDACTED> rpHI=<REDACTED> rpBA=<REDACTED_MAC>`

**Größe:** raw-Zeile **149** Bytes · Summe key=value **141** Bytes

| KEY | Wert | Größe (B) |
|-----|------|-----------|
| rpMac | 2 | 7 |
| rpHN | <REDACTED> | 17 |
| rpFl | 0x62792 | 12 |
| rpHA | <REDACTED> | 17 |
| rpMd | AudioAccessory5,1 | 22 |
| rpVr | 715.2 | 10 |
| rpAD | <REDACTED> | 17 |
| rpHI | <REDACTED> | 17 |
| rpBA | <REDACTED_MAC> | 22 |

## 3. Andere Companion-TXT (Roh, redacted)

**<REDACTED_DEVICE_NAME> (AppleTV14,1):**  
`rpMac=2 rpHN=<REDACTED> rpFl=0x36782 rpHA=<REDACTED> rpMd=AppleTV14,1 rpVr=715.2 rpAD=<REDACTED> rpHI=<REDACTED> rpBA=<REDACTED_MAC> rpMRtID=<REDACTED_UUID>`

**<REDACTED_DEVICE_NAME> (AppleTV14,1):**  
`rpMac=2 rpHN=<REDACTED> rpFl=0x36782 rpMd=AppleTV14,1 rpVr=715.2 rpMRtID=<REDACTED_UUID> rpAD=<REDACTED> rpBA=<REDACTED_MAC>`  
(kein `rpHA` / `rpHI` in dieser Antwort)

**<REDACTED_DEVICE_NAME>:**  
`rpBA=<REDACTED_MAC> rpAD=<REDACTED> rpFl=0x20040 rpHN=<REDACTED> rpMac=0 rpVr=715.2`

## 4. Identifier-Vergleich HomePod (Companion + AirPlay-Keys)

Quelle Companion: `_companion-link` · Quelle `gid`/`btaddr`: `_airplay` (nicht in Companion-TXT)

| KEY | ~14:58 | TEST-001 ~15:58 | TEST-003 pass1 | TEST-003 pass2 |
|-----|--------|-----------------|----------------|----------------|
| Name | <REDACTED_DEVICE_NAME> | <REDACTED_DEVICE_NAME> | <REDACTED_DEVICE_NAME> | <REDACTED_DEVICE_NAME> |
| SRV-Host | <REDACTED_HOSTNAME> | <REDACTED_HOSTNAME> | <REDACTED_HOSTNAME> | <REDACTED_HOSTNAME> |
| Port | 49153 | 49153 | 49153 | 49153 |
| rpBA | <REDACTED_MAC> | <REDACTED_MAC> | <REDACTED_MAC> | <REDACTED_MAC> |
| rpHN | <REDACTED> | <REDACTED> | <REDACTED> | <REDACTED> |
| rpMac | 2 | 2 | 2 | 2 |
| rpVr | 715.2 | 715.2 | 715.2 | 715.2 |
| rpAD | <REDACTED> | <REDACTED> | <REDACTED> | <REDACTED> |
| rpHA | <REDACTED> | <REDACTED> | <REDACTED> | <REDACTED> |
| rpFl | 0x62792 | 0x62792 | 0x62792 | 0x62792 |
| rpHI | <REDACTED> | <REDACTED> | <REDACTED> | <REDACTED> |
| rpMd | AudioAccessory5,1 | AudioAccessory5,1 | AudioAccessory5,1 | AudioAccessory5,1 |
| btaddr | <REDACTED_MAC> | <REDACTED_MAC> | <REDACTED_MAC> | <REDACTED_MAC> |
| gid | <REDACTED_UUID>+<REDACTED_UUID> | <REDACTED_UUID>+<REDACTED_UUID> | <REDACTED_UUID>+<REDACTED_UUID> | <REDACTED_UUID>+<REDACTED_UUID> |

## 5. Änderungen (Keys)

**vs TEST-001 (Companion):** neue Keys: keine · verschwunden: keine · geändert: `rpHN`, `rpHA`, `rpAD`, `rpHI`, `rpBA`  
**vs ~14:58:** SRV-Hostname geändert (beide redacted) · gleiche Key-Menge · gleiche geänderten Keys  
**Innerhalb TEST-003 (~15 s zwischen Pass1/Pass2):** Companion TXT identisch · AirPlay `gid`/`btaddr` identisch  
**Nach Neustart:** nicht gemessen

## 6. Abschlussbericht

| KEY | Wert | Stabil | Dynamisch | Bemerkung |
|-----|------|--------|-----------|-----------|
| Name | <REDACTED_DEVICE_NAME> | ja | — | unverändert über Snapshots |
| Hostname (SRV) | <REDACTED_HOSTNAME> | teilw. | ja | Alias wechselte zwischen Sessions |
| IP | <REDACTED_LOCAL_IP> | ja | — | |
| Port | 49153 | ja | — | |
| Interface | 11 / en0 | ja | — | Browse nur if 11 |
| A-TTL | 4500 | — | — | nur A-Record |
| SRV/TXT-TTL | — | — | — | dns-sd meldet nicht |
| TXT-Reihenfolge | rpMac…rpBA | ja | — | gleich -L/-Z |
| TXT-Größe (raw) | 149 B | ja (im Test) | — | |
| rpMac | 2 | ja | — | |
| rpHN | <REDACTED> | im Test ja | ja | ändert zw. Sessions |
| rpFl | 0x62792 | ja | — | |
| rpHA | <REDACTED> | im Test ja | ja | ändert zw. Sessions |
| rpMd | AudioAccessory5,1 | ja | — | |
| rpVr | 715.2 | ja | — | |
| rpAD | <REDACTED> | im Test ja | ja | ändert zw. Sessions |
| rpHI | <REDACTED> | im Test ja | ja | ändert zw. Sessions |
| rpBA | <REDACTED_MAC> | im Test ja | ja | ändert zw. Sessions |
| btaddr | <REDACTED_MAC> | im Test ja | ja | AirPlay; ändert zw. Sessions |
| gid | <REDACTED> | im Test ja | ja | AirPlay |

## 7. Rohdateien

Local export only: `browse_pass1.txt` · `zone_pass1.txt` · `L_pass1_*.txt` · `L_pass2_*.txt` · `L_airplay_*` · `G_*.txt` · `inventory.json` · `meta.txt`

**Note:** This companion excerpt is **not** required to support EnterRecovery claims. Recovery claims cite MobileDevice USB/Lockdown evidence.
