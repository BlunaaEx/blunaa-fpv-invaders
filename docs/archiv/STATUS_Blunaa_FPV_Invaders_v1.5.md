# STATUS Blunaa - FPV Invaders v1.5

Stand 24.12.2026 · v1.5 · Fortsetzung von v1.5

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Statuspapier MD + PDF, fortlaufend versioniert | v1.0 | v1.5 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v1.5 | Gerätetest fehlt |
| JSON-Übergabedatei | v1.2 | v1.5 | fortgeschrieben |
| Tests zu allem Programmierten im Repo | v1.5 | v1.5 | angelegt, nur Rechner-Tests |

## Stand

- [x] Code im Repository: https://github.com/BlunaaEx/blunaa-fpv-invaders [1]
- [x] `LICENSE` CC0 ersetzt durch AGPL-3.0, `README.md` ersetzt (von dir freigegeben)
- [x] Build-Ablauf auf GitHub erfolgreich: Tests, Bau, Veröffentlichung [2]
- [x] Mod für die Brille im Build-Ablauf kompiliert (`fpv_invaders`, 39000 Byte, erster Lauf) [2]
- [x] Web-App veröffentlicht laut GitHub-Ablauf: https://blunaaex.github.io/blunaa-fpv-invaders/app/
- [ ] Web-App im Browser geöffnet: **nicht geprüft** (Adresse aus der Arbeitsumgebung nicht erreichbar)
- [ ] Test auf der Brille: **nicht erfolgt**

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

## Einrichtung (nur „Try“, nach Neustart weg)

1. Brille einschalten, per USB an den Rechner; App in Chrome oder Edge öffnen [1], Seite neu laden, **Connect**.
2. Reiter **More** → **Developer mode** an.
3. Reiter **Mods** → **Add or remove mods**.
4. Bisherige Mods angehakt lassen, **Blunaa - FPV Invaders** anhaken, **Analog FPV** abwählen.
5. **Just try it (until restart)**. **Nicht** „Install“, „Update permanently“ oder „Downgrade permanently“.
6. Aus `docs/marker_A4.pdf` nur Seiten 1–4 drucken, 100 %.
7. Air Unit verbinden; in der Brille More → tinkerglass → Mods → Blunaa - FPV Invaders einschalten.

Fehlt „Just try it“: abbrechen, nichts anklicken. Windows: einmalig WinUSB-Treiber für „BULK Interface (Interface 4)“ (Zadig) [2].

## Korrektur gegenüber v1.5

- ⚑ Die erste App-Fassung bot bei installiertem Tinkerglass nur dauerhaftes Installieren an. Jetzt als Preview gebaut; Knopf in der Demo-Ansicht lokal geprüft, nicht mit Brille.
- ⚑ „Try“ über eine bestehende Installation ist laut Tinkerglass auf Hardware **noch nicht validiert** (Rückkehr der Installation nach Neustart) [3].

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

- [ ] Web-App öffnen; erster Test und `game.log`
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
