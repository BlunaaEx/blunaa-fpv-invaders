# STATUS Nachtrag 2 Blunaa - FPV Invaders v3.0.0

Stand 30.12.2026 · v3.0.0 · erster Report von 3.0.0 auf der Brille · am Mod nichts geändert

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v3.0.0 | eingehalten |
| Bestehende Dokumente nicht überschreiben | v1.0 | v3.0.0 | neuer Nachtrag |
| Nur belegte Fakten | v1.0 | v3.0.0 | aus dem Report [1]; Einschätzungen gekennzeichnet |

## Was lief

- ✅ 3.0.0 startet und läuft auf der Brille, kein Absturz im Report
- ✅ Alle 18 Gegnerarten sind erschienen, alle 13 Waffen waren an der Reihe
- ✅ Zweimal Game Over mit Neustart: 9 Abschüsse (1630 Punkte), 27 Abschüsse (8458 Punkte)
- ✅ Pickups für Munition und Leben wurden eingesammelt
- ✅ Kettensäge: beide Sägen haben Abschüsse erzielt
- ✅ Musikdatei gefunden (44100 Hz, mono, 197 s) und einmal wiederholt; 575 Effekte
- Schalter im Lauf: „Small gun“ an, „Coarse large monsters“ an

## Messwerte

| Wert (Median je 5-s-Block) | 3.0.0 |
|---|---|
| Zeit je Bild | 42 ms (90 % unter 51 ms) |
| Zeichnen gesamt | 20 ms |
| davon Gegner und Effekte | 5,6 ms |
| davon Anzeige (HUD) | 7,4 ms |
| Senden | 8 ms |
| Verzug | 49 ms (90 % unter 84 ms) |
| Speicher | ca. 44 MB |

- Zum Vergleich 2.5.1 normal: 39 bis 41 ms je Bild. ⚑ Kein sauberer Vergleich: andere Szene und Schalter.

## Befunde

| Nr | Befund | Einordnung |
|---|---|---|
| 58 | Die Anzeige (HUD) kostet mehr Zeichenzeit als die Gegner | Ursache noch offen; Verbesserung möglich (Einschätzung) |
| 59 | ⚑ Keine Temperatur: das Log fand 0 Sensoren | mein Messweg geht auf der Brille nicht |
| 60 | Die USB-Tonkarte wurde erst im ersten Durchgang erkannt (beim 10. Gegner) | davor stumm; Frage an dich |
| 61 | Ton: 6 Aussetzer, 1 Fehler, 25 von 575 Effekten abgeschnitten | ob hörbar, weißt nur du |
| 62 | Gegner mit Schusswaffen treffen immer, solange sie im Bild sind; im dritten Durchgang sank das Leben ohne eigenen Schuss | so gebaut; Balancing-Frage |

- ⚑ Lab (2.5.1), Ende des früheren Laufs: nach dem Kanalwechsel fehlt jede Zeile zum Zurückgeben der Ebene. Ursache offen; ein Neustart der Brille stellt den Dienst wieder her (Einschätzung).

## Offen bei dir

- [ ] Testplan: Noten zu den 15 Punkten, vor allem Wärme, Lesbarkeit, Ton
- [ ] Tonadapter von Anfang an gesteckt?
- [ ] 62: Treffer so lassen oder Ausweichen ermöglichen?
- [ ] Beitragsklausel A, B oder C

## Quellen

1. tinkerglass-Report vom 30.12.2026, 10:13 UTC (von dir), Logs game.log und tinkerglass.log
