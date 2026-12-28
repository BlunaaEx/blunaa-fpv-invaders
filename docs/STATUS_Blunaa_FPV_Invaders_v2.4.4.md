# STATUS Blunaa - FPV Invaders v2.4.4

Stand 28.12.2026 · v2.4.4 · Fortsetzung von v2.4.3 · Mod-Version 2.4.4

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v2.4.4 | durch Test erzwungen |
| Statuspapier MD + PDF | v1.0 | v2.4.4 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v2.4.4 | Einschätzungen gekennzeichnet |
| JSON-Übergabedatei laufend aktuell (dieser Chat) | v2.4.2 | v2.4.4 | eingehalten |
| Tests zu allem Programmierten | v1.3 | v2.4.4 | 37, 39, 41 mit Test; 42 siehe Lücken |
| Backlog nummeriert, Rückmeldung je Aufgabe | v2.2.0 | v2.4.4 | eingehalten |
| Design nicht ungefragt ändern | v2.3.0 | v2.4.4 | 41 ab Werk aus |

## Stand

- [x] 37: Die Vorhersage rechnet „Display delay“ zum gemessenen Verzug dazu (0–80 ms, Standard 10 ms; 0 = wie 2.4.3)
- [x] 39: Wiedererkannte Orte werden angeglitten (Hälfte nach 80 ms), Vorhersage bei langsamer Bewegung geglättet (Schalter „Soft correction“, an)
- [x] 39: Sprünge über ein Viertel der Bildbreite bleiben Sprünge (meine Festlegung)
- [x] 41: Schalter „Coarse large monsters“ (aus). Greift, wenn das Monster-Bild mehr als doppelt so groß wie seine Vorlage gezeichnet wird (über 512 Pixel)
- [x] 42: Build mit -mcpu=cortex-a55 und -flto
- [x] Log nennt alle 5 s die Einstellungen (Zeile „settings:“), damit Vergleiche zuordenbar sind
- [x] Mit Schaltern im Grundzustand: Zeichnen und Spielregeln im Vergleichslauf identisch zu 2.4.3 (x86 und ARM)

## Messung am PC (callgrind, x86, je Bild, ein Monster)

| Monstergröße | normal | grob | Ersparnis |
|---|---|---|---|
| 400 Pixel | 47,6 Mio. Rechenschritte | 9,8 Mio. | −79 % |
| 540 Pixel (halbe Bildhöhe) | 85,5 Mio. | 16,6 Mio. | −81 % |

⚑ Auf der Brille nicht gemessen.

## So testest du (Vorschlag)

1. Alles auf Standard, ein Monster umfliegen und wiederfinden: gleitet es statt zu springen?
2. „Soft correction“ aus: zum Vergleich.
3. „Display delay“ auf 30, dann 50: läuft das Monster vor, wieder zurückdrehen.
4. Nah ans Monster fliegen, „Coarse large monsters“ an und aus: Klötzchen störend?
5. Report laden und schicken.

## Backlog

| Nr | Aufgabe | Stand |
|---|---|---|
| 1–13 | A1–A3, F1–F3, Sounds, Tests, Doku, Drehansichten, Recherchen | ✅ |
| 14 | Design wählen und bauen (Waffe bleibt mittig) | 🟡 |
| 15 | Eigener Anker je Gegner (Schritt 3) | ❌ |
| 16 | Prüfstand mit Aufnahme (Schritt 2) | ❌ |
| 17 | 50 Bilder/s | 🟡 zurückgestellt |
| 18 | Umbau Schritt 1 | ✅ umgesetzt, Tempo neutral |
| 19 | Auslöser über T15 | ❌ |
| 20 | Test auf der Brille | 🟡 2.4.4 offen |
| 21–26 | Objektivwert, Topic/Tag/Review, Mikrofonton, Repo Upcoming, USB-Treiber, Lizenzklausel | 🟡 |
| 27, 28 | Fremde Datei gelöscht; stehendes Bild | ✅ |
| 29, 30 | Zwei seltene Zeitfehler | ✅ |
| 31, 32 | Waffensounds, Hintergrundmusik | 🟡 Vorschlag liegt vor |
| 33 | Zeichenzeit klären | ✅ Größe als Haupttreiber am PC; Bestätigung durch Log offen |
| 34 | Log: Höchstwerte, vorherigen Lauf behalten | ✅ |
| 35 | Schnelleres Skalieren, tragbare Variante | ❌ geprüft, kein Gewinn |
| 36 | Zeichnen auf zwei Kernen | 🟡 Vorschlag |
| 37 | Anzeigeverzug mitrechnen | ✅ Regler, Standard 10 ms; Wert auf der Brille offen |
| 38 | Späte Korrektur | 🟡 erst nach 16 |
| 39 | Weiche Korrektur | ✅ Schalter, Standard an |
| 40 | Eigene Hardware-Ebene fürs Monster | 🟡 erst nach 16 |
| 41 | Große Monster gröber abtasten | ✅ Schalter, Standard aus |
| 42 | Compiler auf Cortex-A55 und LTO | ✅ eingebaut, Gewinn nicht gemessen |

## Offen bei dir

- [ ] 2.4.4 testen (Ablauf oben), Report schicken
- [ ] Sagen, welcher „Display delay“ am besten passt und ob 41 bleiben soll
- [ ] Sounds und Musik auswählen
- [ ] Prüfstand (16) freigeben

## Lücken und Risiken

- ⚑ 2.4.1 bis 2.4.4 sind nicht auf der Brille getestet. Rückfall: 2.4.3 ist Commit 36aded0.
- ⚑ 42: Die neuen Schalter ergaben in einem ARM-Testlauf am PC (clang, Emulator) identische Ausgabe. Ein Tempogewinn ist nicht belegt und am PC nicht messbar.
- ⚑ 37: Der wahre Anzeigeverzug ist unbekannt; 10 ms ist die Mitte der 20-ms-Abfrage, keine Messung.
- ⚑ 39: Behebt kein Wegdriften. Geglättet wird die Vorhersage, nicht das Messrauschen der Verfolgung selbst; bei „Predict movement“ aus wirkt nur das Gleiten.
- ⚑ 41: Harte, pixelige Kanten; beim Überschreiten der Schwelle wechselt das Aussehen sichtbar (Einschätzung).
