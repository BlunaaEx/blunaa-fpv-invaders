# STATUS Blunaa - FPV Invaders v1.12

Stand 25.12.2026 · v1.12 · Fortsetzung von v1.11

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Statuspapier MD + PDF | v1.0 | v1.12 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v1.12 | Einschätzungen gekennzeichnet |
| JSON-Übergabedatei | v1.2 | v1.12 | nach jedem größeren Schritt |
| Tests zu allem Programmierten | v1.4 | v1.12 | nur Rechner-Tests |
| Vor Löschen fragen | v1.0 | v1.12 | nichts gelöscht |

## Stand

- [x] 0.2.1: schreibt die Audiogeräte der Brille in `game.log` (nur lesen, noch kein Ton) [1]
- [ ] 0.2.0/0.2.1 auf der Brille: nicht getestet

## Sound im Spiel (USB-C)

| Punkt | Befund | Quelle |
|---|---|---|
| Kopfhörer | USB-C, nur mit eingebautem DAC; kein Lautsprecher | [2] |
| Genannt für | Wiedergabe 3D/Panorama und kabelloses Streaming | [2] |
| Ton in der Live-Ansicht | im Handbuch nicht beschrieben | [2] |
| Ton aus einem Mod | offen: braucht ein sichtbares Audiogerät | Test |

## Prüftest Audio

1. Drohne an. App: **Just try it**, Version **v0.2.1**; Mod einschalten.
2. PC-Kabel ziehen, USB-C-Kopfhörer (mit DAC) in die Brille. Brille nicht ausschalten.
3. 20 s warten.
4. Kopfhörer ziehen, PC anschließen, **Download report**.

- ⚑ Ein USB-C-Anschluss: Kopfhörer und PC nicht gleichzeitig.
- ⚑ Tinkerglass-USB-Modus könnte den Kopfhörerbetrieb verhindern (Einschätzung).
- ⚑ Lautstärke niedrig beginnen [2].

## Mikrofonton an die T15

| Punkt | Befund |
|---|---|
| ELRS | Steuerung und Telemetrie, höchstens 9922 bit/s [3]; keine Audiofunktion bekannt |
| Nötig | Zusatzplatine an der Drohne, geänderte ELRS-Firmware beidseitig, Audioausgabe auf der Funke |
| T15 | Händlerseite nennt Ton und Vibration, keine Kopfhörerbuchse [4] |
| Bewertung | mit vertretbarem Aufwand nicht machbar (Einschätzung) |

- Alternative (Einschätzung): eigener Funkweg nur für Ton mit Kopfhörer am Empfänger.

## Offen

- [ ] Audiotest und Spieltest (Report)
- [ ] Markerdateien löschen? (Liste in v1.11)
- [ ] Repository „Upcoming“, USB-Treiber, T15-Trigger

## Quellen (Abruf 25.12.2026)

1. https://github.com/BlunaaEx/blunaa-fpv-invaders
2. https://dl.djicdn.com/downloads/DJI_Goggles_3/20240528/DJI_Goggles_3_User_Manual_EN.pdf
3. https://www.expresslrs.org/info/telem-bandwidth/
4. https://www.rotorama.com/product/jumper-t15
