# STATUS Blunaa - FPV Invaders v3.3.0

Stand 31.12.2026 · v3.3.0 · Fortsetzung von v3.2.2 · Neue Töne, erstes offizielles Release, Prüfung für eine feste Installation

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v3.3.0 | eingehalten; gilt jetzt auch für die Release-Hinweise |
| Bestehende Dokumente nicht überschreiben | v1.0 | v3.3.0 | v3.2.2 unverändert in `docs/archiv/` |
| Vor Löschbefehlen fragen | v2.4.0 | v3.3.0 | nichts gelöscht |
| Zu allem Programmierten ein Test | v1.0 | v3.3.0 | eingehalten; neu: Tontest, Akku-leer-Test, Dauerlauf |
| Code-Regeln in CONTRIBUTING.md | v3.1.0 | v3.3.0 | bei jedem Hochladen geprüft |
| Nur belegte Fakten | v1.0 | v3.3.0 | Vermutungen als Einschätzung markiert |

## Neu in 3.3.0

- ✅ 34 weitere Freedoom-Töne (73). Jede Gegnerart hat eine eigene Stimme beim Erscheinen und beim Abschuss. Die Soldaten teilen sich drei Stimmen, Pinky und Spectre eine.
- ✅ Getroffene Gegner schreien, höchstens alle 0,9 s. Fünf Arten sind vor dem Angriff zu hören.
- ✅ Schüsse und Einschläge passen zum Gegner; Super Shotgun, Kettensäge, leere Waffe und neuer Bestwert haben eigene Töne.
- ✅ Spielablauf und Bilder sind bitgleich zu 3.2.2 (Vergleichslauf).
- ✅ Release-Ablauf mit Startknopf, Hinweisen und Lizenztexten.

| Nr | Gefunden | Korrektur |
|---|---|---|
| F-28 | Töne über 1,6 s brachen hart ab | ✅ blenden aus |
| F-29 | Schnelle Waffen belegten alle 8 Stimmen und schnitten Gegner ab | ✅ sie ersetzen zuerst ihren eigenen ältesten Ton |
| F-30 | Das Spiel-Log wuchs unbegrenzt auf dem Flash-Speicher (gemessen: 30 KB in 131 s) | ✅ bleibt unter etwa 330 KB; nach 10 min seltener Einträge |
| F-31 | Dem Release-Archiv von tinkerglass fehlen die Lizenztexte | ✅ liegen dem Release als `licences.zip` bei |

- ⚑ Ich kann die Töne nicht hören. Auswahl nach Doom-Zuordnung, Länge und gemessener Lautstärke; ob sie gefallen, zeigt dein Test.
- Weggelassen: Türen, Schalter, Schritte, Endgegner-Wand, Leerlauf-Knurren und die zwei SS-Töne, deren Inhalt ich nicht prüfen kann.

<h2 style="page-break-before:always">Feste Installation: was geprüft ist</h2>

Einschätzung: technisch möglich, aber erst nach einem bestandenen Test von 3.3.0 im Ausprobier-Modus.

| Punkt | Ergebnis | Beleg |
|---|---|---|
| tinkerglass selbst | ✅ seit 17.12. fest auf deiner Brille, Start beim Einschalten seit 18.12. | Report vom 31.12. |
| Einschalten | ✅ 17 von 17 normalen Starts gesund, dazu 8 Ladestarts; kein Absturz eingetragen | Report |
| „Install“ aus unserer App | ✅ am 30.12. einmal gelaufen, ohne das Spiel, danach gesund | Report |
| Startet das Spiel von selbst? | ✅ nein, nur über das Menü | Quelltext |
| Akku mitten im Spiel leer | ✅ nächster Start räumt auf | Test am PC |
| Speicher, Dateien, Log im Dauerlauf | ✅ 40 min am Stück: Speicher 46 auf 49 MB, danach stabil; 8 offene Dateien; Log höchstens 261 KB | Test am PC |
| DJIs Anzeigen bleiben sichtbar (F-22) | 🟡 nur am PC bestätigt | Testplan A |
| Wärme nach 10 Minuten | 🟡 nicht gemessen | Testplan C |
| Platz auf der Brille | 🟡 unbekannt; der Installer prüft ihn und bricht sonst ab [1] | Quelltext |

- ⚑ „Install“ ersetzt die fest installierte Auswahl. Alle Mods anhaken, die bleiben sollen.
- ⚑ Ein Update über die offizielle tinkerglass-App entfernt das Spiel. Einstellungen und Bestwerte bleiben.
- ⚑ tinkerglass streicht in der nächsten Version das Ausprobieren; dann ist jede Installation fest [2].

## Lücken und Risiken

- ⚑ 3.3.0 und 3.2.2 liefen noch nie auf der Brille.
- ⚑ Die Aufnahme mit Ton (Testplan Teil B) ist noch nicht getestet.
- ⚑ Brille auf 01.00.1600 lassen.
- „IMU error“: war laut dir schon vor dem Mod da, dazu gab es einen Absturz. Kabelprüfung steht aus.
- Das Spiel steht nicht im öffentlichen tinkerglass-Verzeichnis. Dafür wären ein Schlagwort am Repo und eine Zeile im Release-Ablauf nötig.
- Rückfall: 3.2.2 ist Commit 79cd055.

## Backlog

| Nr | Aufgabe | Stand |
|---|---|---|
| 73 | Weitere Freedoom-Töne | ✅ 3.3.0 |
| 74 | Repo und Doku prüfen, offizielles Release | ✅ geprüft und vorbereitet; 🟡 Start durch dich (Actions → Start a release), ich darf keine Tags setzen |
| 75 | Feste Installation | 🟡 nach deinem Test |
| 76 | Eintrag im tinkerglass-Verzeichnis | 🟡 deine Entscheidung |
| 14, 17, 50 | Design; 50 Bilder/s; 2D-Chip zum Vergrößern | 🟡 bewusst offen |
| 15, 16, 19, 51 | Eigener Anker; Prüfstand; Auslöser über T15; Kamera-Thread | ❌ zurückgestellt |
| 71, 72 | Webseite zum Zusammenfügen; DJI Neo | ❌ zurückgestellt |
| 26 | Beitragsklausel A, B oder C | 🟡 deine Entscheidung; derzeit A |
| 56 | „Buy me a coffee“-Link | 🟡 dein PayPal-Link fehlt |
| 57 | tinkerglass-Wechsel | 🟡 nach der nächsten Veröffentlichung |

## Quellen

1. tinkerglass v0.4.0, `device/runtime/tgd/install.c` und `docs/safety.md`: https://github.com/tinkerglass-org/tinkerglass/tree/v0.4.0 (abgerufen 31.12.2026)
2. tinkerglass, `CHANGELOG.md`, Abschnitt „Unreleased“, Stand Commit 225afd69 vom 30.12.2026: https://github.com/tinkerglass-org/tinkerglass/blob/main/CHANGELOG.md (abgerufen 31.12.2026)
