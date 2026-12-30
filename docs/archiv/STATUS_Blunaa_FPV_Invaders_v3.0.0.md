# STATUS Blunaa - FPV Invaders v3.0.0

Stand 30.12.2026 · v3.0.0 · Fortsetzung von v2.5.1 · Mod-Version 3.0.0

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v3.0.0 | durch Test erzwungen, auch für den Lab-Mod |
| Statuspapier MD + PDF | v1.0 | v3.0.0 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v3.0.0 | Einschätzungen gekennzeichnet; eine Lizenzangabe berichtigt |
| JSON-Übergabedatei laufend aktuell (dieser Chat) | v2.4.2 | v3.0.0 | eingehalten |
| Tests zu allem Programmierten | v1.3 | v3.0.0 | neue Teile mit Tests |
| Backlog nummeriert, Rückmeldung je Aufgabe | v2.2.0 | v3.0.0 | eingehalten |
| Design nicht ungefragt ändern | v2.3.0 | v3.0.0 | Grafik und HUD nach deinen Antworten vom 29.12. |

## Deine Antworten vom 29.12.2026

| Frage | Antwort |
|---|---|
| Gegner | alle 18 Freedoom-Figuren |
| Waffengrafik | A + B; nach jedem Abschuss Waffenwechsel; Waffen bleiben mittig |
| Zeichenart | Würfel wie bei fr0g |
| Spielregeln | Feuerbälle und Leben, Pickups, Kettensäge im Nahkampf |
| Leben 0 | Game Over, Neustart |
| Reihenfolge | feste Liste, leicht zu schwer |
| Pickups | heranfliegen oder anvisieren |
| HUD | wie fr0g |
| Ton | Freedoom-Sounds; Musikdatei von dir |
| Version und Ziel | 3.0.0, Lab und normaler Mod |
| Design 14 | offen lassen |
| Lizenzklausel 26 | Textentwurf |
| Frosch | nicht verwenden |

## Stand

- [x] 18 Gegnerarten, aus Würfeln gezeichnet, 3 Ansichten, Lauf-, Treffer- und Angriffsbilder
- [x] Erscheinen mit Leuchteffekt, Teile brechen bei Treffern ab, Tod durch Zerplatzen oder Verbrennen
- [x] 13 Waffen mittig mit Feuer-, Lade- und Wechselbildern; nach jedem Abschuss die nächste, mindestens ein Magazin
- [x] Leben (100), Angriffe (Kugel 8, Biss 15, Feuerball 20), Game Over nach 4 s mit Neustart, +10 Leben je Abschuss
- [x] Pickups (Munition oder Leben), 12 s sichtbar
- [x] HUD: TRACK, Punkte, Leben, Waffe und Munition mit Symbolen
- [x] Freedoom-Sounds mit Mischer; eigene Musik als WAV über die Web-App
- [x] Log: Erscheinen, Abschuss, Waffe, Pickup, Schaden, Game Over, Zeichenzeit je Teil, Bildaufbau, Ton, Speicher, Temperatur
- [x] Lizenzhinweise: `THIRD_PARTY.md`, `LICENSES/`, Mod-Beschreibung, README
- [x] Tests auf dem PC (auch unter qemu für ARM)

## Waffen und Gegner

- Waffen 1–9 (Bilder aus fr0gOS Live AR): Shotgun, Super Shotgun, Chaingun, Rocket Launcher, Plasma Rifle, Lightning Gun, Railgun, BFG 9000, Chainsaw
- Waffen 10–13 (Freedoom): FD Shotgun, FD Chaingun, FD Rocket, FD Chainsaw. Super Shotgun, Plasma und BFG sind schon im ersten Satz aus Freedoom.
- Gegner in dieser Reihenfolge: Zombie, Sergeant, Trooper, Gunner, Imp, Lost Soul, Pinky, Spectre, Cacodemon, Knight, Pain Elemental, Revenant, Arachnotron, Baron, Mancubus, Archvile, Cyberdemon, Spider

## Berichtigung Lizenz

- Das Repository fr0gzero-Goggle steht unter **MIT**, nicht unter GPL-3.0, wie zuvor von mir angenommen [2]. fr0gOS (Videos) bleibt GPL-3.0 [1].
- GPL gilt nur für Blitzwaffe und Railgun (Xonotic, GPL v2 oder neuer) [4].

## Nicht auf der Brille geprüft

- ⚑ 3.0.0 ist auf keiner Brille gelaufen. Rückfall: 2.5.1 ist Commit 983f960.
- ⚑ Zeichenzeit: Würfelfiguren, Effekte und Ton kosten Rechenzeit; wie viel auf der Brille, ist ungemessen. Das Log misst es.
- ⚑ Ton und Musik brauchen einen USB-C-Tonadapter. Im Log von 2.5.1 vom 29.12. war keine USB-Tonkarte vorhanden.
- ⚑ Die Funktion „Music file“ der Web-App ist mit tinkerglass 0.4.0 gebaut, aber nicht im Browser mit Brille erprobt.
- ⚑ Deine Musikdatei ist ein kommerzieller Titel: nur auf deine Brille laden, nicht ins Repo und nicht weitergeben.
- ⚑ Balancing (Schaden, Pausen, Magazine) ist frei gewählt und nicht erspielt.

## Offen bei dir

- [ ] 3.0.0 nach TESTPLAN v3.0.0 testen, Report schicken
- [ ] Beitragsklausel wählen (Entwurf unten)
- [ ] 50 und 51 später entscheiden

## Backlog

| Nr | Aufgabe | Stand |
|---|---|---|
| 1–13 | A1–A3, F1–F3, Sounds, Tests, Doku, Drehansichten, Recherchen | ✅ |
| 14 | Design wählen und bauen | 🟡 bewusst offen |
| 15 | Eigener Anker je Gegner | ❌ |
| 16 | Prüfstand mit Aufnahme | ❌ |
| 17 | 50 Bilder/s | 🟡 zurückgestellt |
| 18 | Umbau Schritt 1 | ✅ |
| 19 | Auslöser über T15 | ❌ |
| 20 | Test auf der Brille | 🟡 3.0.0 offen |
| 21–25 | Objektivwert, Topic/Tag/Review, Mikrofonton, Repo Upcoming, USB-Treiber | 🟡 |
| 26 | Lizenzklausel | 🟡 Entwurf liegt vor, Wahl offen |
| 27–30 | Fehlerbehebungen | ✅ |
| 31, 32 | Waffensounds, Musik | ✅ gebaut, Höreindruck offen |
| 33–47 | Leistung, Lab, Testplan | ✅ (35 verworfen, 36 Vorschlag) |
| 48 | Bildschirmtakt ins Lab-Log | 🟡 nach deinem Test |
| 49 | Anzeigeverzug messen | 🟡 nach deinem Test |
| 50 | 2D-Chip zum Vergrößern | 🟡 |
| 51 | Kamera-Thread höher priorisieren | 🟡 |
| 52–55 | Munitionssymbole, abbrechende Teile, Leuchteffekt, Freedoom-Figuren | ✅ |

## Entwurf Beitragsklausel (26)

Keine Rechtsberatung. `CONTRIBUTING.md` ist unverändert. Heute (Punkt 3): Mitwirkende geben dir das Recht, ihren Beitrag auch unter anderen Bedingungen zu lizenzieren [5].

| Variante | Text (Englisch, wie in der Datei) | Gut | Schlecht |
|---|---|---|---|
| A | unverändert lassen | volle Freiheit für dich | kann Mitwirkende abschrecken |
| B | „You also grant Blunaa (https://github.com/BlunaaEx) a perpetual, worldwide, royalty-free, non-exclusive right to use your contribution and to license it under any licence approved by the Open Source Initiative. You keep your copyright.“ | Lizenzwechsel möglich, Code bleibt offen | keine geschlossene Lizenzierung |
| C | Punkt 3 streichen | einfachste Regel | Lizenzwechsel nur mit Zustimmung aller Mitwirkenden |

Einschätzung: B. Es gibt bisher keine fremden Beiträge laut meinem Stand; ein Wechsel ist jetzt am einfachsten.

## Quellen (abgerufen 28.–29.12.2026)

1. https://github.com/fr0gzero/fr0gOS (e286c4e)
2. https://github.com/fr0gzero/fr0gzero-Goggle/tree/fr0g-ar (794e892)
3. https://github.com/freedoom/freedoom (78d68a1)
4. https://github.com/xonotic/xonotic-data.pk3dir
5. https://github.com/BlunaaEx/blunaa-fpv-invaders
