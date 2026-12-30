# TESTPLAN Blunaa - FPV Invaders v3.1.0

Stand 30.12.2026 · v3.1.0 · erste gemeinsame Version

## Sicherheit zuerst

- ⚑ Erst am Tisch, Akku ohne Propeller. Der Mod sendet nichts an die Drohne.
- ⚑ Vor dem Aufsetzen Lautstärke am Kopfhörer niedrig.
- ⚑ In der Web-App nur „Just try it (until restart)“, nie Install.
- ⚑ Sieht das Bild falsch aus: „Own display plane“ ausschalten oder die Brille neu starten.

## Vorbereitung

- [ ] https://blunaaex.github.io/blunaa-fpv-invaders/app/ öffnen, Connect, Developer mode
- [ ] Mods → Add or remove mods: „Blunaa - FPV Invaders v3.1.0“ → Just try it. Das Lab gibt es nicht mehr.
- [ ] USB-C-Tonadapter anstecken

## Prüfpunkte

Noten 1 (schlecht) bis 5 (gut), oder ✅ / ❌.

| Nr | Prüfen | Ergebnis |
|---|---|---|
| 1 | Gegner erscheint, sieht sauber aus (keine Kästen, kein Flackern) | |
| 2 | Langsam schwenken: Gegner bleibt an seinem Platz | |
| 3 | Schnell schwenken: Gegner bleibt besser an seinem Platz als in 3.0.0 | |
| 4 | Roter Zielrahmen sitzt am Gegner, auch in Bewegung | |
| 5 | Feuerball und Pickup hängen bei Bewegung nicht nach | |
| 6 | „TRACK/LOST“ flackert nicht mehr | |
| 7 | DJI-Anzeige und DJI-Menü während des Spiels normal | |
| 8 | Ausschalten im Menü: dauert unter 3 s, Bild danach sauber | |
| 9 | Einmal „Own display plane“ aus: 1 Minute vergleichen | |
| 10 | Wärme der Brille nach 10 Minuten | |

## Danach

- [ ] Brille noch nicht neu starten
- [ ] Download report, Datei schicken, dazu die ausgefüllte Tabelle

## Was ich im Report suche

| Zeile beginnt mit | Aussage |
|---|---|
| plane: | Ebene geholt und zurückgegeben |
| anchor: | späte Korrekturen, Bilder und Verschiebungen auf der Ebene |
| drawing per frame: | readouts muss deutlich unter 12 ms liegen |
| machine: | Speicher und Akkutemperatur |
