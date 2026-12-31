# STATUS Blunaa - FPV Invaders v3.2.2

Stand 31.12.2026 · v3.2.2 · Fortsetzung von v3.2.1 · Auswertung des Brillentests und Korrekturen

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v3.2.2 | eingehalten; steht jetzt auch in jedem Protokoll |
| Bestehende Dokumente nicht überschreiben | v1.0 | v3.2.2 | v3.2.1 unverändert in `docs/archiv/` |
| Vor Löschbefehlen fragen | v2.4.0 | v3.2.2 | nichts gelöscht; `frame.ppm` am 30.12. nach Freigabe |
| Zu allem Programmierten ein Test | v1.0 | v3.2.2 | eingehalten |
| Code-Regeln in CONTRIBUTING.md | v3.1.0 | v3.2.2 | bei jedem Hochladen geprüft |
| Nur belegte Fakten | v1.0 | v3.2.2 | Vermutungen als Einschätzung markiert |

## Fehler aus dem Test vom 31.12.

| Nr | Fehler | Ursache | Korrektur |
|---|---|---|---|
| F-22 | HUD, DJI-Anzeigen und Menü weg, nur Gegner und Kamerabild da | Unsere Monster-Ebene und DJIs Oberfläche lagen im Bildschirm auf demselben Platz; der Bildschirm lässt dann eine weg [1] | ✅ DJIs Oberfläche wird vorher verschoben, jede Sekunde geprüft; geht das nicht, verzichtet der Mod auf die Ebene |
| F-23 | Spiel startete erst beim dritten Versuch | Ohne Drohnenbild gab der Mod nach etwa 6 s auf; der nächste Druck schaltete ihn nur aus | ✅ wartet bis zu 3 Minuten und zeigt „WAITING FOR VIDEO“ |
| F-24 | Protokoll des fehlerhaften Laufs fehlt im Report | Nur ein früherer Lauf wurde behalten, ein Fehlstart hat ihn verdrängt | ✅ fünf frühere Läufe, mit Version und Uhrzeit |
| F-25 | Hänger bis 690 ms | Einschätzung: Das 6 MB große HUD-Bild lag auf dem Flash-Speicher der Brille | ✅ liegt jetzt im Arbeitsspeicher; das Protokoll zeigt, ob es das war |
| F-26 | Protokoll meldet „SD card 0“, obwohl niemand nachgesehen hat | Aufnahme war ausgeschaltet | ✅ nur noch „recording: off“ |
| F-27 | Tippfehler in der Statusanzeige | | ✅ |

- F-22 passt zu allen Spuren im Report, das Protokoll des Laufs selbst fehlt aber (F-24). Nachgestellt und behoben ist es am PC.
- Wunsch umgesetzt: Soundeffekte 25 % leiser, Musik unverändert.

<h2 style="page-break-before:always">Was der Test gezeigt hat</h2>

| Beobachtung | Wert |
|---|---|
| Zweiter Lauf | gut 2 Minuten, 7 Gegner, 6 Abschüsse, 1 Schuss ausgewichen |
| Verfolgung | 3098 von 3101 Bildern, trotz dunklem Raum |
| Gemessener Weg zum Bildschirm | 4 bis 11 ms |
| Bildschirmtakt | erst 60, später 100 Bilder je Sekunde |
| Bild des Spiels | 33 bis 55 ms je Bild, meist um 38 ms; dazu eine Videopause |
| Akku der Brille | 25 bis 26 °C |

- Die Fehlermeldungen auf den Fotos stehen alle im Report. Sie stammen von tinkerglass, nicht vom Mod, und sind älter als der Test.
- Im zweiten Lauf war kein Tonadapter erkannt und „Record game sound“ stand auf Off.

## Lücken und Risiken

- ⚑ 3.2.2 lief noch nie auf der Brille.
- ⚑ Die Aufnahme mit Ton (Testplan Teil B) ist noch nicht getestet.
- ⚑ Brille auf 01.00.1600 lassen. tinkerglass unterstützt 01.00.1700 noch nicht [2].
- Berichtigung: Die Status 3.2.0 und 3.2.1 nennen bei der Beitragsklausel Variante B. In `CONTRIBUTING.md` steht aber A.
- Rückfall: 3.2.1 ist Commit f3fe163.

## Backlog

| Nr | Aufgabe | Stand |
|---|---|---|
| 73 | Vorschlag: weitere Freedoom-Töne einbauen | 🟡 deine Entscheidung |
| 14, 17, 50 | Design; 50 Bilder/s; 2D-Chip zum Vergrößern | 🟡 bewusst offen |
| 15, 16, 19, 51 | Eigener Anker; Prüfstand; Auslöser über T15; Kamera-Thread | ❌ zurückgestellt |
| 71, 72 | Webseite zum Zusammenfügen; DJI Neo | ❌ zurückgestellt |
| 26 | Beitragsklausel A, B oder C | 🟡 deine Entscheidung; derzeit A |
| 56 | „Buy me a coffee“-Link | 🟡 dein PayPal-Link fehlt |
| 57 | tinkerglass-Wechsel | 🟡 nach der nächsten Veröffentlichung |

## Quellen

1. tinkerglass, Commit 67a73519 vom 24.12.2026: https://github.com/tinkerglass-org/tinkerglass/commit/67a73519 (abgerufen 31.12.2026)
2. tinkerglass, Commit 965db8e0 vom 24.12.2026 (abgerufen 30.12.2026)
