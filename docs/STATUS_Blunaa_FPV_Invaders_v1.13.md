# STATUS Blunaa - FPV Invaders v1.13

Stand 25.12.2026 · v1.13 · Fortsetzung von v1.12

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Statuspapier MD + PDF | v1.0 | v1.13 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v1.13 | Einschätzungen gekennzeichnet |
| JSON-Übergabedatei | v1.2 | v1.13 | nach jedem größeren Schritt |
| Aufwand bewertet der Nutzer | v1.13 | v1.13 | Bewertung in v1.12 zurückgenommen |

## Mikrofonton über ELRS: machbar als Eigenbau

Korrektur zu v1.12: AirPort war nicht berücksichtigt.

- AirPort: normales ELRS-Paar als transparente serielle Funkstrecke; die Steuerung bleibt unberührt, wenn ein **zweites Paar** verwendet wird [1].

| Teil | Drohne | Boden |
|---|---|---|
| Funk | 2. ELRS-Empfänger (AirPort) | 2. ELRS-Modul als Sender (AirPort) |
| Rechner | Mikrocontroller: Mikrofon abtasten, komprimieren | Mikrocontroller: entpacken |
| Ton | Flywoo AGC-MIC | Kopfhörerausgang |

## Zwei Varianten

| | A: Sprachcodec | B: echter Klang |
|---|---|---|
| Verfahren | Codec 2, 700–3200 bit/s [2] | ADPCM, ca. 32 kbit/s (8 kHz × 4 bit) |
| ELRS-Rate | ab 100 Hz (250 Byte/s) [1] | nur 1000 Hz Full Res (5000 Byte/s) [1] |
| Klang | für Sprache; Motorengeräusch vermutlich unbrauchbar (Einschätzung) | Geräusche erkennbar, Telefonqualität (Einschätzung) |
| Band | auch 868 MHz | 2,4 GHz |

## Arbeitspakete

1. Teileauswahl mit Gewicht und Strom.
2. Bodentest: zwei Module, Datendurchsatz messen.
3. Firmware Aufnahme/Komprimierung, Firmware Wiedergabe, mit Tests.
4. Einbau, Störtest mit Steuerung und O4 ohne Propeller.

## Weg über die T15 selbst

- Zusätzlich geänderte EdgeTX-Firmware für die Tonausgabe; Eignung der T15 nicht geprüft.

## Flags

- ⚑ AirPort: keine Wiederholung verlorener Pakete, Aussetzer möglich [1].
- ⚑ Zwei 2,4-GHz-Strecken: Reichweite stark reduziert; ELRS empfiehlt getrennte Bänder [1].
- ⚑ Gewicht und Strom am 75er-Whoop: nicht berechnet.
- ⚑ Funkregeln (868 MHz Sendezeit, Leistung): nicht geprüft.
- ⚑ Steuerstrecke nie umflashen oder auf AirPort stellen: sie ersetzt sonst die Steuerung [1].

## Offen

- [ ] Entscheidung Variante A oder B
- [ ] Spiel- und Audiotest 0.2.1

## Quellen (Abruf 25.12.2026)

1. https://github.com/ExpressLRS/Docs/blob/master/docs/software/airport.md
2. https://github.com/drowe67/codec2
