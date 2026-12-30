# STATUS Blunaa - FPV Invaders v2.4.3

Stand 27.12.2026 · v2.4.3 · Fortsetzung von v2.4.2 · Mod-Version 2.4.3

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Mod und Dokumente: eine Versionsnummer | v2.0.0 | v2.4.3 | durch Test erzwungen |
| Statuspapier MD + PDF | v1.0 | v2.4.3 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v2.4.3 | Einschätzungen gekennzeichnet |
| JSON-Übergabedatei laufend aktuell (dieser Chat) | v2.4.2 | v2.4.3 | eingehalten |
| Tests zu allem Programmierten | v1.3 | v2.4.3 | 29, 30, 34 mit Test |
| Backlog nummeriert, Rückmeldung je Aufgabe | v2.2.0 | v2.4.3 | eingehalten |

## Stand

- [x] 29 behoben: Geht das Video verloren, während die Kamera-Seite auf ein Bild wartet, beginnt die Verfolgung mit genau diesem Bild neu
- [x] 30 behoben: Das Ausschalten trifft den laufenden Mod, auch wenn in der Sperrdatei noch eine alte Prozessnummer steht
- [x] 34 erledigt: Das Log des vorherigen Laufs bleibt erhalten und steht im Report (game.prev.log)
- [x] Die neuen Tests zu 29 und 30 schlagen mit dem alten Code fehl
- [x] 35 geprüft: Die tragbare Variante ergab am PC 4 % mehr Rechenschritte, verworfen. Eine reine ARM-Variante wäre nur auf der Brille messbar, nicht gebaut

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
| 20 | Test auf der Brille | 🟡 2.4.3 offen |
| 21–26 | Objektivwert, Topic/Tag/Review, Mikrofonton, Repo Upcoming, USB-Treiber, Lizenzklausel | 🟡 |
| 27, 28 | Fremde Datei gelöscht; stehendes Bild | ✅ |
| 29, 30 | Zwei seltene Zeitfehler | ✅ |
| 31, 32 | Waffensounds, Hintergrundmusik | 🟡 Vorschlag liegt vor |
| 33 | Zeichenzeit klären | ✅ Größe als Haupttreiber am PC; Bestätigung durch Log offen |
| 34 | Log: Höchstwerte, vorherigen Lauf behalten | ✅ |
| 35 | Schnelleres Skalieren, tragbare Variante | ❌ geprüft, kein Gewinn |
| 36 | Zeichnen auf zwei Kernen | 🟡 Vorschlag |

## Offen bei dir

- [ ] 2.4.3 testen: auf ein Monster zufliegen, Report schicken (enthält jetzt auch den Lauf davor)
- [ ] Sagen, ob die Größengrenze stört
- [ ] Sounds und Musik auswählen
- [ ] Schritt 2 (Prüfstand) freigeben

## Lücken und Risiken

- ⚑ 2.4.1 bis 2.4.3 sind nicht auf der Brille getestet. Rückfall: 2.4.2 ist Commit df8f471.
- ⚑ Das vorherige Log geht wie das aktuelle bei einem Neustart der Brille verloren.
- ⚑ game.prev.log erscheint im Report der veröffentlichten Web-App; ein eigener Eintrag auf der Home-Seite der Brille kam nicht dazu.
