# TESTPLAN Blunaa - FPV Invaders v3.3.0

Stand 31.12.2026 · v3.3.0 · ersetzt den Testplan v3.2.2

## Sicherheit zuerst

- ⚑ Erst am Tisch, Drohne ohne Propeller. Der Mod sendet nichts an die Drohne.
- ⚑ Vor dem Aufsetzen Lautstärke am Kopfhörer niedrig.
- ⚑ In der Web-App nur „Just try it (until restart)“. „Install“ erst, wenn Teil D erfüllt ist.
- ⚑ Sind HUD oder DJI-Anzeigen weg: nicht fliegen, Spiel ausschalten, danach „Own display plane“ ausschalten.

## Vorbereitung

- [ ] https://blunaaex.github.io/blunaa-fpv-invaders/app/ öffnen, Connect, Developer mode
- [ ] Mods → Add or remove mods: „Blunaa - FPV Invaders v3.3.0“ → Just try it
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
| 8 | Neue Töne: Gegner klingen verschieden, Treffer sind zu hören, nichts ist zu laut oder nervt | |

## B. Aufnahme mit Ton

| Nr | Prüfen | Ergebnis |
|---|---|---|
| 9 | Aufnahme starten: weißes Quadrat oben rechts und „SOUND REC“ | |
| 10 | 2 bis 3 Minuten spielen, stoppen, 10 s warten: `FPV_INVADERS/DJI_….wav` ist auf der Karte | |
| 11 | Das Spiel ist im DJI-Video zu sehen, das Video ruckelt nicht | |
| 12 | Zusammengefügt: erster und letzter Schuss passen | |

<h2 style="page-break-before:always">C. Spiel</h2>

Noten 1 (schlecht) bis 5 (gut), oder ✅ / ❌.

| Nr | Prüfen | Ergebnis |
|---|---|---|
| 13 | Langsam schwenken: Gegner bleibt an seinem Platz | |
| 14 | Schnell hin und her schwenken: Gegner ist danach wieder an seinem Platz | |
| 15 | Zielrahmen, Feuerball und Pickup hängen nicht nach | |
| 16 | Schütze zielt, du schwenkst weg: „DODGED“; stillhalten: Treffer | |
| 17 | „Difficulty“ auf Easy und Hard: Unterschied spürbar | |
| 18 | Game Over zeigt „BEST“ oder „NEW BEST“; nach dem Neustart des Spiels ist der Wert noch da | |
| 19 | Ausschalten im Menü: unter 3 s, Bild danach sauber | |
| 20 | 10 Minuten am Stück: kein Abbruch, Wärme der Brille | |

## D. Feste Installation: erst, wenn alles stimmt

- [ ] Nr. 3, 4, 5 und 20 bestanden
- [ ] Report geschickt und von mir ohne Befund zurück
- [ ] In der Web-App alle Mods angehakt, die bleiben sollen, dazu das Spiel
- [ ] „Install“; danach Brille einmal aus- und einschalten: Menü da, Spiel startet nicht von selbst
- ⚑ Startet die Brille nicht richtig: ab dem Einschalten etwa 25 s lang BACK tippen, dann kommt DJIs Menü.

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
