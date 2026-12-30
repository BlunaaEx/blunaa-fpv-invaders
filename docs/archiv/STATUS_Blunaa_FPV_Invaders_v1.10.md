# STATUS Blunaa - FPV Invaders v1.10

Stand 25.12.2026 · v1.10 · Fortsetzung von v1.9

## Regeltabelle

| Protokoll | Seit | Stand | Einschätzung |
|---|---|---|---|
| Statuspapier MD + PDF, fortlaufend versioniert | v1.0 | v1.10 | eingehalten |
| Nur belegte Fakten mit Quelle | v1.0 | v1.10 | Einschätzungen gekennzeichnet |
| JSON-Übergabedatei | v1.2 | v1.10 | nach jedem größeren Schritt |
| Tests zu allem Programmierten im Repo | v1.4 | v1.10 | nur Rechner-Tests |
| Versionsnummer im Mod-Namen in Tinkerglass | v1.7 | v1.10 | per Test geprüft |
| Vor großen Änderungen fragen | v1.10 | v1.10 | Freigabe ausstehend |

## Stand

- [x] Markertest auf der Brille: ein Alien ist erschienen (deine Angabe)
- [ ] Report zu diesem Test liegt nicht vor

## Herkunft der Marker

- Erkennungscode (`ar_tags`, MIT) aus fr0gzero-Goggle, Markerbogen aus fr0gOS [1]
- Dein Video (analoger Flug) gehört zu fr0gOS; dort hängen die Monster unter gedruckten Markern [1]
- Video selbst nicht geöffnet; gesehen: README und Beispielclips aus dem Repository [1]

## Dein Wunsch

| Wunsch | Machbarkeit | Grundlage |
|---|---|---|
| Zufällige Aliens ohne Marker, fest im Raum | Teilweise: Bildverfolgung (Kamerabewegung aus dem Bild schätzen) | Einschätzung, nicht erprobt |
| HUD: Waffe, Munition, Leben, Punkte | ja, reine Spieldaten | eigener Code |
| HUD: Flugdaten | möglich: aus dem Betaflight-OSD lesen, wie tg-hud | [2] |
| Soundeffekte | nur Piepsmuster über den Summer der Brille | [3] |

## Vorschlag

1. **0.2.0:** freie Aliens per Bildverfolgung, Spiel-HUD mit Waffe, Munition, Nachladen (automatisch).
2. **0.3.0:** Flugdaten und Summer-Töne; dafür Zusatzteil im Brillen-Oberflächenprozess.

## Flags

- ⚑ **Ohne Marker:** Aliens können driften; nach schnellen Drehungen oder Flips Position verloren (Einschätzung). Keine Tiefe: sie stehen nicht wie echte Gegenstände im Raum.
- ⚑ **Rechenleistung:** auf der Brille nicht gemessen.
- ⚑ **0.3.0 höheres Risiko:** Code läuft im Oberflächenprozess der Brille; Absturz trifft die Anzeige. Keine Recovery-Partition [4].
- ⚑ **Konflikt:** tg-hud und OSD Fonts nutzen Eingriffe in das OSD [2].
- ⚑ **Flugdaten:** nur Werte, die der Flugcontroller im OSD anzeigt.
- ⚑ **Ton:** auf der DJI-Datenseite kein Lautsprecher oder Kopfhöreranschluss genannt [5].

## Offen

- [ ] Freigabe 0.2.0
- [ ] Lizenzvariante, Repository „Upcoming“, USB-Treiber, T15-Trigger

## Quellen (Abruf 25.12.2026)

1. https://github.com/fr0gzero/fr0gOS
2. https://github.com/evan-zubov/tg-hud
3. https://github.com/tinkerglass-org/tinkerglass/blob/v0.4.0/mods/sounds/README.md
4. https://github.com/tinkerglass-org/tinkerglass/blob/v0.4.0/docs/safety.md
5. https://www.dji.com/goggles-3/specs
