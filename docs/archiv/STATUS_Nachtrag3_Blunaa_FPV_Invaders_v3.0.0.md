# STATUS Nachtrag 3 Blunaa - FPV Invaders v3.0.0

Stand 30.12.2026 · v3.0.0 · zweiter, kurzer Test auf der Brille · am Mod nichts geändert

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v3.0.0 | eingehalten |
| Bestehende Dokumente nicht überschreiben | v1.0 | v3.0.0 | neuer Nachtrag |
| Vor Codeänderung fragen (Befund 58) | v3.0.0 | v3.0.0 | eingehalten |

## Deine Rückmeldung

- ✅ Hintergrundmusik und Soundeffekte sehen und hören sich gut an

## Aus dem Report [1]

- Normaler Mod, 3500 Bilder, 11 Gegner, 10 Abschüsse, kein Absturz im Report
- Tonkarte von Beginn an da: 135 Effekte, 0 Aussetzer, 0 Fehler, 0 abgeschnitten
- Zeit je Bild 44 ms (Median), Zeichnen 25 ms, davon Anzeige 12 ms, Gegner 4 ms
- ⚑ Bild nur in 2231 von 3500 Bildern verfolgt (64 %); im Lauf davor 86 %. Ursache aus dem Log nicht erkennbar.

## Befund 58: warum die Anzeige so teuer ist

| Blöcke (5 s) mit verfolgtem Bild | Anzahl | Zeichenzeit Anzeige (Median) |
|---|---|---|
| über 80 % | 4 | 0,4 ms |
| 50 bis 80 % | 20 | 12,2 ms |
| unter 50 % | 7 | 13,1 ms |

- Im Code wird die **ganze** Anzeige neu gezeichnet, sobald sich ein Wert ändert, auch nur „TRACK“ zu „LOST“.
- Einschätzung: Das häufige Wechseln von TRACK/LOST ist der Hauptgrund. Die Blöcke unterscheiden sich auch in Szene und Spielgeschehen.

## Vorschlag (nicht umgesetzt)

| Nr | Änderung | Wirkung (Einschätzung, ungemessen) | Risiko |
|---|---|---|---|
| 58a | Jedes Anzeigefeld einzeln neu zeichnen | größter Gewinn bei Zeichenzeit | Umbau am Zeichencode |
| 58b | „LOST“ erst nach 0,5 s ohne Verfolgung zeigen | weniger Flackern und Neuzeichnen | Anzeige reagiert später |

Empfehlung (Einschätzung): beide, als 3.0.1.

## Backlog, Änderungen

| Nr | Aufgabe | Stand |
|---|---|---|
| 31, 32 | Waffensounds, Musik | ✅ von dir bestätigt |
| 58 | Anzeige zu teuer | 🟡 Vorschlag liegt vor, deine Freigabe fehlt |
| 60 | Tonkarte spät erkannt | ✅ in diesem Lauf von Beginn an (Einschätzung: vorher später gesteckt) |
| 61 | Ton-Aussetzer | 🟡 in diesem Lauf keine |

## Offen bei dir

- [ ] Freigabe 58a/58b als 3.0.1
- [ ] Bist du in diesem Test geflogen oder schnell geschwenkt?
- [ ] Wärme und Lesbarkeit; 62 (Treffer); Beitragsklausel

## Quellen

1. tinkerglass-Report vom 30.12.2026, 10:47 UTC (von dir)
