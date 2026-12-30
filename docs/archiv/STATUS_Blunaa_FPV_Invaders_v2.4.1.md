# STATUS Blunaa - FPV Invaders v2.4.1

Stand 27.12.2026 · v2.4.1 · Fortsetzung von v2.4.0 · Mod-Version 2.4.1

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v2.4.1 | durch Test erzwungen |
| Statuspapier MD + PDF | v1.0 | v2.4.1 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v2.4.1 | Einschätzungen gekennzeichnet |
| JSON-Übergabedatei | v1.2 | v2.4.1 | aktualisiert |
| Tests zu allem Programmierten | v1.3 | v2.4.1 | 27 und 28 mit Test |
| Backlog nummeriert, Rückmeldung je Aufgabe | v2.2.0 | v2.4.1 | eingehalten |

## Stand

- [x] 27 behoben: Ist die Überlagerung belegt, bleibt die Datei des anderen Programms erhalten
- [x] 28 behoben: Bei einem Abbruch verschwindet das Spielbild sofort
- [x] Report von 2.4.0 ausgewertet
- [x] Sound- und Musikvorschläge (eigenes Dokument RECHERCHE_SOUND v2.4.1), nichts umgesetzt

## Dein Report von 2.4.0

- Gestartet, ohne Absturz; 7198 Bilder, 84 % verfolgt, 21 Gegner, 20 Abschüsse; Ton lief über die USB-Karte. Akku beim Export 23,0 °C, am Ladekabel.

| Median je Messfenster | 2.2.0 | 2.4.0 |
|---|---|---|
| Zeit je Bild | 35 ms | 39 ms |
| Verfolgung | 10 ms | 10 ms |
| Zeichnen | 12 ms | 18 ms |
| Senden | 6 ms | 9 ms |
| Verzug | 24 ms | 66 ms |

- ⚑ Zeichnen, Senden und Verzug sind höher als mit 2.2.0. Die Ursache ist aus dem Log nicht bestimmbar: Die Läufe zeigen verschiedene Szenen, und von 2.3.0 (Drehansichten) gibt es keinen Lauf.
- Am PC braucht das Zeichnen mit 2.2.0, 2.3.0 und 2.4.1 gleich lange (je rund 1,2 ms je Bild). Das spricht gegen den Umbau, sagt aber wenig über die Brille.
- ⚑ Schritt 1 ist damit noch nicht abgenommen.

## Reicht dein Log?

| Frage | Befund |
|---|---|
| Richtige Quelle? | Ja. „Download report“ enthält alle Logs, die tinkerglass führt, plus game.log und Status [1] |
| Vollständig? | Bisher ja, seit 0.1.3 war game.log immer dabei |
| Grenzen | game.log gilt nur für den letzten Start und ist nach einem Neustart der Brille weg; nur Mittelwerte je 5 s; Akkutemperatur nur im Moment des Exports |
| Bessere Quelle? | „tg logs --all“ am PC nimmt zusätzlich Kernel-Meldungen auf [2]; bisher nicht nötig |

- Hilfreich dazu: ein Satz, was du gemacht hast (drinnen/draußen, geflogen oder in der Hand, was auffiel).

## Backlog

| Nr | Aufgabe | Stand |
|---|---|---|
| 1–13 | A1–A3, F1–F3, Sounds, Tests, Doku, Drehansichten, Recherchen | ✅ |
| 14 | Design wählen und bauen (Waffe bleibt mittig) | 🟡 |
| 15 | Eigener Anker je Gegner (Schritt 3) | ❌ |
| 16 | Prüfstand mit Aufnahme (Schritt 2) | ❌ |
| 17 | 50 Bilder/s | 🟡 zurückgestellt |
| 18 | Umbau Schritt 1 | ✅ umgesetzt, Abnahme offen |
| 19 | Auslöser über T15 | ❌ |
| 20 | Test auf der Brille | ✅ 2.4.0 gelaufen |
| 21–26 | Objektivwert, Topic/Tag/Review, Mikrofonton, Repo Upcoming, USB-Treiber, Lizenzklausel | 🟡 |
| 27, 28 | Fremde Datei gelöscht; stehendes Bild | ✅ |
| 29, 30 | Zwei seltene Zeitfehler | 🟡 |
| 31 | Echte Waffensounds und Nachladen je Waffe | 🟡 Vorschlag liegt vor |
| 32 | Hintergrundmusik | 🟡 Vorschlag liegt vor |
| 33 | Zeichenzeit klären (Vergleich mit „Turning monsters: Off“) | 🟡 |
| 34 | Log: Höchstwerte und vorherigen Lauf behalten | 🟡 Vorschlag |

## Offen bei dir

- [ ] Zwei kurze Läufe in gleicher Szene: „Turning monsters“ einmal „Toward flight“, einmal „Off“; je ein Report
- [ ] Sounds und Musik auswählen
- [ ] Schritt 2 (Prüfstand) freigeben

## Lücken und Risiken

- ⚑ 2.4.1 ist nicht auf der Brille getestet. Rückfall: 2.4.0 ist Commit e223eae.
- ⚑ Die beiden Korrekturen wirken nur in Fehlerfällen und sind nur am PC geprüft.

## Quellen (Abruf 27.12.2026)

1. https://github.com/tinkerglass-org/tinkerglass/blob/v0.4.0/host/core/src/report.ts
2. https://github.com/tinkerglass-org/tinkerglass/blob/v0.4.0/docs/dev.md
