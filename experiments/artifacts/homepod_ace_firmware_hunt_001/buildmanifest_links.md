# BuildManifest — Ace / Portcontroller-Bezüge

**IPSW:** AudioAccessory5,1 26.5 (23L471) und 26.6 (23L773)  
**DeviceClass:** b520ap · ApChipID `0x8006` · ApBoardID `0x22`

## Ergebnis

| Prüfung | 26.5 | 26.6 | Label |
|---------|------|------|-------|
| Needle Ace/CD32/USBPort/UARP/ZACE/HPM/UVDM in Manifest-Strings | 0 | 0 | FAKT |
| Manifest-Komponente für Portcontroller-FW | keine | keine | FAKT |
| iBSS/iBEC Pfade | `Firmware/dfu/iBSS\|iBEC.b520.RELEASE.im4p` | gleich | FAKT |
| `Personalize` iBSS | True | True | FAKT |
| `ApInRomDFU` in RestoreRequestRules | vorhanden (iBSS/iBEC/…) | vorhanden | FAKT |

## Interpretationsgrenze

BuildManifest belegt **AP**-DFU/Restore-Personalization, **nicht** Ace-Flash-Images.  
`usbc-flash-update` existiert nur im DeviceTree, nicht als Manifest-Payload-Key.
