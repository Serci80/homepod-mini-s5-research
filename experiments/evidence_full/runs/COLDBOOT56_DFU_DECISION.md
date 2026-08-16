# Coldboot #5/#6 vs DFU-Entry-Watch — Entscheidung

**Datum:** 2026-07-16

## Frage
Reicht `20260715_212244_coldboot_5` / `20260715_213428_coldboot_6` als Consumer-Coldboot-DFU-Nachweis (5 s Power-Loss + ≥50 ms Poll ab Wiederanstecken)?

## Befund

| Run | Zweck | USB-Sampling | Power-Loss gemessen? | 50 ms ab Re-Attach? |
|-----|-------|--------------|----------------------|---------------------|
| #5 Netzteil | AirPlay/RTSP | Sparse: ~60–150 s zwischen Probes | Kaltstart ja, aber **USB=none Endzustand** (kein Mac-Reattach) | ❌ |
| #6 Mac-USB | AirPlay/RTSP Gate | Sparse: `immediate` einmalig, dann ~67 s | Operator-Fenster grob; **kein** kontinuierlicher Poll | ❌ |

`service_timeline.csv` / `timeline.csv` = wenige Zeilen, Intervall **≫ 50 ms**. Kein `0x1227`-Watch.

## Entscheidung

**Nicht SKIP** für den DFU-Coldboot-Pfad → genau **ein** finaler Watch (`*_securerom_coldboot_FINAL`).

Danach: Consumer-Coldboot-Pfad **geschlossen**, unabhängig vom DFU-Ergebnis — keine Wiederholungen.
