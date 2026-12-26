# STATUS Blunaa - FPV Invaders v2.1.0

Stand 26.12.2026 · v2.1.0 · Fortsetzung von v2.0.0 · Mod-Version 2.1.0

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v2.1.0 | durch Test erzwungen |
| Statuspapier MD + PDF | v1.0 | v2.1.0 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v2.1.0 | Einschätzungen gekennzeichnet |
| JSON-Übergabedatei | v1.2 | v2.1.0 | aktualisiert |
| Tests zu allem Programmierten | v1.3 | v2.1.0 | inkl. ARM-Emulator |

## Brillentest 2.0.0 (zwei Reports, 26.12.)

| Messung (Median je Bild) | Wert |
|---|---|
| Verfolgung | 23 ms |
| Zeichnen | 57 ms |
| Senden | 48 ms |
| Zusammen (berechnet) | rund 130 ms, etwa 7–8 Bilder/s |
| Verfolgt (Zähler am Ende) | 1913 von 2993 Bildern (64 %) |
| Ton | USB-Karte, 48 kHz, 2 Kanäle; laut dir angekommen |

## Erledigt in 2.1.0

| Nr | Vorschlag | Umsetzung | Schalter |
|---|---|---|---|
| F1 | Verfolgung schneller | Ganzzahlen und NEON, dazu Verkleinern und Senden | keiner |
| F2 | Zwei Threads | Kamera/Verfolgung und Spiel/Zeichnen getrennt | Two threads |
| F3 | Weniger zeichnen | HUD und ruhende Waffe als eigene Ebene, nur bei Änderung | Small gun (optional) |
| A1 | Vorausrechnen | vorsichtig: 4/5 der kleineren der letzten zwei Geschwindigkeiten, höchstens 150 ms | Predict movement |
| A2 | Besseres Verfolgen | Shi-Tomasi-Ecken, Lucas-Kanade auf 3 Stufen | Lens correction, steht auf 0 |
| A3 | Ortsgedächtnis | 16 Ansichten; Gegner werden beim Wiedererkennen zurückgesetzt | Remember places |

- Spielregel geändert: ein Gegner außer Sicht bleibt 60 s gemerkt (vorher 8 s gelöscht). Nach 8 s darf ein neuer nachkommen.

## Prüfung am Rechner

| Prüfung | 2.0.0 | 2.1.0 |
|---|---|---|
| Verfolgung: größter Fehler im Schwenk-Test | 0,60 px | 0,58 px |
| Schneller Schwenk | 0,15 px | 0,82 px |
| Näher heran | 0,31 px | 0,57 px |
| Ungesehene Bewegung, dann zurück | nicht möglich | 0,1 px (ohne Gedächtnis 55 px) |
| Näher und zurück (Faktor 1,8) | nicht getestet | 0,04 px Restfehler |
| Laufzeit PC: Verfolgung / Zeichnen / Senden | 3,2 / 3,0 / 2,0 ms | 0,8 / 1,7 / 1,3 ms |

- ⚑ Die Laufzeiten stammen vom PC ohne NEON. Sie sagen nichts Genaues über die Brille.
- ⚑ Schneller Schwenk und Annäherung sind etwas ungenauer als vorher, liegen aber weit innerhalb der Testgrenzen (8 px und 4 px). Testbilder sind gezeichnet, keine Flugbilder.

## Offen

| Thema | Wer |
|---|---|
| Brillentest 2.1.0 mit Report | du |
| Foto oder Aufnahme gerader Linien durch die Brille (Objektivwert messen) | du |
| Besserer Schuss- und Nachladesound | Claude, nächste Version |
| 5 Designvorschläge | Claude, nächste Version |
| Bewertung Marker-Idee, neue Vorschlagslisten | Claude, nächste Version |
| Liste: nur ein Monster gleichzeitig, Pause von einigen Sekunden | vorgemerkt |
| Liste: Code vollständig auf Englisch dokumentieren und kommentieren | vorgemerkt, nicht begonnen |
| Topic, Tag, Mod-Review; Mikrofonton A oder B | du |

## Lücken und Risiken

- ⚑ 2.1.0 nicht auf der Brille getestet. Bildrate, Verzögerung und Wiedererkennung dort unbekannt.
- ⚑ Viele Änderungen auf einmal: ein Fehler ist schwerer zuzuordnen. Schalter helfen beim Eingrenzen; Rückfall auf 2.0.0 ist Commit bb9ca6d.
- ⚑ Wiedererkennung in gleichförmiger Umgebung (Wiese, Wand) kann ausbleiben oder die falsche Ansicht treffen.
- ⚑ Vorausrechnen kann beim Abbremsen kurz überschwingen.
- ⚑ Zwei Threads belegen zwei Kerne; Wirkung auf Wärme und DJI-Oberfläche unbekannt.
