# TESTPLAN Blunaa - FPV Invaders v2.5.1

Stand 28.12.2026 · v2.5.1 · Vergleich normaler Mod gegen Lab

## Sicherheit zuerst

- ⚑ Alles mit „Own display plane“ nur am Tisch: Akku ohne Propeller, nicht im Flug.
- ⚑ Bleibt das Bild falsch oder schwarz, oder reagiert das Menü nicht: Brille neu starten.
- ⚑ Immer nur einen der beiden Mods eingeschaltet lassen.
- ⚑ In der Web-App nur „Just try it (until restart)“, nie Install.

## Vorbereitung

- [ ] https://blunaaex.github.io/blunaa-fpv-invaders/app/ öffnen, Connect, Developer mode
- [ ] Mods → Add or remove mods: beide FPV-Invaders-Einträge mit „v2.5.1“ anhaken → Just try it
- [ ] Drohne und Umgebung wie beim Fliegen: Gegenstände mit Kanten, gutes Licht
- [ ] Im Lab-Mod „Test tag on screen“ an
- [ ] Goggle-Aufnahme starten, falls gewünscht (⚑ ob die eigene Ebene mit aufgezeichnet wird, ist nicht geprüft)

## Durchläufe

| Nr | Mod | Late correction | Own display plane | Kennung im Bild | Dauer |
|---|---|---|---|---|---|
| A | normal | gibt es nicht | gibt es nicht | keine | 90 s |
| B | Lab | aus | aus | LAB | 60 s |
| C | Lab | an | aus | LAB 38 | 60 s |
| D | Lab | aus | an | LAB 40 | 60 s |
| E | Lab | an | an | LAB 38 40 | 90 s |

- A zuerst, dann den normalen Mod ausschalten und das Lab einschalten.
- B bis E in **einem** Lab-Lauf: Schalter während des Spiels umlegen (wirkt nach etwa 1 s).
- B ist die Kontrolle: Es soll sich wie A verhalten.
- Erst **danach** den Report laden. Das Log behält je Mod nur den letzten und den vorletzten Lauf.

## Je Durchlauf gleich machen

1. Monster suchen und 10 s ruhig ansehen.
2. Langsam nach links und rechts drehen (etwa 2 s je Weg).
3. Schnell schwenken.
4. Nah heran und wieder weg.
5. Monster aus dem Bild drehen und zurückkommen.

## Zusätzlich bei D und E

- [ ] Liegt das Monster unter der DJI-Anzeige und über dem Video?
- [ ] Sitzt es dort, wo der Zielrahmen ist?
- [ ] Ist das DJI-Menü und das tinkerglass-Menü noch bedienbar?
- [ ] „Own display plane“ aus: Kommt alles wie vorher zurück?
- [ ] Wieder an, dann den Lab-Mod ganz ausschalten: Bild sauber?
- [ ] „Display delay“ bei E auf 0, 10 und 30: welcher Wert passt am besten? (Mit eigener Ebene passt vermutlich ein kleinerer, Einschätzung.)

## Zettel

Noten 1 (schlecht) bis 5 (gut).

| Nr | Haftet beim Schwenk | Läuft flüssig | Bildfehler | Wärme | Bemerkung |
|---|---|---|---|---|---|
| A | | | | | |
| B | | | | | |
| C | | | | | |
| D | | | | | |
| E | | | | | |

## Danach

- [ ] Brille noch nicht neu starten
- [ ] Download report, Datei schicken
- [ ] Zettel schicken (Foto reicht)

## Was ich im Report suche

| Zeile beginnt mit | Aussage |
|---|---|
| probe: | welche Display-Ebenen die Brille meldet |
| plane: | Ebene bekommen, Fehler, Dienst wieder gestartet |
| lab: | Schalterstellung, Zahl und Größe der Nachkorrekturen, Bilder und Verschiebungen auf der Ebene, Fehler |
| time per frame: | Zeit für Verfolgen, Zeichnen, Senden und Verzug |
| settings: | Display delay und übrige Schalter |
