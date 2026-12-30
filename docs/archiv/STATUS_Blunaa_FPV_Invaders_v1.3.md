# STATUS Blunaa - FPV Invaders v1.3

Stand 23.12.2026 · v1.3 · Fortsetzung von v1.2

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Statuspapier MD + PDF, fortlaufend versioniert | v1.0 | v1.3 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v1.3 | Gerätetest fehlt |
| JSON-Übergabedatei | v1.2 | v1.3 | angelegt |

## Stand

- [x] Projektname: Blunaa - FPV Invaders
- [x] Ziel: Tinkerglass 0.4.0, Schießen automatisch
- [x] Setup laut dir: Jumper T15 (EdgeTX), Goggles 3, Flywoo Flylens 75, O4 Air Unit
- [x] Host-Tests gegen 0.4.0 bestanden: 120 synthetische Markerbilder; keine Treffer in leeren und Rauschbildern; Spiellogik; Start/Stopp mit Ersatzkamera
- [x] Mod wird von der Modauswahl in 0.4.0 erfasst
- [x] Bau der Web-App unter Unterpfad geprüft (mit offiziellem 0.4.0-Paket, ohne den Mod)
- [ ] Bau für die Brille (Android NDK): **nicht erfolgt**
- [ ] Test auf der Brille: **nicht erfolgt**
- [x] Repository angelegt, öffentlich: https://github.com/BlunaaEx/blunaa-fpv-invaders-
- [ ] Code hochgeladen: **nicht erfolgt** (GitHub-Konto nicht mit Claude verbunden)
- [ ] Link: **noch nicht aktiv**

## Was Version 0.1.0 kann

| Funktion | Stand |
|---|---|
| Kamerabild lesen | Code aus Tinkerglass Screen Cast; dort mit O4 Air Unit validiert [5] |
| Marker 36h11, Nr. 0–3 | Leser von fr0gzero unverändert [6] |
| Monster (eigene Pixelgrafik), 3 Treffer, Punktezähler | neu |
| Schießen | automatisch: Fadenkreuz 0,3 s auf dem Monster |
| T15-Trigger, Feuerbälle, Waffen | nicht enthalten |
| Einfluss auf die Drohne | keiner, nur Anzeige |

## Einrichtung

1. GitHub mit Claude verbinden: https://claude.ai/customize/connectors/integration-github
2. Repository: Settings → Pages → Source: **GitHub Actions**.
3. Ersetzen von `LICENSE` (jetzt CC0) und `README.md` freigeben.
4. Ich lade hoch; der Ablauf testet, baut und veröffentlicht.
5. Geplanter Link (noch nicht aktiv): `blunaaex.github.io/blunaa-fpv-invaders-/app/`
6. Link in Chrome oder Edge öffnen, Brille per USB verbinden, Developer mode einschalten, Mod und bisherige Mods wählen, **Try**.
7. Marker 0–3 bei 100 % drucken (schwarzes Quadrat 170 mm) [1].
8. Air Unit verbinden, More → tinkerglass → Mods → Blunaa - FPV Invaders einschalten.

## Flags

- ⚑ **Erster Test ohne Flug:** ohne Propeller, Drohne auf dem Tisch, Marker davor.
- ⚑ **Risiko Brille:** keine Recovery-Partition, kein bekannter Weg zum Neuflashen [5]. Nur „Try“ verwenden.
- ⚑ **Lizenz:** Der Code enthält AGPL-Teile; das Repository darf nicht als CC0 angeboten werden. `LICENSE` muss AGPL-3.0 sein.
- ⚑ **Öffentlich:** Repository und Web-App sind für alle sichtbar, inklusive Name „Blunaa“.
- ⚑ **Eigener Build:** Die App enthält ein selbst gebautes 0.4.0, nicht das offizielle Release.
- ⚑ **Anzeige:** Monster liegen über dem OSD; Verzögerung ungemessen.
- ⚑ **Ausrichtung:** Annahme: Kamerabild höhenfüllend und mittig. Auf der Brille prüfen.
- ⚑ **Konflikte:** Analog-HUD nutzt dasselbe Overlay; Betrieb neben Screen Cast (Drohnenquelle) ungeprüft.
- ⚑ **Flug draußen:** Luftraumbeobachter erforderlich [7].

## Offen

- [ ] GitHub verbinden, Pages aktivieren, Ersetzen freigeben
- [ ] Erster Lauf des Build-Ablaufs
- [ ] Erster Test und `game.log`

## Lücken

- Markererkennung nur mit künstlichen Bildern geprüft, nicht mit echtem O4-Bild.
- Reichweite, Bildrate, CPU-Last unbekannt.
- Build-Ablauf noch nie auf GitHub ausgeführt; Fehler beim ersten Lauf sind möglich.
- T15-Trigger: kein belegter Weg, Kanalwerte im Mod zu lesen.

## Quellen (Abruf 23.12.2026; [3][5][7][9] teils gespeicherte Kopien)

1. https://github.com/fr0gzero/fr0gOS
2. https://github.com/tinkerglass-org/tinkerglass
3. https://github.com/tinkerglass-org/tinkerglass/blob/main/docs/mods.md
4. https://github.com/tinkerglass-org/tinkerglass/blob/main/docs/dev.md
5. https://github.com/tinkerglass-org/tinkerglass/blob/main/docs/safety.md
6. https://github.com/fr0gzero/fr0gzero-Goggle/tree/fr0g-ar
7. https://www.easa.europa.eu/en/the-agency/faqs/i-am-drone-racing-andor-flying-drones-goggles-fpv-open-category
8. https://dev.tinkerglass.org
9. https://github.com/betaflight/betaflight/pull/8813
