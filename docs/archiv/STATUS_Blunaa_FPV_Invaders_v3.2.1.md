# STATUS Blunaa - FPV Invaders v3.2.1

Stand 30.12.2026 · v3.2.1 · Fortsetzung von v3.2.0 · Spielton zur Aufnahme (70)

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v3.2.1 | eingehalten, wird geprüft |
| Bestehende Dokumente nicht überschreiben | v1.0 | v3.2.1 | v3.2.0 unverändert in `docs/archiv/` |
| Vor Löschbefehlen fragen | v2.4.0 | v3.2.1 | nichts gelöscht |
| Zu allem Programmierten ein Test | v1.0 | v3.2.1 | eingehalten |
| Code-Regeln in CONTRIBUTING.md | v3.1.0 | v3.2.1 | bei jedem Hochladen geprüft |
| Nur belegte Fakten | v1.0 | v3.2.1 | PC-Messungen als solche benannt |
| Musikdatei nicht veröffentlichen | v3.0.0 | v3.2.1 | nur zum Testen benutzt, nicht im Repo |

## Umgesetzt

| Nr | Was | Ergebnis |
|---|---|---|
| 70 | Spielton zur Aufnahme | ✅ Solange der DJI-Rekorder filmt, speichert der Mod Effekte und Musik als WAV auf der microSD der Brille |
| 70 | Startmarke | ✅ weißes Quadrat oben rechts und „SOUND REC“ im Bild, gleichzeitig ein Piepton in der Datei |
| 70 | Einstellung „Record game sound“ | ✅ Off, With the DVR (Voreinstellung), Whole game |
| F-20 | Musik klang beim Umrechnen auf 48 kHz leicht rau | ✅ behoben, auch für die Kopfhörer |
| F-21 | Logzeilen zweier Programmteile konnten ineinanderlaufen | ✅ behoben |

- Ablage: `FPV_INVADERS/DJI_0012.wav` gehört zu `DJI_0012.MOV`. Format: 48 kHz, 16 Bit, mono; bei Stereo-Musik stereo.
- Platz: rund 6 MB je Minute (mono). Unter 100 MB freiem Platz endet der Ton, das Video läuft weiter.
- Unabhängig von Lautstärke und Tonadapter. Vorhandene Dateien werden nie überschrieben.

## Test mit deiner Musikdatei (am PC)

Datei: WAV, mono, 16 Bit, 44,1 kHz, 3:17 min, 17 MB. Sie passt so (Grenze 40 MB) und wird fehlerfrei abgespielt.

| Prüfung | Ergebnis |
|---|---|
| 11 Minuten am Stück, drei Schleifen | ✅ Übergang ohne Knacken |
| Klangtreue nach der Umrechnung | ✅ 33 bis 37 dB Abstand zum Fehler |
| Übersteuern mit 150 Effekten je Minute | ✅ 0,004 % der Werte am Anschlag |
| Ganzes Programm mit nachgestelltem Rekorder | ✅ Datei beginnt mit dem Quadrat, endet nach dem Video |
| Zusammenfügen mit ffmpeg | ✅ Schusston nach 128 s: 6 ms neben dem sichtbaren Schuss |
| Langsame Karte, volle Karte, Karte gezogen, neue Videodatei | ✅ automatische Tests |

Beim Testen gefunden und gleich behoben: Das Banner „NEW WEAPON“ verdeckte einen Teil des Quadrats.

## Bild und Ton zusammenfügen

1. Im Video die Zeit des weißen Quadrats ablesen, zum Beispiel 1,2 s.
2. Am PC mit ffmpeg:

```
ffmpeg -i DJI_0012.MOV -itsoffset 1.2 -i DJI_0012.wav
  -map 0:v -map 1:a -c:v copy -c:a aac -shortest fertig.mov
```

Alles in eine Zeile schreiben. Im Schnittprogramm geht es auch: den Piepton unter das erste Bild mit Quadrat legen.

## Lücken und Risiken

- ⚑ 3.1.0 bis 3.2.1 liefen noch nie auf der Brille.
- ⚑ Ob der Mod die laufende DJI-Aufnahme auf der Goggles 3 bemerkt, ist ungetestet. Er erkennt sie daran, dass die neueste Videodatei wächst. Klappt das nicht: „Whole game“ einstellen, erst die Aufnahme starten, dann das Spiel.
- ⚑ Ton und Video werden gleichzeitig auf dieselbe Karte geschrieben. Der Ton braucht wenig (0,1 MB je Sekunde), geprüft ist es auf der Brille nicht.
- ⚑ Lange Videos: Auf der Goggles N3 läuft DJIs Video teils 0,1 % zu schnell, das sind 60 ms je Minute [1]. Für die Goggles 3 ist mir kein Wert bekannt.
- Rückfall: 3.2.0 ist Commit 98fb555.

## Backlog

| Nr | Aufgabe | Stand |
|---|---|---|
| 14, 17, 50 | Design; 50 Bilder/s; 2D-Chip zum Vergrößern | 🟡 bewusst offen |
| 15, 16, 19, 51 | Eigener Anker; Prüfstand; Auslöser über T15; Kamera-Thread | ❌ zurückgestellt |
| 26 | Beitragsklausel A, B oder C | 🟡 deine Entscheidung; derzeit B |
| 56 | „Buy me a coffee“-Link | 🟡 dein PayPal-Link fehlt |
| 57 | tinkerglass-Wechsel | 🟡 nach der nächsten Veröffentlichung |
| 71 | Vorschlag: Webseite, die MOV und WAV ohne ffmpeg zusammenfügt | 🟡 deine Entscheidung |

## Offen bei dir

- [ ] Test nach TESTPLAN v3.2.1, danach Download report
- [ ] PayPal-Link (56), Beitragsklausel (26), Vorschlag 71

## Quellen

1. DVR-Audio-Mod, Messungen auf der Goggles N3: https://github.com/zoladkow/tinkerglass-mod-dvraudio (abgerufen 30.12.2026)
2. tinkerglass, `mods/analog/record.c` (DJI-Rekorder auf der Goggles 3): https://github.com/tinkerglass-org/tinkerglass/blob/main/mods/analog/record.c (abgerufen 30.12.2026)
