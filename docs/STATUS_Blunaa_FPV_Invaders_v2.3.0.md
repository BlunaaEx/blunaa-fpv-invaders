# STATUS Blunaa - FPV Invaders v2.3.0

Stand 26.12.2026 · v2.3.0 · Fortsetzung von v2.2.0 · Mod-Version 2.3.0

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v2.3.0 | durch Test erzwungen |
| Statuspapier MD + PDF | v1.0 | v2.3.0 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v2.3.0 | Einschätzungen gekennzeichnet |
| JSON-Übergabedatei | v1.2 | v2.3.0 | aktualisiert |
| Tests zu allem Programmierten | v1.3 | v2.3.0 | inkl. ARM-Emulator |
| Backlog nummeriert, Rückmeldung je Aufgabe | v2.2.0 | gilt | eingehalten |

## Backlog

| Nr | Aufgabe | Stand |
|---|---|---|
| 1–2, 6–7 | A1–A3, F1–F3, Sounds, Vor/Zurück-Test, ein Monster | erledigt bis 2.2.0 |
| 3 | 5 Designvorschläge (1–5) | von dir verworfen |
| 4 | Marker-Idee | bewertet, Entscheidung zu S1 offen |
| 5 | Vorschläge F4–F6 und S1–S3 | Auswahl offen |
| 8 | Code auf Englisch dokumentieren | vorgemerkt, nicht begonnen |
| 9 | Gegner drehen sich beim Seitwärtsflug | erledigt in 2.3.0 |
| 10 | Indie-Shooter-Recherche und neue Vorschläge (6–9) | erledigt, Auswahl offen; nichts umgesetzt |

## Neu in 2.3.0

- Jeder der fünf Gegner hat eine Links- und eine Rechts-Ansicht (um 0,55 rad, etwa 32 Grad, gedreht).
- Flug nach links: Gesicht nach links. Flug nach rechts: Gesicht nach rechts.
- Einstellung „Turning monsters“: Toward flight (Standard), Away, Off.
- ⚑ Grundlage ist nur das Bild: Drehen auf der Stelle wirkt wie Seitwärtsflug.
- ⚑ Etwa 10 MB mehr Speicher; Vorbereitung der Grafiken am Rechner 162 statt 83 ms. Werte auf der Brille unbekannt.
- Die Frontansicht ist bildpunktgleich mit 2.2.0.

![Drehansichten](drehansichten_v2.3.0.png)

## Brillentest: worauf achten

- [ ] Drehen die Gegner in die erwartete Richtung? Sonst „Away“ wählen und mir sagen
- [ ] Wechseln sie ruhig oder flackert die Ansicht?
- [ ] Startet der Mod spürbar langsamer oder gar nicht (Speicher)?
- [ ] Report nach ein paar Minuten Spiel schicken

## Lücken und Risiken

- ⚑ 2.1.0 bis 2.3.0 sind nicht auf der Brille getestet. Rückfall: 2.2.0 ist Commit 3760fe2, 2.0.0 ist bb9ca6d.
- ⚑ Die Schwellen für das Drehen sind an gezeichneten Testdaten festgelegt.
- Weiter offen bei dir: Objektivwert, Topic, Tag und Mod-Review; Mikrofonton A oder B; Repo „Upcoming“; USB-Treiber-Frage; Lizenzklausel.
