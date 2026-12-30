# STATUS Blunaa - FPV Invaders v3.2.0

Stand 30.12.2026 · v3.2.0 · Fortsetzung von v3.1.0 · Umsetzung deiner Antworten

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v3.2.0 | eingehalten, wird geprüft |
| Bestehende Dokumente nicht überschreiben | v1.0 | v3.2.0 | alte Fassungen unverändert in `docs/archiv/` |
| Vor Löschbefehlen fragen | v2.4.0 | v3.2.0 | gelöscht nur `lab/mod.json`, von dir freigegeben |
| Zu allem Programmierten ein Test | v1.0 | v3.2.0 | eingehalten |
| Code-Regeln in CONTRIBUTING.md | v3.1.0 | v3.2.0 | bei jedem Hochladen geprüft |
| Nur belegte Fakten | v1.0 | v3.2.0 | PC-Messungen als solche benannt |

## Umgesetzt

| Nr | Was | Ergebnis |
|---|---|---|
| 64 | Schnelles Schwenken besser verfolgen | ✅ siehe Messung unten |
| 62 | Schüssen ausweichen | ✅ Wer beim Zielen (0,45 s) weit genug fliegt oder schwenkt, wird verfehlt; Anzeige „DODGED“ |
| 65 | Schwierigkeitsgrad | ✅ Einstellung „Difficulty“: Easy, Normal, Hard; Normal wie bisher |
| 66 | Bestwert | ✅ je Schwierigkeitsgrad, bleibt auf der Brille gespeichert, Anzeige bei Game Over |
| 67 | Säge | ✅ „MELEE“ statt „NO AMMO“ |
| 35 | Figuren schneller skalieren | ✅ ARM-Rechenwerk; Farbabweichung höchstens 2 von 255 |
| 48 | Bildschirmtakt | ✅ steht im Log |
| 49 | Anzeigeverzug | ✅ wird auf der eigenen Ebene gemessen und für die Vorausschau genutzt, abschaltbar |
| 68 | Alte Dokumente | ✅ 145 Dateien nach `docs/archiv/` verschoben |
| 69 | `lab/mod.json` | ✅ gelöscht, in der Git-Historie erhalten |
| F-19 | Fehler: ab 5 Stellen lief die Punktzahl in das Wort „SCORE“ | ✅ behoben |

## 64: Messung am PC

Künstliche Bilder, durch die eigene Bewegung verwischt. Anteil verfolgter Bilder:

| Tempo (Pixel je Bild, von 240) | hell, vorher | hell, jetzt | dunkel, vorher | dunkel, jetzt |
|---|---|---|---|---|
| bis 10 | 100 % | 100 % | 0 % | 100 % |
| bis 20 | 45 % | 100 % | 0 % | 100 % |
| bis 40 | 14 % | 100 % | 0 % | 100 % |
| bis 60 | 7 % | 98 % | 0 % | 98 % |

- Hauptursache in der Simulation: Bei schnellem Schwenken verwischt das Bild, und die Merkpunkte verschwinden. Der Suchbereich allein war es nicht.
- Jetzt wird dann das Bild als Ganzes verfolgt. Danach sucht der Mod gezielt nach einer bekannten Ansicht und korrigiert den Rest.
- Szenenwechsel und Rauschen werden nicht für Bewegung gehalten (Test).
- ⚑ Drehung und Zoom fehlen in dieser Notlösung; bei schnellem Rollen bleibt ein Fehler.
- ⚑ Solche Bilder kosten am PC etwa doppelt so viel Verfolgungszeit.
- ⚑ Ob dein Verlust (36 % beim Schwenken) genau daher kam, zeigt erst der nächste Report (Zeile „follow:“).

## Schwierigkeitsgrad

| | Easy | Normal | Hard |
|---|---|---|---|
| Schaden durch Treffer | 50 % | 100 % | 150 % |
| Pause zwischen Angriffen | 1,5-fach | normal | 0,7-fach |
| Leben je Abschuss | 15 | 10 | 5 |
| Nötige Bewegung zum Ausweichen (Anteil der Bildhöhe) | 7 % | 12 % | 20 % |

Diese Werte sind meine Einschätzung. Sag mir nach dem Test, was sich zu leicht oder zu schwer anfühlt.

## Lücken und Risiken

- ⚑ 3.1.0 und 3.2.0 liefen noch nie auf der Brille. Erst am Tisch testen.
- ⚑ 35: Auf der Brille ungemessen. Rechenmodell für den Prozessor: im Inneren der Figur etwa halb so viele Takte (Einschätzung).
- ⚑ 49: Die Messung nimmt an, dass das alte Bild genau dann zurückkommt, wenn das neue erscheint. So beschreibt es der Quelltext von tinkerglass; am Bildschirm nachgemessen ist es nicht. Für die normale Karte gilt weiter der eingestellte Wert.
- Rückfall: 3.1.0 ist Commit 8e0fd54, 3.0.0 ist d89012b.

## Backlog

| Nr | Aufgabe | Stand |
|---|---|---|
| 14, 17, 50 | Design; 50 Bilder/s; 2D-Chip zum Vergrößern | 🟡 bewusst offen |
| 15, 16, 19, 51 | Eigener Anker; Prüfstand; Auslöser über T15; Kamera-Thread | ❌ zurückgestellt |
| 26 | Beitragsklausel A, B oder C | 🟡 deine Entscheidung; derzeit B |
| 56 | „Buy me a coffee“-Link | 🟡 dein PayPal-Link fehlt |
| 57 | tinkerglass-Wechsel | 🟡 nach der nächsten Veröffentlichung |

## Offen bei dir

- [ ] Test nach TESTPLAN v3.2.0, danach Download report
- [ ] PayPal-Link (56) und Beitragsklausel (26)

## Quellen

1. tinkerglass v0.4.0, `mods/pcdisplay/bridge/dispout.c` (Rückgabe der Bilder, 100-Hz-Bildschirm): https://github.com/tinkerglass-org/tinkerglass/tree/v0.4.0
2. Deine tinkerglass-Reports vom 30.12.2026
3. https://github.com/BlunaaEx/blunaa-fpv-invaders
