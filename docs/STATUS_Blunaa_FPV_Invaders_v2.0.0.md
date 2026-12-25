# STATUS Blunaa - FPV Invaders v2.0.0

Stand 25.12.2026 · v2.0.0 · Fortsetzung von v1.15 · Mod-Version 2.0.0

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v2.0.0 | durch Test erzwungen |
| Statuspapier MD + PDF | v1.0 | v2.0.0 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v2.0.0 | Einschätzungen gekennzeichnet |
| JSON-Übergabedatei | v1.2 | v2.0.0 | aktualisiert |
| Tests zu allem Programmierten | v1.3 | v2.0.0 | Waffen, Ton, Zeichnen neu |

## Erledigt

| Thema | Inhalt |
|---|---|
| Neues Design | übernommen (HUD, animierte Gegner, Waffen) |
| Waffen | PULSE, TWIN ab 5 Abschüssen, NOVA ab 12 |
| Schwere Gegner | Brute (6 Treffer) ab TWIN, Overlord (12 Treffer) ab NOVA |
| Testton | ein Ton je Schuss und Waffe über USB-Tonkarte |
| Marker | 7 Dateien gelöscht (deine Freigabe) |
| Recherche | Bildrate und Verankerung, je 3 Vorschläge |

Gelöscht: src/ar_tags.c, src/ar_tags.h, src/ar_codes.inc, LICENSE-MIT-hdzero, docs/marker_A4.pdf, test/test_marker_pdf.c, test/marker.h. In der Git-Historie weiter vorhanden.

## Offen

| Thema | Wer |
|---|---|
| Brillentest 2.0.0 mit Kopfhörer und Report | du |
| Vorschlag Bildrate (F1–F3) und Verankerung (A1–A3) wählen | du |
| Topic, Tag v2.0.0, Mod-Review | du |
| Mikrofonton: Variante A oder B | du |

## Lücken und Risiken

- ⚑ 2.0.0 nicht auf der Brille getestet; Bildrate unbekannt.
- ⚑ Ton nie auf der Brille abgespielt; nur gegen ein nachgestelltes Gerät getestet.
- ⚑ Gehör: vor dem Aufsetzen Lautstärke prüfen. Der Ton ist auf etwa −19 dB zur Vollaussteuerung begrenzt; wie laut das am Kopfhörer ist, ist unbekannt.
- ⚑ Waffenwerte und Schwellen sind gesetzt, nicht erprobt.
- ⚑ Zusätzliche Gegnerarten werden beim Start gezeichnet; Dauer auf der Brille unbekannt.
