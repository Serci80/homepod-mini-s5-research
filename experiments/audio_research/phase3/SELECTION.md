# Phase 3 — Candidate selection

## Decision

**No Phase-4 SecureStart candidate** meets:

> concrete service name locally proven **and** audio/mic-related **and** applicable to HomePod path **without inventing names**.

## Closest items (not selected for SecureStart)

### A) `com.apple.mobile.audio`

- Type: Lockdown **domain**, not StartService
- Evidence: lockdown domain sweeps / `lockdown_domain_map.md`
- Why audio-related: domain name
- Transport: `AMDeviceCopyValue`
- SecureStart of this string would invent a service (not in MobileDevice StartService list)

### B) `com.apple.corecaptured.remoteservice`

- Confirmed RSD name on **Mac Local device**, not HomePod `ncm-1`
- CoreCapture diagnostic (CCCapture), not documented mic stream

### C) `com.apple.ScreenCapture`

- Weak string only

## Selected for Phase 4

**None.** Phase 4 skipped by protocol.
