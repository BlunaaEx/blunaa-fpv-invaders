# STATUS Blunaa - FPV Invaders v1.9

Stand 25.12.2026 · v1.9 · Fortsetzung von v1.8

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Statuspapier MD + PDF, fortlaufend versioniert | v1.0 | v1.9 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v1.9 | Markertest auf der Brille fehlt |
| JSON-Übergabedatei | v1.2 | v1.9 | nach jedem größeren Schritt |
| Tests zu allem Programmierten im Repo | v1.4 | v1.9 | angelegt, nur Rechner-Tests |
| Versionsnummer im Mod-Namen in Tinkerglass | v1.7 | v1.9 | per Test geprüft |

## Stand

- [x] Einblendung funktioniert auf der Brille: Testkasten gesehen (deine Angabe, Version 0.1.1)
- [x] Programm erhält Videobilder, Testkasten und Spielkarte eingeblendet laut Log (25.12., 02:02:40 und 02:03:31) [1]
- [x] Kein Absturz im Report (`last_crash`: leer) [1]
- [x] Version 0.1.3 gebaut und veröffentlicht; Tests und Build auf GitHub erfolgreich [2]
- [ ] Markererkennung auf der Brille: nicht geprüft

## Warum der Kasten nur einmal zu sehen war

- Er ist das Testbild und erscheint nur in den ersten Sekunden nach dem Einschalten (0.1.1: 30 s), danach folgt die Spielkarte.
- Die Spielkarte ist ohne erkannten Marker fast leer (kleines Fadenkreuz, Zahl).
- Erneutes Wählen im Menü schaltet den Mod aus.

## Neu in 0.1.3

- Testbild nur noch 10 s
- Größeres Fadenkreuz
- Vier Kästchen unten (Marker 0–3): grün, solange die Kamera den Marker liest
- „Download report“ enthält `game.log`: Frames, Marker, Trefferzahl, Bildgröße, Helligkeit

## Damit Monster erscheinen

1. `docs/marker_A4.pdf`, Seiten 1–4, in 100 % drucken [3].
2. Drohne mit O4 einschalten, Videobild in der Brille. Funke nicht nötig: das Spiel liest nur das Bild, Schuss automatisch.
3. App neu laden, **Just try it (until restart)**; Name muss **v0.1.3** zeigen.
4. Mod einschalten, Menüs schließen, 10 s Testbild abwarten.
5. Marker gut beleuchtet, gerade vor die Kamera; nah beginnen. Kästchen grün = erkannt.
6. Fadenkreuz auf dem Monster halten.
7. **Vor dem Neustart:** Logs → **Download report**, Datei schicken.

## Rückmeldung an Claude

- Keine Live-Sicht möglich: diese Sitzung hat keine Verbindung zur Brille.
- Weg: Report-Datei nach dem Test schicken (ein Klick).

| Beobachtung | Nächster Schritt |
|---|---|
| Kästchen wird grün, Monster da | Funktion bestätigt |
| Kästchen wird grün, kein Monster | Zeichenfehler suchen (Report) |
| Kästchen bleibt dunkel | Erkennung suchen: Helligkeit und Bildgröße im Report |
| Nicht einmal Fadenkreuz | Anzeige prüfen (Report) |

## Flags

- ⚑ **Hitze O4:** Air Unit wird heiß und kann sich bei Überhitzung abschalten; für Belüftung sorgen (Ventilator), nicht anfassen [4].
- ⚑ **Propeller ab:** beim Test auf dem Tisch [4].
- ⚑ **Risiko Brille:** keine Recovery-Partition; nur „Try“ verwenden [5].
- ⚑ **Report:** enthält Geräteprotokolle; laut Tinkerglass-Code keine Seriennummern [6].
- ⚑ **Eigener Build:** App enthält selbst gebautes 0.4.0; Report-Funktion dafür von uns ergänzt.
- ⚑ **Log:** `game.log` wird bei jedem Einschalten neu geschrieben und geht beim Neustart verloren.
- ⚑ **Öffentlich:** Repository und App für alle sichtbar, inklusive Name „Blunaa“.

## Offen

- [ ] Markertest mit 0.1.3
- [ ] Lizenzvariante (derzeit AGPL-3.0-or-later)
- [ ] Repository für „Upcoming“: Anlegen durch dich
- [ ] USB-Treiber-Thema
- [ ] T15-Trigger (später)

## Lücken

- Erkennungsreichweite, Bildrate, CPU-Last unbekannt.
- Markererkennung nur mit künstlichen Bildern geprüft.

## Quellen (Abruf 25.12.2026)

1. Deine Report-Datei, erstellt 25.12.2026 02:05 UTC
2. https://github.com/BlunaaEx/blunaa-fpv-invaders/actions
3. https://github.com/BlunaaEx/blunaa-fpv-invaders/blob/main/docs/marker_A4.pdf
4. https://hobbydrone.cz/user/related_files/dji_o4_air_unit_series_user_manual_v1_en.pdf (DJI-Handbuch, Händlerkopie)
5. https://github.com/tinkerglass-org/tinkerglass/blob/v0.4.0/docs/safety.md
6. https://github.com/tinkerglass-org/tinkerglass/blob/v0.4.0/host/core/src/report.ts
