# Wo ist SecureROM-DFU (`0x1227`)? — Fundlage

**Frage:** SecureROM-DFU „finden“ (nicht checkm8 ohne DFU).

## Kurzantwort

Am **Consumer-USB-C** dieses mini erscheint SecureROM-DFU **nicht**.  
„Gefunden“ ist nur der **Apple-interne Entry-Kanal**: **MRE + physisches SWD/Astris-Fixture**.  
Öffentliche Gen1-Bottom-Pogo-Adapter gelten für **AudioAccessory1,x**, nicht belegt für **AudioAccessory5,1**.

## Was geschlossen ist (Consumer)

| Versuch | `0x1227` |
|---------|----------|
| Soft Recovery / Soft-Reboot / Coldboot / Restore / PutIntoDFU ohne MRE / Hulk | 0× |

## Was den Entry erklärt (Evidenz)

```
SecureROM entscheidet DFU
        ▲
        │ nur hier entsteht USB 0x1227
        │
MREPutIntoDFU(swdName)  ← braucht libMobileRestoreInternalExtensions
        ▲
Gorilla/Kong/Kanzi/… SWD-Fixture am Debug-Interface
```

IPSW kennt DFU-Payloads (`iBSS.b520`) und `ApInRomDFU` — das ist **Personalization nach** Entry, nicht der Schalter.

## Was noch offen ist (nicht am Soft-USB)

1. Physische SWD-/Strap-/Testpads am B520 (Teardown, Pinout unbekannt)
2. Ob Retail-Fusing jemals ROM-DFU ohne Fixture erlaubt
3. DeviceTree/LLB-Strings aus full IPSW — lokale IPSW-Kopie **kaputt/unvollständig** (`zip: not a valid zip file`), Analyse ausstehend nach intakter IPSW

## Nicht verwechseln

| Ding | ≠ SecureROM-DFU |
|------|-----------------|
| Gen1 Bottom-Debug-USB (homepwn) | anderes Produkt |
| PortDFU `0xF014` | Ace3 Mac-Port |
| Fillmore „enter DFU“ | nRF/BT |
| Recovery `0x1281` | iBoot, nicht ROM |

## Nächster sinnvoller Schritt

Intakte IPSW → `DeviceTree.b520ap` / `LLB` / `iBoot` strings; parallel passives Pad-Inventar.  
Kein Soft-/Restore-/PutIntoDFU-Repeat.
