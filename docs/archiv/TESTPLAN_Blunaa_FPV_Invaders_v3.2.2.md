# TESTPLAN Blunaa - FPV Invaders v3.2.2

Stand 31.12.2026 · v3.2.2 · ersetzt den Testplan v3.2.1

## Sicherheit zuerst

- ⚑ Erst am Tisch, Akku ohne Propeller. Der Mod sendet nichts an die Drohne.
- ⚑ Vor dem Aufsetzen Lautstärke am Kopfhörer niedrig.
- ⚑ In der Web-App nur „Just try it (until restart)“, nie Install.
- ⚑ Sind HUD oder DJI-Anzeigen weg: nicht fliegen, Spiel ausschalten, danach „Own display plane“ ausschalten.

## Vorbereitung

- [ ] https://blunaaex.github.io/blunaa-fpv-invaders/app/ öffnen, Connect, Developer mode
- [ ] Mods → Add or remove mods: „Blunaa - FPV Invaders v3.2.2“ → Just try it
- [ ] microSD in die Brille, USB-C-Tonadapter anstecken
- [ ] „Record game sound“ auf „With the DVR“ stellen (stand zuletzt auf Off)

## A. Die Korrekturen (neu)

| Nr | Prüfen | Ergebnis |
|---|---|---|
| 1 | Spiel starten, solange die Drohne aus ist: „WAITING FOR VIDEO“ erscheint | |
| 2 | Drohne einschalten: Das Spiel startet von selbst | |
| 3 | HUD, Waffe und DJI-Anzeigen sind da, der Gegner auch | |
| 4 | tinkerglass-Menü während des Spiels öffnen: sichtbar und bedienbar | |
| 5 | Spiel dreimal aus- und einschalten: jedes Mal alles da | |
| 6 | Musik kommt neben den Effekten besser heraus | |
| 7 | Ruckelt es weniger als vorher? | |

## B. Aufnahme mit Ton

| Nr | Prüfen | Ergebnis |
|---|---|---|
| 8 | Aufnahme starten: weißes Quadrat oben rechts und „SOUND REC“ | |
| 9 | 2 bis 3 Minuten spielen, stoppen, 10 s warten: `FPV_INVADERS/DJI_….wav` ist auf der Karte | |
| 10 | Das Spiel ist im DJI-Video zu sehen, das Video ruckelt nicht | |
| 11 | Zusammengefügt: erster und letzter Schuss passen | |

<h2 style="page-break-before:always">C. Spiel</h2>

Noten 1 (schlecht) bis 5 (gut), oder ✅ / ❌.

| Nr | Prüfen | Ergebnis |
|---|---|---|
| 12 | Langsam schwenken: Gegner bleibt an seinem Platz | |
| 13 | Schnell hin und her schwenken: Gegner ist danach wieder an seinem Platz | |
| 14 | Zielrahmen, Feuerball und Pickup hängen nicht nach | |
| 15 | Schütze zielt, du schwenkst weg: „DODGED“; stillhalten: Treffer | |
| 16 | „Difficulty“ auf Easy und Hard: Unterschied spürbar | |
| 17 | Game Over zeigt „BEST“ oder „NEW BEST“; nach dem Neustart des Spiels ist der Wert noch da | |
| 18 | Ausschalten im Menü: unter 3 s, Bild danach sauber | |
| 19 | Wärme der Brille nach 10 Minuten | |

## Danach

- [ ] Download report, bevor die Brille neu startet, und die Datei schicken. Es sind jetzt sechs Läufe drin.

## Was ich im Report suche

| Zeile beginnt mit | Aussage |
|---|---|
| FPV Invaders | Version und Startzeit jedes Laufs |
| plane: | ob DJIs Oberfläche im Weg lag und verschoben wurde |
| card: | ob das HUD-Bild im Arbeitsspeicher liegt |
| worst frame: | welcher Teil bei einem Hänger wie lange gebraucht hat |
| recording: | ob der Mod Karte und laufende Aufnahme sieht |
