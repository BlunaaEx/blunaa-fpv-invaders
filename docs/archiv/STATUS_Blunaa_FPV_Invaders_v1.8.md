# STATUS Blunaa - FPV Invaders v1.8

Stand 25.12.2026 · v1.8 · Fortsetzung von v1.7

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Statuspapier MD + PDF, fortlaufend versioniert | v1.0 | v1.8 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v1.8 | Gerätetest fehlt |
| JSON-Übergabedatei | v1.2 | v1.8 | ab jetzt nach jedem größeren Schritt |
| Tests zu allem Programmierten im Repo | v1.4 | v1.8 | angelegt, nur Rechner-Tests |
| Versionsnummer im Mod-Namen in Tinkerglass | v1.7 | v1.8 | per Test geprüft |

## Stand

- [x] Code im Repository: https://github.com/BlunaaEx/blunaa-fpv-invaders [1]
- [x] `LICENSE` CC0 ersetzt durch AGPL-3.0, `README.md` ersetzt (von dir freigegeben)
- [x] Build-Ablauf auf GitHub erfolgreich: Tests, Bau, Veröffentlichung [2]
- [x] Mod für die Brille im Build-Ablauf kompiliert (`fpv_invaders`, 39000 Byte, erster Lauf) [2]
- [x] Web-App veröffentlicht laut GitHub-Ablauf: https://blunaaex.github.io/blunaa-fpv-invaders/app/
- [x] Web-App von dir geöffnet und benutzt
- [x] Erster Test: Mod läuft, Spiel nicht sichtbar

## Tests (`test/run.sh`, lokal und im Build-Ablauf bestanden)

| Bereich | Geprüft | Zeilen ausgeführt |
|---|---|---|
| Spiel, Zeichnen | 120 Markerbilder, Zielen, Treffer, Wiederkehr, Randfälle | game.c 100 % |
| Kameraquelle | Bildrate, Verkleinern 1:2, Warteschlange, Dienstausfall | drone.c 92 % |
| DJI-Bibliotheken | vollständig, Funktion fehlt, Bibliothek fehlt | mdc.c 100 % |
| Programm | Start/Stopp, Abschuss, Größenwechsel, Bildverlust, kein Video, Dienstausfall, Overlay belegt | main.c 99 % |
| Markerbogen | Seiten 1–4 = Nr. 0–3 | ar_tags.c 95 % |
| mod.json | eigene Prüfung und Tinkerglass-Prüfung | – |

Zeilenwerte: lokaler Lauf mit gcov am 24.12.2026. Alle Geräteschnittstellen sind durch Attrappen ersetzt.

## Brillentest 24.12.2026 (Version 0.1.0)

- [x] Mod per „Try“ gestartet, in der Brille gewählt, laut Menü aktiv (deine Angabe)
- [x] Kein Absturz, kein sichtbarer Fehler (deine Angabe)
- [ ] Keine Monster, kein Spiel, nur normales Videobild
- Ursache: **nicht festgestellt** (Logs liegen nicht vor)

## Diagnose-Version 0.1.1

- Erste 30 s: kleiner Testkasten in der Bildmitte (Magenta-Rahmen, gelbes Feld), danach das Spiel
- Alle 5 s: Zähler „Frames, markers seen, hits“ in Status und `game.log`
- Tests bestanden; Build und Veröffentlichung auf GitHub erfolgt

| Beobachtung | Bedeutung |
|---|---|
| Kasten sichtbar, danach Fadenkreuz | Anzeige geht; für Monster müssen Marker erkannt werden (Zähler) |
| Kasten sichtbar, danach nichts | Vermutung: bildschirmfüllende Karte ist das Problem |
| Nichts sichtbar | Karte wird nicht angezeigt oder Programm läuft nicht; Logs nötig |

## Korrektur

- v1.6 und v1.7 nannten im Kopf sich selbst als Vorgänger; inhaltlich sonst unverändert

## Version 0.1.2 (25.12.2026)

- Name und Menüeintrag: „Blunaa - FPV Invaders v0.1.2“; sonst wie 0.1.1
- [ ] USB-Treiber wird nach jedem Anschließen neu verlangt: Ursache unbekannt; Abhilfe laut Tinkerglass: eigener USB-Modus mit „Start at power-on“ (nur bei fester Installation) [3]

## Nächster Test (nur „Try“)

1. Brille neu starten, App-Seite neu laden [1], wie zuvor **Just try it (until restart)**.
2. Mod einschalten, **alle Menüs sofort schließen**, 30 s auf den Kasten achten, danach 1 Minute Marker anschauen.
3. **Vor dem Neustart:** App → **Logs** → **Download report**.
4. App → **More** → Developer mode → Terminal: `cat /data/tinkerglass/run/blunaa_fpv_invaders/game.log`
5. Report-Datei und Ausgabe schicken.

## Flags

- ⚑ **Erster Test ohne Flug:** ohne Propeller, Drohne auf dem Tisch, Marker davor.
- ⚑ **Risiko Brille:** keine Recovery-Partition, kein bekannter Weg zum Neuflashen [3]. Nur „Try“ verwenden.
- ⚑ **Tests:** bestanden heißt nicht auf der Brille lauffähig.
- ⚑ **Öffentlich:** Repository und Web-App sind für alle sichtbar, inklusive Name „Blunaa“.
- ⚑ **Eigener Build:** Die App enthält ein selbst gebautes 0.4.0, nicht das offizielle Release.
- ⚑ **Anzeige:** Monster liegen über dem OSD; Verzögerung ungemessen.
- ⚑ **Konflikte:** Analog-HUD nutzt dasselbe Overlay; Betrieb neben Screen Cast ungeprüft.
- ⚑ **Flug draußen:** Luftraumbeobachter erforderlich [4].
- ⚑ **Urheberrecht:** Code von Claude erzeugt; Schutz rein KI-erzeugten Codes ist zweifelhaft [5]. Lizenzrechte daran evtl. nicht durchsetzbar.

## Offen

- [ ] Test mit 0.1.2, Report und `game.log`
- [ ] Lizenzvariante entscheiden (derzeit AGPL-3.0-or-later)
- [ ] Repository für „Upcoming“: anlegen durch dich (Anlegen aus der Sitzung abgelehnt); App-Quellcode liegt nicht vor
- [ ] T15-Trigger (später)

## Lücken

- Markererkennung nur mit künstlichen Bildern geprüft, nicht mit echtem O4-Bild.
- Reichweite, Bildrate, CPU-Last unbekannt.

## Quellen (Abruf 24.12.2026)

1. https://blunaaex.github.io/blunaa-fpv-invaders/app/
2. https://github.com/tinkerglass-org/tinkerglass/blob/v0.4.0/README.md
3. https://github.com/tinkerglass-org/tinkerglass/blob/v0.4.0/docs/safety.md
4. https://www.easa.europa.eu/en/the-agency/faqs/i-am-drone-racing-andor-flying-drones-goggles-fpv-open-category (Stand 23.12.2026)
5. https://www.lto.de/recht/hintergruende/h/ki-kuenstliche-intelligenz-ai-coding-code-software-programmieren
