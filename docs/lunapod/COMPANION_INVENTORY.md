# Companion Inventory (TEST-003)

**Datum:** 2026-07-12 · **Fenster:** 16:26:59–16:27:55 (+0200) · **Methode:** `dns-sd -B/-L/-Z/-G` · **Modus:** passiv, read-only  
**Export:** `exports/test003_companion_inventory/`  
**Neustart-Vergleich:** nicht ausgeführt

## 1. `_companion-link._tcp` Services (Browse)

| Instance | if | Hostname (SRV) | IP | Port | A-TTL | SRV/TXT-TTL |
|----------|-----|----------------|----|------|-------|-------------|
| <DEVICE_NAME> | 11 / en0 | <DEVICE_NAME>-2.local. | <PRIVATE_IP> | 49153 | 4500 | nicht von dns-sd gemeldet |
| <DEVICE_NAME> | 11 / en0 | <DEVICE_NAME>.local. | <PRIVATE_IP> | 49156 | 4500 | nicht gemeldet |
| Samuel | 11 / en0 | Samuel.local. | <PRIVATE_IP> | 49153 | 4500 | nicht gemeldet |
| MacBook Air von <USER> | 1, 11 | MacBook-Air-von-<USER>-2.local. | (lokal) | 49585 | — | nicht gemeldet |

## 2. HomePod mini — TXT vollständig (<DEVICE_NAME>)

**Reihenfolge (dns-sd -L / -Z identisch):**  
`rpMac` → `rpHN` → `rpFl` → `rpHA` → `rpMd` → `rpVr` → `rpAD` → `rpHI` → `rpBA`

**Raw:**  
`rpMac=2 rpHN=46fd14d221e1 rpFl=0x62792 rpHA=5d6d6b7ced41 rpMd=AudioAccessory5,1 rpVr=715.2 rpAD=d5999d40d219 rpHI=bf9740af4829 rpBA=<MAC_ADDRESS>`

**Größe:** raw-Zeile **149** Bytes · Summe key=value **141** Bytes

| KEY | Wert | Größe (B) |
|-----|------|-----------|
| rpMac | 2 | 7 |
| rpHN | 46fd14d221e1 | 17 |
| rpFl | 0x62792 | 12 |
| rpHA | 5d6d6b7ced41 | 17 |
| rpMd | AudioAccessory5,1 | 22 |
| rpVr | 715.2 | 10 |
| rpAD | d5999d40d219 | 17 |
| rpHI | bf9740af4829 | 17 |
| rpBA | <MAC_ADDRESS> | 22 |

## 3. Andere Companion-TXT (Roh)

**<DEVICE_NAME> (AppleTV14,1):**  
`rpMac=2 rpHN=5455473364e8 rpFl=0x36782 rpHA=589f9b97a416 rpMd=AppleTV14,1 rpVr=715.2 rpAD=f33c6c37bda7 rpHI=9fb3dcdde591 rpBA=<MAC_ADDRESS> rpMRtID=<UUID>`

**Samuel (AppleTV14,1):**  
`rpMac=2 rpHN=5ed9cdcfa739 rpFl=0x36782 rpMd=AppleTV14,1 rpVr=715.2 rpMRtID=<UUID> rpAD=4db5f81ef8f8 rpBA=<MAC_ADDRESS>`  
(kein `rpHA` / `rpHI` in dieser Antwort)

**MacBook:**  
`rpBA=<MAC_ADDRESS> rpAD=293430c9d490 rpFl=0x20040 rpHN=8648300679a5 rpMac=0 rpVr=715.2`

## 4. Identifier-Vergleich HomePod (Companion + AirPlay-Keys)

Quelle Companion: `_companion-link` · Quelle `gid`/`btaddr`: `_airplay` (nicht in Companion-TXT)

| KEY | ~14:58 | TEST-001 ~15:58 | TEST-003 pass1 | TEST-003 pass2 |
|-----|--------|-----------------|----------------|----------------|
| Name | <DEVICE_NAME> | <DEVICE_NAME> | <DEVICE_NAME> | <DEVICE_NAME> |
| SRV-Host | <DEVICE_NAME>-F434F0779F9A.local | <DEVICE_NAME>-2.local | <DEVICE_NAME>-2.local | <DEVICE_NAME>-2.local |
| Port | 49153 | 49153 | 49153 | 49153 |
| rpBA | <MAC_ADDRESS> | <MAC_ADDRESS> | <MAC_ADDRESS> | <MAC_ADDRESS> |
| rpHN | 60df2ed8a7b3 | 2afd0511998d | 46fd14d221e1 | 46fd14d221e1 |
| rpMac | 2 | 2 | 2 | 2 |
| rpVr | 715.2 | 715.2 | 715.2 | 715.2 |
| rpAD | 97c4c8c9c35c | b32dbc95174b | d5999d40d219 | d5999d40d219 |
| rpHA | 4cf2d277a0da | 7aee3281d43d | 5d6d6b7ced41 | 5d6d6b7ced41 |
| rpFl | 0x62792 | 0x62792 | 0x62792 | 0x62792 |
| rpHI | e3eb3d896e69 | 15bc28f4b3de | bf9740af4829 | bf9740af4829 |
| rpMd | AudioAccessory5,1 | AudioAccessory5,1 | AudioAccessory5,1 | AudioAccessory5,1 |
| btaddr | <MAC_ADDRESS> | <MAC_ADDRESS> | <MAC_ADDRESS> | <MAC_ADDRESS> |
| gid | 72B44730-…+5F387D5C-… | 1F4306FD-…+4DD3956E-… | 1F4306FD-…+4DD3956E-… | 1F4306FD-…+4DD3956E-… |

## 5. Änderungen (Keys)

**vs TEST-001 (Companion):** neue Keys: keine · verschwunden: keine · geändert: `rpHN`, `rpHA`, `rpAD`, `rpHI`, `rpBA`  
**vs ~14:58:** zusätzlich SRV-Hostname `<DEVICE_NAME>-F434…` → `<DEVICE_NAME>-2` · gleiche Key-Menge · gleiche geänderten Keys  
**Innerhalb TEST-003 (~15 s zwischen Pass1/Pass2):** Companion TXT identisch · AirPlay `gid`/`btaddr` identisch  
**Nach Neustart:** nicht gemessen

## 6. Abschlussbericht

| KEY | Wert | Stabil | Dynamisch | Bemerkung |
|-----|------|--------|-----------|-----------|
| Name | <DEVICE_NAME> | ja | — | unverändert über Snapshots |
| Hostname (SRV) | <DEVICE_NAME>-2.local | teilw. | ja | früher F434…-Alias |
| IP | <PRIVATE_IP> | ja | — | |
| Port | 49153 | ja | — | |
| Interface | 11 / en0 | ja | — | Browse nur if 11 |
| A-TTL | 4500 | — | — | nur A-Record |
| SRV/TXT-TTL | — | — | — | dns-sd meldet nicht |
| TXT-Reihenfolge | rpMac…rpBA | ja | — | gleich -L/-Z |
| TXT-Größe (raw) | 149 B | ja (im Test) | — | |
| rpMac | 2 | ja | — | |
| rpHN | 46fd14d221e1 | im Test ja | ja | ändert zw. Sessions |
| rpFl | 0x62792 | ja | — | |
| rpHA | 5d6d6b7ced41 | im Test ja | ja | ändert zw. Sessions |
| rpMd | AudioAccessory5,1 | ja | — | |
| rpVr | 715.2 | ja | — | |
| rpAD | d5999d40d219 | im Test ja | ja | ändert zw. Sessions |
| rpHI | bf9740af4829 | im Test ja | ja | ändert zw. Sessions |
| rpBA | <MAC_ADDRESS> | im Test ja | ja | ändert zw. Sessions |
| btaddr | <MAC_ADDRESS> | im Test ja | ja | AirPlay; ändert zw. Sessions |
| gid | 1F4306FD-…+4DD3956E-… | im Test ja | ja | AirPlay; =TEST-001, ≠14:58 |

## 7. Rohdateien

`browse_pass1.txt` · `zone_pass1.txt` · `L_pass1_*.txt` · `L_pass2_<DEVICE_NAME>_2.txt` · `L_airplay_*` · `G_*.txt` · `inventory.json` · `meta.txt`
