# STATUS Blunaa - FPV Invaders v2.2.0

Stand 26.12.2026 · v2.2.0 · Fortsetzung von v2.1.0 · Mod-Version 2.2.0

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v2.2.0 | durch Test erzwungen |
| Statuspapier MD + PDF | v1.0 | v2.2.0 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v2.2.0 | Einschätzungen gekennzeichnet |
| JSON-Übergabedatei | v1.2 | v2.2.0 | aktualisiert |
| Tests zu allem Programmierten | v1.3 | v2.2.0 | inkl. ARM-Emulator |
| Backlog nummeriert, Rückmeldung je Aufgabe | v2.2.0 | gilt | diesmal auf deinen Wunsch eine Meldung am Ende |

## Backlog

| Nr | Aufgabe | Stand |
|---|---|---|
| 1 | A1–A3, F1–F3 | erledigt in 2.1.0 |
| 2 | Besserer Schuss- und Nachladesound | erledigt in 2.2.0 |
| 3 | 5 Designvorschläge mit Recherche | erledigt, Auswahl offen |
| 4 | Marker-Idee bewerten | erledigt, siehe Recherche; nicht eingebaut |
| 5 | Je 3 Vorschläge Bildrate und Stabilität | erledigt, Auswahl offen |
| 6 | Vor- und Zurückbewegung testen | erledigt, Schwäche bei unterschiedlicher Entfernung |
| 7 | Nur ein Monster, dazwischen Pause | erledigt in 2.2.0 |
| 8 | Code vollständig auf Englisch dokumentieren | vorgemerkt, nicht begonnen (deine Vorgabe) |

## Neu in 2.2.0

- Sounds: Schuss je Waffe neu (mehrschichtig), Nachladen, Nachgeladen. Lautstärke einstellbar: Off, Low, Medium (bisherige Lautstärke), High.
- Immer nur ein Monster; nach dem Abschuss 3 bis 6 s Pause.
- Bleibt ein Monster 8 s außer Sicht, kommt nach der Pause ein neues; das alte entfällt.
- ⚑ Neue Waffen kommen dadurch zeitlich später (weiter nach 5 und 12 Abschüssen).

## Brillentest: worauf achten

- [ ] Report nach ein paar Minuten Spiel schicken (Zeiten je Bild, „delay“, „views“, „recognised“)
- [ ] Sind die Aliens ruhiger oder unruhiger als in 2.0.0? Schalter „Predict movement“ und „Remember places“ einzeln vergleichen
- [ ] Klingen die neuen Töne wie gewünscht? Lautstärke passend?
- [ ] Foto oder Aufnahme gerader Linien durch die Brille (Objektivwert)

## Deine Entscheidungen

| Frage | Vorschlag (Einschätzung) |
|---|---|
| Welches Design (1–5)? | 5 für Lesbarkeit, 1 für Retro-Stil |
| Eigener Anker je Monster (S1) bauen? | ja, größter gemessener Gewinn |
| Welche Bildraten-Vorschläge? | erst Messung mit 2.2.0 abwarten |

## Lücken und Risiken

- ⚑ 2.1.0 und 2.2.0 sind nicht auf der Brille getestet. Rückfall: 2.0.0 ist Commit bb9ca6d, 2.1.0 ist f56d2c8.
- ⚑ Flug nach vorn mit Nahem und Fernem im Bild: Monster kann deutlich wandern (Recherche, Abschnitt 2).
- ⚑ Alle Messungen zur Genauigkeit stammen aus gezeichneten Testbildern.
- ⚑ Vor dem Aufsetzen des Kopfhörers Lautstärke niedrig stellen.
- Weiter offen bei dir: Topic, Tag und Mod-Review; Mikrofonton A oder B; Repo „Upcoming“; USB-Treiber-Frage; Lizenzklausel in CONTRIBUTING.
