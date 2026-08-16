# H-IPSW-1e — Kernel `HasWiredEthernetLinkActive` → Userspace?

**Stand:** 2026-07-16  
**Artefakte:** `xref_1e/`

## ✔
| | |
|--|--|
| Kernel-Literal | `HasWiredEthernetLinkActive` (+ Nachbar `HasEthernetHardwareTimestamping`) in decompressed kernelcache |
| Nähe | Power/USB-Cluster: `ExternalPowerConnected`, `HostAttached`, `UsbPowerSink*` |
| Userspace-String-Extracts | **kein** Treffer auf `HasWiredEthernetLinkActive` in `strings/binaries/*` |

## ⚠
- NWPath `.wiredEthernet` (mediaremoted) braucht **kein** gleiches Literal — Interface-Klasse reicht.
- Kette Kernel-Key → PathMonitor bleibt **unbewiesen** (kein userspace-String-Xref in unserem Extract-Set).

## ❓
- Welcher Kext exportiert die Property (USB-Ethernet/NCM vs. Power)?
- Ob `HostAttached` überhaupt in audioOS-Userspace-Daemons vorkommt (in Binary-Strings-Ordner: keine Hits).

## Urteil
Für Gate-RE: weiter bei **`MRDNetworkMonitor` / NWPath** ansetzen; Kernel-Key ist Kandidat-Input, aber **nicht** als userspace-Selector nachweisbar aus aktuellen Extracts.
