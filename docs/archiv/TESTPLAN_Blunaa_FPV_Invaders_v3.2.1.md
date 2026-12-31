# TESTPLAN Blunaa - FPV Invaders v3.2.1

Stand 30.12.2026 · v3.2.1 · ersetzt den Testplan v3.2.0

## Sicherheit zuerst

- ⚑ Erst am Tisch, Akku ohne Propeller. Der Mod sendet nichts an die Drohne.
- ⚑ Vor dem Aufsetzen Lautstärke am Kopfhörer niedrig.
- ⚑ In der Web-App nur „Just try it (until restart)“, nie Install.
- ⚑ Sieht das Bild falsch aus: „Own display plane“ ausschalten oder die Brille neu starten.

## Vorbereitung

- [ ] https://blunaaex.github.io/blunaa-fpv-invaders/app/ öffnen, Connect, Developer mode
- [ ] Mods → Add or remove mods: „Blunaa - FPV Invaders v3.2.1“ → Just try it
- [ ] Musikdatei auf der Mod-Seite hochladen, falls sie fehlt
- [ ] microSD in die Brille, USB-C-Tonadapter anstecken

## A. Aufnahme mit Ton (neu)

| Nr | Prüfen | Ergebnis |
|---|---|---|
| 1 | Spiel starten, dann in der Brille aufnehmen: weißes Quadrat oben rechts und „SOUND REC“ erscheinen | |
| 2 | 2 bis 3 Minuten spielen, Aufnahme stoppen, noch 10 s warten | |
| 3 | Auf der Karte liegt `FPV_INVADERS/DJI_….wav` mit dem Namen des Videos | |
| 4 | Das Spiel ist im DJI-Video zu sehen, das Video ruckelt nicht | |
| 5 | Zusammengefügt: Der erste Schuss passt | |
| 6 | Zusammengefügt: Der letzte Schuss passt auch | |
| 7 | Nur wenn 1 nicht klappt: „Whole game“, erst aufnehmen, dann Spiel starten | |

<h2 style="page-break-before:always">B. Spiel</h2>

Noten 1 (schlecht) bis 5 (gut), oder ✅ / ❌.

| Nr | Prüfen | Ergebnis |
|---|---|---|
| 8 | Gegner sieht sauber aus (keine Kästen, kein Flackern) | |
| 9 | Langsam schwenken: Gegner bleibt an seinem Platz | |
| 10 | Schnell hin und her schwenken: Gegner ist danach wieder an seinem Platz | |
| 11 | Dunkler Raum: Gegner bleibt trotzdem stehen | |
| 12 | Zielrahmen, Feuerball und Pickup hängen nicht nach | |
| 13 | Schütze zielt, du schwenkst weg: „DODGED“; stillhalten: Treffer | |
| 14 | „Difficulty“ auf Easy und Hard: Unterschied spürbar | |
| 15 | Game Over zeigt „BEST“ oder „NEW BEST“; nach dem Neustart des Spiels ist der Wert noch da | |
| 16 | „Measure display delay“ aus und an: wann sitzt der Gegner besser? | |
| 17 | DJI-Anzeige und DJI-Menü während des Spiels normal | |
| 18 | Ausschalten im Menü: unter 3 s, Bild danach sauber | |
| 19 | Wärme der Brille nach 10 Minuten | |

## Danach

- [ ] Brille noch nicht neu starten
- [ ] Download report, Datei schicken, dazu die ausgefüllten Tabellen

## Was ich im Report suche

| Zeile beginnt mit | Aussage |
|---|---|
| recording: | ob der Mod Karte und laufende Aufnahme sieht, Name und Länge der Tondatei |
| follow: | wie oft nur das ganze Bild verfolgt wurde, schnellste Bewegung |
| anchor: | späte Korrekturen und gemessener Anzeigeverzug |
| screen:, drawing per frame:, machine: | Bildschirmtakt; Zeichenzeit; Speicher und Akkutemperatur |
