# STATUS Blunaa - FPV Invaders v2.5.1

Stand 28.12.2026 · v2.5.1 · Fortsetzung von v2.5.0 · Mod-Version 2.5.1

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v2.5.1 | durch Test erzwungen, auch für den Lab-Mod |
| Statuspapier MD + PDF | v1.0 | v2.5.1 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v2.5.1 | Einschätzungen gekennzeichnet |
| JSON-Übergabedatei laufend aktuell (dieser Chat) | v2.4.2 | v2.5.1 | eingehalten |
| Tests zu allem Programmierten | v1.3 | v2.5.1 | 38, 40, Lab mit Test |
| Backlog nummeriert, Rückmeldung je Aufgabe | v2.2.0 | v2.5.1 | eingehalten |
| Design nicht ungefragt ändern | v2.3.0 | v2.5.1 | Testkennung nur im Lab, ab Werk aus |

## Stand

- [x] 2.5.1: Die Überblendung der eigenen Ebene ist jetzt in allen Feldern wie in PC Display (Deckkraftwert 255 statt 0, Feld bei Transparenz je Bildpunkt vermutlich ohne Wirkung, Einschätzung) [1]
- [x] Zwei Mods aus demselben Quellcode: „Blunaa - FPV Invaders v2.5.1“ und „Blunaa - FPV Invaders Lab v2.5.1“
- [x] Normaler Mod: Zeichnen und Spielregeln im Vergleichslauf identisch zu 2.4.4 (x86 und ARM, geprüft mit 2.5.0; 2.5.1 ändert nur Lab-Code); 38 und 40 sind nicht enthalten
- [x] 38 „Late correction“: verschiebt die Monsterebene mit der neuesten Kamerabewegung, höchstens um ein Zehntel der Bildbreite
- [x] 40 „Own display plane“: lebendes Monster auf Ebene GFX1; mit 38 zusammen folgt es jedem neuen Kamerabild
- [x] 40: Nach einem Absturz startet der nächste Lab-Start den angehaltenen Dienst wieder; nach 30 abgelehnten Bildern in Folge wird die Ebene zurückgegeben
- [x] Lab-Log: Display-Ebenen („probe:“), Zähler („lab:“), im Download report enthalten
- [x] Testkennung „LAB“, „LAB 38“, „LAB 40“, „LAB 38 40“ (Schalter „Test tag on screen“)
- [x] Tests mit nachgebauter Display-Bibliothek, inklusive Prüfung auf Datenwettläufe zwischen den Prozessen

## Was 40 auf der Brille tut

- Für das Monster ist nur GFX1 nutzbar: Die Ebene des Videos und die der DJI-Oberfläche sind belegt, der Treiber lässt nur drei Reihenfolgen zu [1][2].
- GFX1 gehört DJIs Dienst „dji_arhome“. Er wird angehalten, solange die Ebene benutzt wird, wie es tinkerglass PC Display tut [1].
- ⚑ Was der Dienst sonst noch macht, ist in tinkerglass nicht beschrieben.
- ⚑ Deshalb: nur am Tisch testen, nicht im Flug.

## Offen bei dir

- [ ] Vergleich nach TESTPLAN v2.5.1 fahren, Report und Zettel schicken
- [ ] Sounds und Musik auswählen
- [ ] Prüfstand (16) freigeben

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
| 20 | Test auf der Brille | 🟡 2.5.1 offen |
| 21–26 | Objektivwert, Topic/Tag/Review, Mikrofonton, Repo Upcoming, USB-Treiber, Lizenzklausel | 🟡 |
| 27, 28 | Fremde Datei gelöscht; stehendes Bild | ✅ |
| 29, 30 | Zwei seltene Zeitfehler | ✅ |
| 31, 32 | Waffensounds, Hintergrundmusik | 🟡 Vorschlag liegt vor |
| 33 | Zeichenzeit klären | ✅ Größe als Haupttreiber am PC; Bestätigung durch Log offen |
| 34 | Log: Höchstwerte, vorherigen Lauf behalten | ✅ |
| 35 | Schnelleres Skalieren, tragbare Variante | ❌ geprüft, kein Gewinn |
| 36 | Zeichnen auf zwei Kernen | 🟡 Vorschlag |
| 37 | Anzeigeverzug mitrechnen | ✅ Regler, Standard 10 ms; Wert auf der Brille offen |
| 38 | Späte Korrektur | ✅ im Lab-Mod, Schalter, ab Werk aus; auf der Brille offen |
| 39 | Weiche Korrektur | ✅ Schalter, Standard an |
| 40 | Eigene Hardware-Ebene fürs Monster | ✅ im Lab-Mod, Schalter, ab Werk aus; auf der Brille offen |
| 41 | Große Monster gröber abtasten | ✅ Schalter, Standard aus |
| 42 | Compiler auf Cortex-A55 und LTO | ✅ eingebaut, Gewinn nicht gemessen |
| 43 | Ableger „Lab“ als zweiter Mod | ✅ gebaut |
| 44 | Display-Ebenen der Brille ins Log schreiben (Lab) | ✅ |
| 45 | Zähler je Schalterstellung im Log (Lab) | ✅ |
| 46 | Testkennung im Bild (Lab, ab Werk aus) | ✅ |
| 47 | Testplan für den Vergleich | ✅ |

## Lücken und Risiken

- ⚑ 2.4.1 bis 2.5.1 sind nicht auf der Brille getestet. Rückfall: 2.4.4 ist Commit cbf9700, 2.5.0 ist Commit c07aa90.
- ⚑ 38 und 40: Nichts davon ist auf der Hardware geprüft. Offen: Verhalten der Display-Bibliothek, wechselnde Bildgröße je Ausgabe, Berechtigung zum Anhalten des Dienstes, Lage der Ebene auf dem Schirm.
- ⚑ 40: Stürzt der Lab-Mod ab, bleibt „dji_arhome“ angehalten, bis der Lab-Mod neu startet oder die Brille neu gestartet wird (Einschätzung zum Neustart).
- ⚑ 40: Zielrahmen, Pfeile und Waffe bleiben auf der normalen Ebene; nur das Monster mit seinem Balken liegt auf der eigenen.
- ⚑ 38: Behebt kein Wegdriften, nur den Zeitversatz bei Bewegung.
- ⚑ Nur einen der beiden Mods gleichzeitig starten; der zweite meldet „overlay in use“.
- ⚑ Der offizielle Paket-Build (Weg B) enthält nur den normalen Mod.

## Quellen

1. https://github.com/tinkerglass-org/tinkerglass/tree/v0.4.0/mods/pcdisplay
2. RECHERCHE_RAUM_BILDRATE v2.5.1
