# STATUS Blunaa - FPV Invaders v3.1.0

Stand 30.12.2026 · v3.1.0 · Fortsetzung von v3.0.0 (Nachtrag 3) · eine gemeinsame Version statt normal und Lab

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v3.1.0 | eingehalten, wird geprüft |
| Bestehende Dokumente nicht überschreiben | v1.0 | v3.1.0 | neue Dateien |
| Vor Löschbefehlen fragen | v2.4.0 | v3.1.0 | nichts gelöscht; `lab/mod.json` liegt ungenutzt im Repo, Frage an dich |
| Zu allem Programmierten ein Test | v1.0 | v3.1.0 | eingehalten |
| Code-Regeln in CONTRIBUTING.md | v3.1.0 | v3.1.0 | neu, wird bei jedem Hochladen geprüft |
| Nur belegte Fakten | v1.0 | v3.1.0 | Messwerte aus deinen Reports [1]; Einschätzungen gekennzeichnet |

## Stand

- [x] Logs verglichen: Lab war besser, beide Lab-Funktionen sind jetzt in der einen Version
- [x] 58a: jedes Anzeigefeld wird einzeln neu gezeichnet
- [x] 58b: „LOST“ erst nach 0,5 s ohne Verfolgung
- [x] 63: normale Log-Zeilen erscheinen nicht mehr als Fehler
- [x] 59: Akkutemperatur der Brille steht im Log
- [x] Ganzer Code durchgesehen, Fehler behoben (Liste unten), aufgeräumt, dokumentiert
- [x] Alle Tests und die neue Code-Prüfung grün
- [ ] ⚑ Nicht auf der Brille getestet

## Lab oder normale Version?

Verglichen wurde 2.5.1 gegen 2.5.1, je 5-Sekunden-Block, Median. Lab mit beiden Schaltern an.

| Messwert | bewegtes Bild: normal | bewegtes Bild: Lab | ruhiges Bild: normal | ruhiges Bild: Lab |
|---|---|---|---|---|
| Blöcke | 35 | 22 | 25 | 43 |
| Zeichnen | 21 ms | **12 ms** | 16 ms | **0 ms** |
| Verzug Kamera bis Anzeige | 53 ms | **27 ms** | 33 ms | **8 ms** |
| Zeit je Bild | 41 ms | 39 ms | 37 ms | 34 ms |
| übersprungene Bilder je Block | 24 | 19 | 15 | 0 |

- „Bewegt“: unter 90 % der Bilder verfolgt. „Ruhig“: über 95 %. Gegnergröße war ähnlich (rund 230 Pixel).
- Eigene Ebene: rund 6 Minuten, 3168 Bilder, 5338 Verschiebungen, 0 verworfen, 0 Fehler.
- Späte Korrektur: bei Bewegung im Median 53-mal je Block, im Mittel um 16 Pixel. Etwa so weit wäre der Gegner sonst daneben gewesen.
- **Entscheidung:** Lab ist besser. Beide Funktionen sind in 3.1.0 eingeschaltet und einzeln abschaltbar.
- ⚑ Kein Laborvergleich: verschiedene Szenen. Welcher Anteil von welcher der beiden Funktionen kommt, ist nicht getrennt gemessen.
- ⚑ Die eigene Ebene stoppt den DJI-Dienst `dji_arhome`, solange das Spiel läuft (wie PC Display von tinkerglass). Was der Dienst sonst tut, ist nicht dokumentiert.

## Behobene Fehler

| Nr | Fehler | Folge für dich | Beleg |
|---|---|---|---|
| F-4 | Waffe und Vorrat leer: kein Schuss, kein Abschuss, kein Pickup mehr | Spiel blieb hängen, bis du verlierst | Simulation ohne Pickups: 200 von 200 Spielen, nach 14 Abschüssen |
| F-5 | Ausschalten konnte mit eigener Ebene über 3 s dauern, tinkerglass beendet das Programm dann hart | Ebene und DJI-Dienst blieben eventuell hängen | Quelltext beider Seiten; passt zur fehlenden Log-Zeile im Lab |
| F-6 | Videodienst fällt aus: letztes Bild blieb stehen, bis die Ebene zurückgegeben war | eingefrorener Gegner über dem Video | Programmtest |
| F-7 | Verweigerte Ebene wurde jede Sekunde neu geholt | Ruckeln in Schleife | Test |
| F-8 | Nach Videoausfall konnte der Gegner auf der Ebene kurz fehlen | Gegner kurz unsichtbar | Test |
| F-9 | Zielrahmen und Feuerbälle machten die späte Korrektur nicht mit | Rahmen lief dem Gegner nach | Test |
| F-10 | Feuerbälle und Pickups ohne Vorausschau | hingen bei schneller Bewegung nach, auch beim Treffen | Test |
| F-11 | Näher gekommener Gegner sprang beim Wiedererkennen auf die alte Größe zurück | Gegner plötzlich wieder weiter weg | Test |
| F-12 | Ton: zwei Threads griffen ungeschützt auf dieselben Zähler zu | falsche Zahlen im Log möglich | Prüfwerkzeug meldete es |
| F-13 | Spiel konnte auf das Lesen der Musikdatei warten | mögliche Ruckler | Durchsicht |
| F-14 | Status wurde alle 5 s auf den Flash-Speicher geschrieben | unnötige Abnutzung | jetzt nur bei Änderung |
| F-15 | Normale Log-Zeilen als „Error“ angezeigt | rote Zeilen ohne Grund | dein Foto, Test |
| F-16 | Temperatursuche fand 0 Sensoren | Wert fehlte | jetzt Akkutemperatur aus dem DJI-Log |
| F-17 | Testlauf übersprang Tests, die sich nicht übersetzen ließen | Fehler hätten durchrutschen können | behoben |
| F-18 | Vergleichswerkzeug lief seit 3.0.0 nicht mehr | nur intern | behoben |

## Aufgeräumt

- Programmstart, Log und Einstellungen getrennt; `main.c` aus einer langen Funktion in kurze zerlegt
- Lab-Sonderwege, Test-Schriftzug und Ebenen-Auflistung im Log entfernt; doppelte Hilfsfunktionen zusammengelegt
- Eine Anweisung je Zeile, einheitliches Format, ein Wort für Gegner („monster“)
- Nachweis: Das Umformatieren hat den Maschinencode nicht verändert (PC und ARM, alle Dateien verglichen)
- Nachweis: Ein festes Testspiel mit 2600 Bildern läuft nach denselben Regeln wie 3.0.0; ohne Vorausschau gleiches Bild
- Anzeige zeichnen bei flackerndem TRACK/LOST: 0,1 statt 0,8 bis 1,5 ms (PC; auf der Brille ungemessen)
- Neu im Repo: `CHANGELOG.md`, Code-Regeln in `CONTRIBUTING.md`, `test/lint.sh`, erweiterte `docs/ARCHITECTURE.md`

## Verbesserungsvorschläge

| Nr | Vorschlag | Nutzen (Einschätzung) | Aufwand |
|---|---|---|---|
| 64 | Schnelles Schwenken besser verfolgen: größerer Suchbereich | hoch; zuletzt waren nur 64 % der Bilder verfolgt | mittel |
| 62 | Schützen-Gegner: ausweichen möglich statt immer Treffer | hoch, fairer | klein |
| 65 | Schwierigkeitsgrad als Einstellung (leicht, normal, schwer) | mittel | klein |
| 66 | Bestwert speichern und anzeigen | mittel | klein |
| 67 | Säge: „NO AMMO“ durch „MELEE“ ersetzen | klein, sonst missverständlich | sehr klein |
| 16 | Prüfstand mit Videoaufnahme: Verfolgung am PC messen | hoch für 64 | mittel |
| 35 | Skalieren der Figuren mit ARM-Rechenwerk | mittel bei großen Gegnern | mittel |
| 48, 49 | Anzeigeverzug wirklich messen statt schätzen | mittel, genauere Lage | mittel |
| 51 | Kamera-Thread höher priorisieren | unklar | klein |
| 68 | Alte Dokumentfassungen in `docs/archiv/` verschieben | Übersicht im Repo | sehr klein |
| 69 | `lab/mod.json` löschen | Aufräumen | sehr klein, deine Freigabe nötig |
| 56 | „Buy me a coffee“-Link | von dir gewünscht | dein PayPal-Link fehlt |

## Lücken und Risiken

- ⚑ 3.1.0 lief noch nie auf der Brille. Erst am Tisch testen, siehe TESTPLAN v3.1.0.
- ⚑ Zu 38 und 40 (Lab) liegt nur dein Log vor, keine Rückmeldung, wie es aussah.
- ⚑ F-5 bis F-11 sind am PC gefunden, nicht auf der Brille beobachtet.
- ⚑ Akkutemperatur ist nicht die Temperatur des Prozessors.
- Rückfall: 3.0.0 ist Commit d89012b.

## Offen bei dir

- [ ] Antworten auf die Fragen zu den Vorschlägen
- [ ] Test nach TESTPLAN v3.1.0, danach Download report
- [ ] Beitragsklausel A, B oder C (26); derzeit steht B in CONTRIBUTING.md

## Quellen

1. tinkerglass-Reports vom 29.12.2026, 22:54 UTC, und 30.12.2026, 10:13 und 10:47 UTC (von dir)
2. tinkerglass v0.4.0, `device/runtime/tgd/session.c` (3-s-Frist) und `tgd.c` (Akkutemperatur): https://github.com/tinkerglass-org/tinkerglass/tree/v0.4.0
3. https://github.com/BlunaaEx/blunaa-fpv-invaders
