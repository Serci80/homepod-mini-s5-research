# USBLITER8-RESEARCH-001

Vollbericht: [`docs/USBLITER8_RESEARCH_001.md`](../../docs/USBLITER8_RESEARCH_001.md)

Der historisch geprüfte Upstream-Tree wurde aus der Public Copy entfernt.
Identifikation: [`SOURCE_TREE_INVENTORY.json`](SOURCE_TREE_INVENTORY.json)
Reproduktion: Upstream `afe8b5c8998fce63e76c0b2a88c606c61e2950c7` + [`patches/usbliter8-homepod-changes.patch`](../../patches/usbliter8-homepod-changes.patch)
Anleitung: [`docs/TOOL_BUILD_AND_PATCH_GUIDE.md`](../../docs/TOOL_BUILD_AND_PATCH_GUIDE.md)

**Kern:** t8006/CPID `0x8006` ist im Upstream bereits implementiert; keine HomePod-Produktstrings; Gate bleibt SecureROM DFU `0x1227` + USB-FS-Host (RP2350 PIO).
