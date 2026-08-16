# Soft-`0x1227` — nur inoffizielle Quellen

**Datum:** 2026-07-18 · ohne Apple-Support / Apple-Wiki

## Kurzfazit

In Community-/Research-Quellen gibt es **keinen** Soft-only-Rezept (Host-API ohne Port/Tasten/FORCE_DFU), das `0x1227` erzeugt. Tools starten erst **nachdem** DFU schon da ist.

## Quellen

| Quelle | Typ | Aussage |
|--------|-----|---------|
| [ElcomSoft Blog — Broken Buttons DFU](https://blog.elcomsoft.com/2021/09/how-to-put-an-ios-device-with-broken-buttons-in-dfu-mode/) | Forensik-Blog | „you cannot force older iOS devices into DFU via software commands“ → alternativ **FORCE_DFU**-Pad kurzschließen |
| [axi0mX/ipwndfu](https://github.com/axi0mX/ipwndfu) | GitHub | Schritt 1: „Hold buttons as needed to enter DFU“ — Exploit **danach** |
| [ipwndfu#203](https://github.com/axi0mX/ipwndfu/issues/203) | GitHub Issue | Keine Soft-Antwort für kaputten Home-Button |
| [MFC iBUS S4/5 Shop](https://www.mfcbox.com/shop/ibus-s4-5-tool-for-apple-watch-s4-s5-40mm-44mm/) | Aftermarket | Watch S5: DFU = **Dongle + Crown/Side-Timing** |
| [ElcomSoft — Watch S3 checkm8](https://blog.elcomsoft.com/2022/02/checkm8-extraction-of-apple-watch-series-3/) | Blog | Adapter + manuell DFU, dann Exploit |
| [UnbendableStraw/homepod-restore](https://github.com/UnbendableStraw/homepod-restore) + [Issue #2](https://github.com/UnbendableStraw/homepod-restore/issues/2) | GitHub | Gen1-HomePod: Debug-Port-Adapter; Tools warten auf `VID 0x5AC PID 0x1227` |
| [homepwn-simple](https://github.com/UnbendableStraw/homepwn-simple) | GitHub | Gen1-Pogo-Adapter — **nicht** mini Soft-USB |
| [hack-different/apple-knowledge USB_Modes](https://github.com/hack-different/apple-knowledge/blob/main/_docs/USB_Modes.md) | GitHub | DFU-PID-Basis; Retail oft `0x1227`-Familie je SDOM |
| [Peepo / T8006](https://github.com/datalocaltmp/peepo) | GitHub | T8006-Kernel-Exploit **im laufenden watchOS** — **kein** SecureROM-DFU-Einstieg |
| ipwndfu-Forks (SoC-Listen) | GitHub | **kein** `t8006` in checkm8-Support-Listen |

## Ableitung Watch-Chip → HomePod mini

| Claim | Label |
|-------|--------|
| Soft-API allein → `0x1227` | in Community **nicht** beschrieben; ElcomSoft: Soft-Force **nein** |
| Watch S5 → DFU | iBUS + Buttons (MFC) |
| Nach `0x1227` Soft nutzen (gaster/ipwndfu) | ja — setzt DFU voraus |
| T8006 checkm8 öffentlich | **nicht** in ipwndfu-SoC-Listen |
| mini Consumer-USB = Gen1 Debug-Port | **nein** (andere Hardware) |

**Fazit (Community):** `0x1227` wird durch SecureROM bei Boot/GPIO/Tasten/Port getriggert; Host-Software **redet** danach mit dem Zustand, **erzeugt** ihn nicht.
