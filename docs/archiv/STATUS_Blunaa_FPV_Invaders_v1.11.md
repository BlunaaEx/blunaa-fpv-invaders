# STATUS Blunaa - FPV Invaders v1.11

Stand 25.12.2026 · v1.11 · Fortsetzung von v1.10

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Statuspapier MD + PDF, fortlaufend versioniert | v1.0 | v1.11 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v1.11 | Einschätzungen gekennzeichnet |
| JSON-Übergabedatei | v1.2 | v1.11 | nach jedem größeren Schritt |
| Tests zu allem Programmierten im Repo | v1.4 | v1.11 | nur Rechner-Tests |
| Versionsnummer im Mod-Namen | v1.7 | v1.11 | per Test geprüft |
| Vor großen Änderungen fragen | v1.10 | v1.11 | 0.2.0 freigegeben |
| Vor Löschen fragen | v1.0 | v1.11 | nichts gelöscht |

## Stand

- [x] 0.2.0 veröffentlicht; Tests und Build erfolgreich [1]
- [x] Zufällige Aliens ohne Marker, höchstens 3; Kameraverfolgung aus dem Bild
- [x] HUD: TRACK/LOST, Anzahl, Blaster, Punkte, 8 Schuss, automatisches Nachladen, Randmarken
- [x] Verfolgung mit künstlichen Bildern: Fehler unter 1 px in allen Testfällen [1]
- [x] Lizenz: AGPL-3.0-or-later + Namensnennung nach Abschnitt 7(b) (`NOTICE`), `CONTRIBUTING.md` [1]
- [ ] 0.2.0 auf der Brille: nicht getestet
- Flugdaten und Töne: auf deinen Wunsch gestrichen

## Testen (0.2.0)

1. App neu laden, **Just try it (until restart)**; Name muss **v0.2.0** zeigen.
2. Mod einschalten, 3 s Testbild.
3. Drohne ruhig auf eine strukturierte Umgebung richten; Licht an.
4. Langsam schwenken: Aliens sollen mit der Umgebung wandern.
5. Fadenkreuz auf Alien halten.
6. Vor dem Neustart: **Download report** (enthält Verfolgungsquote und Zeit je Bild).

## Lizenz: was gilt

| Regel | Inhalt |
|---|---|
| Nennung | "Blunaa - FPV Invaders by Blunaa (GitHub BlunaaEx)" bleibt erhalten |
| Geltung | nur Material, an dem du Urheberrecht hast; fremde Teile behalten ihre Lizenz |
| Beiträge | AGPL + Zusatz; zusätzlich darfst du Beiträge anders lizenzieren |

- ⚑ Beitrags-Klausel (Punkt 3) kann Mitwirkende abschrecken; auf Wunsch streichbar.
- ⚑ Bis 0.1.3 veröffentlichte Stände bleiben unter den damaligen Bedingungen nutzbar.
- ⚑ Schutz rein KI-erzeugten Codes ist zweifelhaft; Rechte evtl. nicht durchsetzbar.
- ⚑ Keine Rechtsberatung.

## Recherche: Mikrofon an der Drohne, Ton an der Brille

**Ergebnis: auf dem gewünschten Weg nach heutigem Kenntnisstand nicht machbar.**

| Punkt | Befund | Quelle |
|---|---|---|
| Kopfhörer an Goggles 3 | ja, USB-C mit eingebautem DAC; kein Lautsprecher | [2] |
| Ton über O4 | O4 Pro: kein Ton (Test); O4-Handbuch nennt keinen Audio-Eingang | [3] [4] |
| Freie UARTs | UART2 und UART3 (GOKU F405 HD AIO V2) | [5] [6] |
| Mikrofon | Flywoo AGC-MIC: VTX-Mikrofon, 5 V | [7] |
| Ton über ELRS | höchstens 9922 bit/s Telemetrie; Ziel ist die Funke, nicht die Brille | [8] |

- Mikrofon liefert ein Analogsignal (Einschätzung nach Bauart); UARTs sind digital: Zusatzplatine nötig.
- Brille empfängt nur die O4-Strecke. Ein Weg dorthin bräuchte geänderte Betaflight-Software und sehr wenig Datenrate (Einschätzung).
- Vorhandene Live-Audio-Mods: nur Goggles V1/V2 mit Air Unit mit eigenem Mikrofon [9].
- TBS Crossfire selbst: Datenrate nicht geprüft.

**Alternative (Einschätzung):** eigener Funkweg nur für Ton: Mikrofon an analogen 5,8-GHz-Sender, Kopfhörer am Empfänger. Ohne Brille.

- ⚑ Zusatzgewicht, Strom, Wärme; mögliche Störung der O4-Strecke.
- ⚑ Zweiter Sender: Frequenz- und Leistungsregeln beachten (nicht geprüft).
- ⚑ Motorenlärm wird das Mikrofon stark übersteuern (Einschätzung).

## Flags zum Spiel

- ⚑ Aliens können driften; nach Flips, im Dunkeln oder vor glatten Flächen Position verloren.
- ⚑ Im Bild sichtbare Teile der Drohne können die Verfolgung stören (Einschätzung).
- ⚑ Rechenzeit auf der Brille unbekannt.

## Offen

- [ ] Test 0.2.0
- [ ] Ungenutzte Markerdateien löschen? (nur nach Freigabe): `src/ar_tags.c`, `src/ar_tags.h`, `src/ar_codes.inc`, `LICENSE-MIT-hdzero`, `docs/marker_A4.pdf`, `test/test_marker_pdf.c`, `test/marker.h`
- [ ] Repository „Upcoming“, USB-Treiber, T15-Trigger

## Quellen (Abruf 25.12.2026)

1. https://github.com/BlunaaEx/blunaa-fpv-invaders
2. https://dl.djicdn.com/downloads/DJI_Goggles_3/20240528/DJI_Goggles_3_User_Manual_EN.pdf
3. https://oscarliang.com/dji-o4-air-unit-pro/
4. https://hobbydrone.cz/user/related_files/dji_o4_air_unit_series_user_manual_v1_en.pdf
5. https://www.rotorama.cz/assets/docs/cac8abdc3da3079fa11a57ba390c81ba/40316-1/manual-flywoo-goku-f405-hd-v2-en.pdf
6. https://ardupilot.org/copter/docs/common-flywoof405hd.html
7. https://flywoo.net/products/flywoo-agc-mic-nano-automatic-gain-control-vtx-microphone
8. https://www.expresslrs.org/info/telem-bandwidth/
9. https://github.com/funneld/djifpv_live_audio_V2
