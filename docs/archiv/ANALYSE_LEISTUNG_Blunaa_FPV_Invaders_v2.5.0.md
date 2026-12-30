# ANALYSE LEISTUNG Blunaa - FPV Invaders v2.5.0

Inhalt unverändert (Versionsgleichstand). 2.5.0 ändert die Zeichenzeit des normalen Mods nicht.

Inhalt unverändert (Versionsgleichstand). Änderungen an der Zeichenzeit in 2.4.4: siehe STATUS v2.5.0.

Inhalt unverändert gegenüber v2.4.2 (Versionsgleichstand); die Fixes stammen aus 2.4.2. Nachtrag zu Vorschlag 35: siehe STATUS v2.5.0.

Stand 27.12.2026 · v2.5.0 · Frage: Hat der Umbau (2.4.0) den Mod langsamer gemacht?

## Antwort

- **Nein.** Alte (2.3.0) und neue Version führen für dasselbe Spiel praktisch gleich viele Rechenschritte aus und erzeugen dasselbe Bild.
- **Gebracht hat der Umbau an Tempo auch nichts.** Das war nicht sein Zweck: Er ordnet den Code, macht ihn lesbar und prüfbar und ist die Vorarbeit für Schritt 2 (Prüfstand) und 3 (eigener Anker).
- Die höheren Zeiten in deinem 2.4.0-Log haben andere Ursachen (unten).

## Prüfung des Umbaus

| Prüfung | Ergebnis |
|---|---|
| Rechenschritte, 2600 Bilder gleiches Spiel (PC, clang -O3, valgrind) | 2.3.0: 90 589 006 965 · 2.4.1: 90 591 114 355 · Unterschied 0,002 % |
| Ausgabe (Spielwelt, Bild, Überlagerung) | identisch |
| ARM-Maschinencode: Grafik, Figuren, Ton, Verfolgung, Kamera | identisch |
| ARM-Maschinencode: Spielregeln, Zeichnen, HUD | anders angeordnet, weil auf neue Dateien verteilt; Rechenschritte siehe Zeile 1 |
| Hauptschleife | gleicher Ablauf, nur in Dateien getrennt (durchgesehen) |

- ⚑ Verglichen wurde mit eigenem Übersetzen, nicht mit den ausgelieferten Programmen: Die Netzsperre erlaubt den Download der CI-Pakete nicht, und der offizielle Compiler (Android NDK) fehlt hier.

## Ursache 1: große Monster kosten viel Zeichenzeit

- Ein Monster startet mit 14–24 % der Bildhöhe (schwere bis rund 40 %) und wächst, wenn du darauf zufliegst, bis zur vollen Bildhöhe.

| Monstergröße (Pixel) | 150 | 250 | 400 | 600 | 1080 |
|---|---|---|---|---|---|
| Zeichnen (ms, PC) | 0,4 | 0,9 | 2,2 | 5,1 | 12,4 |
| Senden (ms, PC) | 0,2 | 0,5 | 1,2 | 3,0 | 6,7 |

- Die Werte sind vom PC; die Brille ist langsamer, die Verhältnisse sind der Anhaltspunkt.
- 93 % der Zeichenarbeit bei großem Monster ist das Skalieren der Figur.
- Die Drehansichten aus 2.3.0 kosten dasselbe wie die Frontansicht und scheiden aus.
- ⚑ Einschätzung: Das erklärt den Anstieg in deinem Log wahrscheinlich. Beweisen lässt es sich nicht, weil die Größe nicht protokolliert war. Ab 2.4.2 steht sie im Log.

## Ursache 2: wartendes Bild ließ den Verzug steigen

- Die Kamera-Seite legte ein fertig verfolgtes Bild ab und wartete. Brauchte das Zeichnen länger als 33 ms, wurde dieses Bild alt, bevor es verwendet wurde.
- Das passt zum Log: Median-Verzug 66 ms, Spitzen bis 311 ms in Abschnitten mit Schüssen und hoher Bildzeit.
- Diesen Ablauf gibt es seit 2.1.0, er kommt nicht vom Umbau.

## Umgesetzte Fixes in 2.4.2

| Nr | Fix | Beleg am PC | Sichtbar für dich |
|---|---|---|---|
| F-1 | Neuere Bilder werden mit dem wartenden zusammengefasst, keine Bewegung geht verloren | Simulation mit langsamem Spiel: Alter des Bildes 149 → 28–32 ms | weniger Nachziehen |
| F-2 | Monster wird höchstens halb so hoch wie das Bild gezeichnet; die Spielwelt rechnet mit der echten Größe weiter | bei 540 statt 1080 Pixeln rund 2,5–3 mal weniger Zeichnen und Senden | ⚑ sehr nahe Monster wachsen nicht weiter |
| F-3 | Log je 5 s: schlechtestes Bild, größtes Monster, zusammengefasste Bilder | Programmtest | nur im Log |

- F-2 abschalten: Einstellungen → „Largest monster“ → „Whole picture“. Dann wie 2.4.1.
- Mit „Whole picture“ ist das Verhalten nachweislich identisch zu 2.4.1 (PC und ARM-Nachbildung).

## Weitere Möglichkeiten (nicht umgesetzt)

| Nr | Vorschlag | Nutzen | Preis |
|---|---|---|---|
| 35 | Figuren-Skalierung mit ARM-Rechenwerk (NEON) | Einschätzung: bis etwa doppelt so schnell, Bild gleich | Aufwand, Messung nur auf der Brille |
| 36 | Zeichnen auf zwei Kerne verteilen | Einschätzung: bei großen Monstern bis etwa 1,8 mal schneller | mehr Wärme |

## Lücken und Risiken

- ⚑ 2.4.2 ist nicht auf der Brille getestet. Kein Wert hier ist auf der Brille gemessen, außer den Zahlen aus deinem Log.
- ⚑ Die Simulation zu F-1 liefert Bilder nicht genau wie der Empfänger der Brille.
- Rückfall: 2.4.1 ist Commit 40ecfe2.
