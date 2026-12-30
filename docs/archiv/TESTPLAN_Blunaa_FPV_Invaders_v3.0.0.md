# TESTPLAN Blunaa - FPV Invaders v3.0.0

Stand 30.12.2026 · v3.0.0 · erster Test der neuen Grafik, Regeln und Töne

## Sicherheit zuerst

- ⚑ Erst am Tisch, Akku ohne Propeller. Der Mod sendet nichts an die Drohne.
- ⚑ Vor dem Aufsetzen Lautstärke am Kopfhörer niedrig.
- ⚑ Nur einen der beiden Mods eingeschaltet lassen.
- ⚑ In der Web-App nur „Just try it (until restart)“, nie Install.

## Vorbereitung

- [ ] https://blunaaex.github.io/blunaa-fpv-invaders/app/ öffnen, Connect, Developer mode
- [ ] Mods → Add or remove mods: „Blunaa - FPV Invaders v3.0.0“ → Just try it
- [ ] USB-C-Tonadapter mit Kopfhörer anstecken (sonst bleibt das Spiel stumm)
- [ ] Musik (freiwillig): WAV erzeugen und auf der Mod-Seite unter „Music file“ hochladen, dann das Spiel neu einschalten

    ffmpeg -i background_blunaa-invaders.mp3 -ac 1 -ar 22050 -c:a pcm_s16le music.wav

## Prüfpunkte

Noten 1 (schlecht) bis 5 (gut), oder ✅ / ❌.

| Nr | Prüfen | Ergebnis |
|---|---|---|
| 1 | Erster Gegner erscheint mit Leuchteffekt | |
| 2 | Würfelfigur gut erkennbar (nah und fern) | |
| 3 | Beim Schwenken dreht sich der Gegner | |
| 4 | Treffer brechen Teile ab; Tod sichtbar | |
| 5 | Nach jedem Abschuss neue Waffe, mittig, nichts verdeckt | |
| 6 | Alle 13 Waffen gesehen (13 Abschüsse) | |
| 7 | Kettensäge trifft erst nah | |
| 8 | Feuerball: Ausweichen und Abschießen klappt | |
| 9 | Pickup: heranfliegen und anvisieren | |
| 10 | Game Over und Neustart | |
| 11 | HUD lesbar, Balken stimmen | |
| 12 | Waffentöne passen, Lautstärke | |
| 13 | Musik läuft und wiederholt sich | |
| 14 | Bild flüssig, auch bei großem Gegner | |
| 15 | Wärme der Brille | |

- [ ] Mindestens 5 Minuten spielen; „Game Over“ einmal absichtlich herbeiführen
- [ ] Falls ruckelig: „Coarse large monsters“ an, „Music“ aus, jeweils 1 Minute vergleichen

## Danach

- [ ] Brille noch nicht neu starten
- [ ] Download report, Datei schicken, dazu die ausgefüllte Tabelle

## Was ich im Report suche

| Zeile beginnt mit | Aussage |
|---|---|
| assets: | Bilder und Töne geladen |
| spawn: / kill: / weapon: | Spielverlauf |
| time per frame: / worst frame: | Tempo |
| drawing per frame: | Anteil Gegner, Waffe, Anzeige |
| sound: | Tonkarte, Aussetzer, Musik |
| machine: | Speicher und wärmster Sensor |
