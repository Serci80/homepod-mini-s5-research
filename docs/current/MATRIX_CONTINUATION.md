# Matrix-Fortsetzung (bindend)

**Aktualisiert:** 2026-07-16 — Project-Leiter-Modus

## Abgeschlossen (nicht wiederholen)
Power-A/B · Soft-DFU · Restore-DFU · #8–#11 Soft-Hebel · PutIntoDFU · Post-Flash Power-Repeat  
H-IPSW-1 / 1b–1g (Consumer wired ≠ DFU; HostAttached=NCM)

## Leitfrage-Queue
1. **ARCH-1** ✔ Code-Pfad End-to-End (`usb_host_*`); Contract ✔ — Desk-DFU Regression **BLOCKED** (kein Gerät am Bus)
2. Alt-Backend: Spec ✔ (`USBLITER8_ALT_BACKEND_CONTRACT.md`) — Spike nur mit Freigabe+HW
3. H-PROP-1 — BLOCKED bis Fremdhost
4. HomePod DFU / usbliter8-Attach — BLOCKED ohne `0x1227`

## Nächster Erkenntnisgewinn
- AirPlayReceiver/Kit: wer unterdrückt Browse/`listeningPort` (ohne Live-A/B)
- Bei Desk-DFU-Gerät: ARCH-1 Regression flashen

## Kanon
- `docs/USBLITER8_PROPERTY_MATRIX.md`
- `docs/SERCI_CHARTER.md`
- `vendor/usbliter8_arch1/` (Original unangetastet)
