# Tamarin-C — HomePod mini fork notes

Upstream: [stacksmashing/tamarin-c](https://github.com/stacksmashing/tamarin-c) (iPhone 15 / Mac).  
This tree adapts **Perform packing** to what was live-proven on **AudioAccessory5,1** via macvdmtool.

## What this changes

| Key | Behavior |
|-----|----------|
| `F` | Action list (query) — start here |
| `D` | DFU/**Hold** `0x0106` (3-word) — label fixed; **not** SecureROM `0x1227` |
| `H` | DFU USB `0x0606`: action-info → pack `(info&0xffff0000)\|id` → one Perform (macvdmtool `dfuusb`) |
| `I` | Stock iPhone PinMap path for `0x0606` (legacy) |
| `G` | Debug USB `0x4606` info-packed (HomePod often **NAK**) |
| `S` | UART `0x0306` info-packed |

## What this does **not** do

- Does **not** create SecureROM DFU / `0x1227` / usbliter8 by itself.
- On HomePod, `0x0106` / `0x0606` already **ACK’d** with macvdmtool while USB stayed **CC-only**.
- Stock Tamarin PDO remains **5 V** (`usb_pd.c`). HomePod often wants **9 V** PD for a clean BootedOS — hardware supply must support any PDO change.

## Expected first live test (board required)

1. Flash this firmware UF2 to Tamarin-C hardware.  
2. Pod on Tamarin USB-C (no case open).  
3. Serial control port → `F` → confirm list includes `0x0106` / `0x0606` / `0x0306`.  
4. Optional: `H` once — expect ACK words similar to `{0x05ac8012, 0x01820606}` path; still no host `0x1227` alone.

## License

GPLv3 as upstream. HomePod adaptations are research notes for private lab use.
