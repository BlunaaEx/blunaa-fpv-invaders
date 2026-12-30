# STATUS Blunaa - FPV Invaders v2.4.0

Stand 26.12.2026 · v2.4.0 · Fortsetzung von v2.3.0 · Mod-Version 2.4.0

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v2.4.0 | durch Test erzwungen |
| Statuspapier MD + PDF | v1.0 | v2.4.0 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v2.4.0 | Einschätzungen gekennzeichnet |
| JSON-Übergabedatei | v1.2 | v2.4.0 | aktualisiert |
| Tests zu allem Programmierten | v1.3 | v2.4.0 | neu: Spieltakt, Kartendatei, Bildvergleich |
| Backlog nummeriert, Rückmeldung je Aufgabe | v2.2.0 | v2.4.0 | eingehalten |

## Stand

- [x] Schritt 1 des Umbaus (U3): Kern in C neu geordnet, Verhalten unverändert
- [x] Code auf Englisch dokumentiert und kommentiert (Backlog 8), Übersicht in docs/ARCHITECTURE.md

## Neuer Aufbau

| Stufe | Dateien |
|---|---|
| Aufnahme (unverändert aus tinkerglass) | drone.c, mdc.c |
| Verfolgung | camera.c, track.c |
| Spielwelt | game.c |
| Verbindung Kamera und Spiel | frame.c |
| Zeichnen | render.c, draw_world.c, draw_hud.c, gfx.c, art.c |
| Ausgabe | overlay.c, card_write.h, sound.c |
| Programm | main.c, host.c |

## Nachweis, dass sich nichts geändert hat

| Teil | Nachweis | Reichweite |
|---|---|---|
| Spielregeln, Zeichnen, Kartenausgabe | 2600 gespielte Bilder, Prüfsummen gleich 2.3.0 (Commit 49229f4), auf PC und ARM-Emulator | alle 5 Gegner, 3 Ansichten, 3 Waffen |
| Verfolgung, Grafikformen, Ton | ohne Kommentare textgleich mit 2.3.0 | vollständig für diese Dateien |
| Programmteile aus main.c | Programmtests mit nachgestellter Kamera; unabhängige Durchsicht durch zweiten Prüfer | kein Unterschied gefunden; nur gelesen, nicht bitgenau vergleichbar |

## Beim Prüfen gefunden: Fehler, die schon in 2.3.0 stecken (nicht geändert)

| Nr | Fehler | Auswirkung | Einschätzung |
|---|---|---|---|
| 27 | Ist die Überlagerung belegt, löscht der Mod beim Beenden die Kartendatei des anderen Programms | z. B. Analog HUD verliert sein Bild | beheben, klein |
| 28 | Bei „media service died“ oder fehlendem Speicher bleibt das letzte Spielbild 8 s über dem Video stehen | verdeckt im Flug die Sicht | beheben, klein, sicherheitsrelevant |
| 29 | Nach Videoverlust kann ein Bild noch gegen die alte Ansicht verfolgt werden | einmaliger Sprung möglich | gering |
| 30 | Startet der Mod zweimal fast gleichzeitig, kann eine veraltete Prozessnummer beendet werden | sehr enges Zeitfenster | gering |

## Backlog

| Nr | Aufgabe | Stand |
|---|---|---|
| 1–7 | A1–A3, F1–F3, Sounds, Designs 1–5, Marker, Vorschläge, Vor/Zurück, ein Monster | ✅ (Designs 1–5 verworfen) |
| 8 | Code auf Englisch dokumentieren | ✅ |
| 9–13 | Drehansichten, Recherche, Log, REPLACED-Entwürfe, Architektur | ✅ |
| 14 | Design wählen und bauen (Waffe bleibt mittig) | 🟡 |
| 15 | Eigener Anker je Gegner (Umbau Schritt 3) | ❌ |
| 16 | Prüfstand mit Aufnahme (Umbau Schritt 2) | ❌ |
| 17 | 50 Bilder/s | 🟡 zurückgestellt (Wärme) |
| 18 | Umbau Schritt 1 (U3) | ✅ |
| 19 | Auslöser über T15 | ❌ |
| 20 | 2.3.0 oder 2.4.0 auf der Brille testen | 🟡 |
| 21–26 | Objektivwert, Topic/Tag/Review, Mikrofonton, Repo Upcoming, USB-Treiber, Lizenzklausel | 🟡 |
| 27–30 | Gefundene Fehler, siehe oben | 🟡 |

## Offen bei dir

- [ ] 2.4.0 installieren, ein paar Minuten spielen, Report schicken
- [ ] Entscheiden, ob 27 und 28 behoben werden (Empfehlung: ja)
- [ ] Schritt 2 (Prüfstand) freigeben

## Abnahme Schritt 1

- Tests grün: ja, auf PC und ARM-Emulator.
- Zeiten auf der Brille wie mit 2.3.0: offen, braucht deinen Report.

## Lücken und Risiken

- ⚑ 2.4.0 ist nicht auf der Brille getestet; 2.1.0 bis 2.3.0 ebenfalls nicht.
- ⚑ Rückfall: 2.3.0 ist Commit 49229f4, 2.2.0 ist 3760fe2 (lief auf der Brille).
- ⚑ Zeigt 2.4.0 einen Fehler, ist ohne Test von 2.3.0 nicht sofort klar, ob er aus den Drehansichten oder dem Umbau kommt.
- Die Dateien aus tinkerglass (drone.c, mdc.c, mdc.h) sind bewusst unverändert; zwei alte Kommentare in drone.c passen nicht zu diesem Mod.
