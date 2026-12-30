# STATUS Nachtrag Blunaa - FPV Invaders v3.0.0

Stand 30.12.2026 · v3.0.0 · Ergänzung zu STATUS v3.0.0 · am Mod nichts geändert

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v3.0.0 | eingehalten |
| Bestehende Dokumente nicht überschreiben | v1.0 | v3.0.0 | deshalb Nachtrag |
| Vor Aktualisierungen fragen | v2.0.0 | v3.0.0 | tinkerglass nicht aktualisiert |
| Nur belegte Fakten mit Quelle | v1.0 | v3.0.0 | Einschätzungen gekennzeichnet |

## Stand

- [x] 3.0.0 veröffentlicht (Commit d89012b); Tests und Web-App-Build grün [1]; nicht auf der Brille getestet

## tinkerglass-Update

| Punkt | Befund |
|---|---|
| Neueste Veröffentlichung | 0.4.0 vom 14.12. [2]. Die nutzen wir. |
| Neuer nur im Entwicklungsstand | „Unreleased“, SDK 1.10.0, Stand 29.12. [3] |
| Empfehlung (Einschätzung) | jetzt nicht wechseln |

| Nr | Was sich im Entwicklungsstand ändert [3] | Folge für uns |
|---|---|---|
| 1 | Jede Installation ist dauerhaft; „Try until restart“ entfällt | ⚑ wichtigster Grund dagegen: unser Testweg ohne Festinstallation fällt weg |
| 2 | Nicht veröffentlicht, ändert sich laufend | kein fester Stand zum Testen |
| 3 | Report-Format jetzt 2 | ⚑ unser Zusatz für game.log im Report kann brechen (Einschätzung, nicht gebaut) |
| 4 | Zwei neue USB-Schnittstellen; PC Display 0.6.0, Screen Cast 0.5.0 | andere Mods brauchen neue Versionen |
| 5 | Laufende RAM-Version muss erst durch Neustart enden | vor dem Wechsel Brille neu starten |
| 6 | Desktop-App; unter Windows mit dem USB-Treiber von DJI Assistant 2 | Vorteil: könnte dein Zadig-Problem (25) lösen (Einschätzung, ungetestet) |

## Log 2.5.1, normaler Mod (29.12.)

| Messwert (Median je 5-s-Block) | Vorletzter Lauf | Letzter Lauf |
|---|---|---|
| Zeit je Bild | 39 ms | 40–41 ms |
| Zeichnen | 18 ms | 15–22 ms |
| Verzug | 63 ms | 33–59 ms |
| Bild verfolgt | 6016 von 7198 | 6696 von 7744 |
| Abschüsse | 20 | 15 |

- Beide Läufe endeten mit „drone: the channel changed / media service died“.
- Kein Absturz im Report. Temperatur wird von 2.5.1 nicht geloggt.

## Log 2.5.1 Lab (29.12., ca. 4 Minuten)

| Messwert (Median je 5-s-Block) | 38 und 40 aus | 38 und 40 an |
|---|---|---|
| Blöcke | 4 (ca. 20 s) | 45 (ca. 4 min) |
| Zeit je Bild | 34 ms | 35 ms |
| Zeichnen | 9,5 ms | 5 ms |
| Senden | 5 ms | 4 ms |
| Verzug | 18 ms | 14 ms |

- ✅ Eigene Ebene läuft auf der Hardware: 1996 Bilder, 3242 Verschiebungen, 0 verworfen, 0 Fehler (Stand letzte Zeile).
- ✅ Späte Korrektur greift: im Median 38 Korrekturen je Block, im Mittel 8 px auf der 1440 px breiten Karte.
- Zeit je Bild bleibt gleich; die Kamera liefert etwa 30 Bilder/s (Einschätzung: das begrenzt).
- ⚑ Kein sauberer Vergleich: Kontrolle nur 20 s, andere Szene und Helligkeit, „Coarse large monsters“ bei „an“ zugeschaltet.
- ⚑ 38 allein und 40 allein kommen nicht vor.
- ⚑ Die Zeile zum Zurückgeben der Ebene und zum Neustart von „dji_arhome“ fehlt; das Log endet im laufenden Spiel.
- USB-Tonkarte wurde während des Laufs erkannt und später wieder entfernt.
- Erster Block: längstes Bild 2,8 s (Einschätzung: Testbild beim Start).

## Offen bei dir

- [ ] Wie sah 38 + 40 aus: haftet besser, Bildfehler, DJI-Menü bedienbar, Bild nach dem Ausschalten sauber?
- [ ] 3.0.0 nach Testplan testen

## Backlog, neu

| Nr | Aufgabe | Stand |
|---|---|---|
| 56 | „Buy me a coffee“-PayPal-Link: Mod-Seite, GitHub, README | ❌ für später; dein PayPal-Link fehlt |
| 57 | tinkerglass-Wechsel neu bewerten, sobald eine Version nach 0.4.0 erscheint | 🟡 |

## Quellen (abgerufen 29.–30.12.2026)

1. https://github.com/BlunaaEx/blunaa-fpv-invaders
2. https://github.com/tinkerglass-org/tinkerglass/releases/tag/v0.4.0
3. https://github.com/tinkerglass-org/tinkerglass/blob/main/CHANGELOG.md
