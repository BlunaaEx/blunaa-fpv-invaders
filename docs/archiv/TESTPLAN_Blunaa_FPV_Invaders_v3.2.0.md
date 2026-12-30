# TESTPLAN Blunaa - FPV Invaders v3.2.0

Stand 30.12.2026 · v3.2.0 · ersetzt den Testplan v3.1.0

## Sicherheit zuerst

- ⚑ Erst am Tisch, Akku ohne Propeller. Der Mod sendet nichts an die Drohne.
- ⚑ Vor dem Aufsetzen Lautstärke am Kopfhörer niedrig.
- ⚑ In der Web-App nur „Just try it (until restart)“, nie Install.
- ⚑ Sieht das Bild falsch aus: „Own display plane“ ausschalten oder die Brille neu starten.

## Vorbereitung

- [ ] https://blunaaex.github.io/blunaa-fpv-invaders/app/ öffnen, Connect, Developer mode
- [ ] Mods → Add or remove mods: „Blunaa - FPV Invaders v3.2.0“ → Just try it
- [ ] USB-C-Tonadapter anstecken

## Prüfpunkte

Noten 1 (schlecht) bis 5 (gut), oder ✅ / ❌.

| Nr | Prüfen | Ergebnis |
|---|---|---|
| 1 | Gegner sieht sauber aus (keine Kästen, kein Flackern) | |
| 2 | Langsam schwenken: Gegner bleibt an seinem Platz | |
| 3 | Schnell hin und her schwenken: Gegner ist danach wieder an seinem Platz | |
| 4 | Dunkler Raum: Gegner bleibt trotzdem stehen | |
| 5 | Zielrahmen, Feuerball und Pickup hängen nicht nach | |
| 6 | Schütze zielt, du schwenkst weg: „DODGED“; stillhalten: Treffer | |
| 7 | „Difficulty“ auf Easy und Hard: Unterschied spürbar | |
| 8 | Game Over zeigt „BEST“ oder „NEW BEST“; nach dem Neustart des Spiels ist der Wert noch da | |
| 9 | „Measure display delay“ aus und an: wann sitzt der Gegner besser? | |
| 10 | DJI-Anzeige und DJI-Menü während des Spiels normal | |
| 11 | Ausschalten im Menü: unter 3 s, Bild danach sauber | |
| 12 | Wärme der Brille nach 10 Minuten | |

## Danach

- [ ] Brille noch nicht neu starten
- [ ] Download report, Datei schicken, dazu die ausgefüllte Tabelle

## Was ich im Report suche

| Zeile beginnt mit | Aussage |
|---|---|
| follow: | wie oft nur das ganze Bild verfolgt wurde, schnellste Bewegung |
| anchor: | späte Korrekturen und gemessener Anzeigeverzug |
| screen:, drawing per frame:, machine: | Bildschirmtakt; Zeichenzeit; Speicher und Akkutemperatur |
