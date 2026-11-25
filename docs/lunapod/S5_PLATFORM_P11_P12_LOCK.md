# Luna S5 P1.1 / P1.2 — eingefrorener Entwicklungsstand (Referenz)

**Quellbaum (Phase 004):**  
`/Users/serci/Documents/Projects/HomePod/12_LUNAPOD_PHASE004/platform/luna_s5/`

**Lock-Manifest:**  
`12_LUNAPOD_PHASE004/experiments/s5_platform_p11/P11_REPRO_LOCK.json`

**Regression:**

```bash
export PATH="/opt/homebrew/bin:/opt/homebrew/opt/lld/bin:$PATH"
make -C .../platform/luna_s5 regress
```

**Hardware-Kompatibilität (Dokumentation):**  
`12_LUNAPOD_PHASE004/docs/S5_HAL_HARDWARE_COMPAT.md`

Dieses Forschungsrepo enthält die **Beleg-DT** (`experiments/artifacts/bus_provider_phase/`); der ausführbare Stack lebt in Phase 004.