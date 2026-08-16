# Alternate USB Host Backend — Contract (ARCH-1)

Derived from `usb_host_api.h` + exploit use. No README. For non-PIO hosts.

## Must implement

| API | Semantics | Failure |
|-----|-----------|---------|
| `usb_host_init` / `deinit` | Allocate backend; optional owned bus | ≠0 |
| `wait_connect` | Detect FS device | timeout `-2` |
| `port_reset(hold_ms)` | SE0 hold then recover | ≠0 |
| `ep0_open(maxpacket)` | Control EP0 | ≠0 |
| `control_xfer` | SETUP + optional DATA + STATUS | ≠0 |
| `raw_token_data` | Token+encoded payload; **IRQs off** for window; handshake out | ≠0; hs=`0` timeout |
| `run_job` | Run on USB worker context if dual-core | ≠0 |
| `system_start` / `system_reset_ep0` | Boot path used by `main.c` | ≠0 |

## Property mapping

| P-ID | Backend duty |
|------|----------------|
| P1 Bit-level FS | `raw_token_data` timing = USB FS bit times |
| P6 IRQ mask | Inside `raw_token_data` |
| P2–P5,P7 | Implementation-defined if P1+P6 hold |

## Validation

1. Link against `host_api_contract_test.c` + this backend (fake DFU identify).
2. Desk-DFU device only — never HomePod until `0x1227` observed.
3. Compare ACK/timeout rates vs PIO RP2350 on same desk target.
