# STATUS Blunaa - FPV Invaders v1.15

Stand 25.12.2026 · v1.15 · Fortsetzung von v1.14

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Statuspapier MD + PDF | v1.0 | v1.15 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v1.15 | Quelle: deine Reports, Tests, CI |
| JSON-Übergabedatei | v1.2 | v1.15 | aktualisiert |
| Tests zu allem Programmierten | v1.3 | v1.15 | neue Tests: Zeichnen, Teil-Neuzeichnen |

## Stand und offen

| Thema | Status |
|---|---|
| Spiel 0.2.1 auf der Brille: Aliens, Schüsse, Treffer | erledigt (game.log) |
| Leitfaden Bereitstellung v1.14 | erledigt |
| Offizieller tinkerglass-Build und Release-Workflow | erledigt, nichts veröffentlicht |
| Neues Design (HUD, 3 animierte Alienarten, Blaster) | Entwurf auf Zweig design-v0.3.0, Tests und CI grün |
| Neu gezeichnet und gesendet wird nur Geändertes; Zeit je Stufe im Log | erledigt (auf dem Zweig) |
| Design als 0.3.0 veröffentlichen | offen: deine Freigabe |
| Brillentest 0.3.0 | offen |
| Ton über USB-C | Gerät erkannt; Wiedergabe offen |
| Topic, Tag, Mod-Review (Versionsanzeige im Katalog) | offen: du |
| Mikrofonton: Variante A oder B | offen: du |
| Ungenutzte Marker-Dateien löschen | offen: deine Freigabe |

## Befunde aus den Reports

| Report (UTC) | game.log | Inhalt |
|---|---|---|
| 02:05 | nein | nur tinkerglass-Logs |
| 11:23 und 11:24 (ein Lauf) | ja | 33 Schüsse, 11 Treffer-Abschüsse; USB-Audiogerät erkannt |
| 17:05 | ja | 21 Schüsse, 7 Abschüsse (letzte Zeile) |

- Mod 0.2.1, Firmware 01.00.1600. Je zwei deiner acht Dateien sind identisch (vier Reports).
- Zeit je Bild im Spiel meist 72–94 ms, also rund 11–14 Bilder/s (berechnet).
- Kameraverfolgung: 2848 von 3310 Bildern (11:24), 586 von 1338 (17:05, Helligkeit 25–58).
- Tonkarte 1: „GeneralPlus USB Audio Device“ mit Wiedergabe (pcmC1D0p) und Aufnahme (pcmC1D0c).

## Lücken

- ⚑ Design 0.3.0 nicht auf der Brille getestet. Zeichnen auf dem Testrechner: 5,0 ms statt 0,3 ms; Senden 2,3 ms statt 3,9 ms. Die Bildrate auf der Brille kann sinken.
- ⚑ Wo die 72–94 ms entstehen, zeigen die Reports nicht; 0.3.0 schreibt track/draw/send ins Log.
- ⚑ game.log sagt nichts darüber, wie das Bild aussah.
- ⚑ Ob Töne über den Adapter abgespielt werden können: nicht getestet.
- ⚑ Letzte Logzeile „the channel changed“: Folgen aus dem Log nicht bestimmbar.
