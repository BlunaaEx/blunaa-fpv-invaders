# STATUS Blunaa - FPV Invaders v2.4.2

Stand 27.12.2026 · v2.4.2 · Fortsetzung von v2.4.1 · Mod-Version 2.4.2

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v2.4.2 | durch Test erzwungen |
| Statuspapier MD + PDF | v1.0 | v2.4.2 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v2.4.2 | Einschätzungen gekennzeichnet |
| JSON-Übergabedatei laufend aktuell (dieser Chat) | v2.4.2 | v2.4.2 | eingehalten |
| Tests zu allem Programmierten | v1.3 | v2.4.2 | F-1 bis F-3 mit Test |
| Backlog nummeriert, Rückmeldung je Aufgabe | v2.2.0 | v2.4.2 | eingehalten |
| Vor Löschbefehlen fragen | v1.0 | v2.4.2 | ⚑ einmal verletzt: überflüssige Löschzeile auf nicht vorhandenen Pfad, blockiert, nichts gelöscht |

## Stand

- [x] Analyse: Umbau ist nicht die Ursache (Dokument ANALYSE_LEISTUNG v2.4.2)
- [x] F-1 kein veraltetes Bild mehr in der Warteschlange
- [x] F-2 Grenze für die Monstergröße, abschaltbar
- [x] F-3 ausführlicheres Log
- [x] Zwei Programmtests warteten zu kurz und schlugen sporadisch fehl (auch mit 2.4.1); behoben

## Backlog

| Nr | Aufgabe | Stand |
|---|---|---|
| 1–13 | A1–A3, F1–F3, Sounds, Tests, Doku, Drehansichten, Recherchen | ✅ |
| 14 | Design wählen und bauen (Waffe bleibt mittig) | 🟡 |
| 15 | Eigener Anker je Gegner (Schritt 3) | ❌ |
| 16 | Prüfstand mit Aufnahme (Schritt 2) | ❌ |
| 17 | 50 Bilder/s | 🟡 zurückgestellt |
| 18 | Umbau Schritt 1 | ✅ umgesetzt, Tempo neutral |
| 19 | Auslöser über T15 | ❌ |
| 20 | Test auf der Brille | 🟡 2.4.2 offen |
| 21–26 | Objektivwert, Topic/Tag/Review, Mikrofonton, Repo Upcoming, USB-Treiber, Lizenzklausel | 🟡 |
| 27, 28 | Fremde Datei gelöscht; stehendes Bild | ✅ |
| 29, 30 | Zwei seltene Zeitfehler | 🟡 |
| 31, 32 | Waffensounds, Hintergrundmusik | 🟡 Vorschlag liegt vor |
| 33 | Zeichenzeit klären | ✅ Größe als Haupttreiber am PC; Bestätigung durch Log offen |
| 34 | Log: Höchstwerte ✅, vorherigen Lauf behalten ❌ | 🟡 |
| 35, 36 | Schnelleres Skalieren; Zeichnen auf zwei Kernen | 🟡 Vorschlag |

## Offen bei dir

- [ ] 2.4.2 testen: ein kurzer Flug, dabei auf ein Monster zufliegen; Report schicken
- [ ] Sagen, ob die Größengrenze stört
- [ ] Sounds und Musik auswählen
- [ ] Schritt 2 (Prüfstand) freigeben

## Lücken und Risiken

- ⚑ 2.4.2 ist nicht auf der Brille getestet. Rückfall: 2.4.1 ist Commit 40ecfe2.
- ⚑ Zwei Testläufe „Turning monsters“ an/aus sind nicht mehr nötig: Die Drehansichten kosten am PC nichts zusätzlich.
