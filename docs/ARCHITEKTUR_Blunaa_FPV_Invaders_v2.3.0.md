# Architektur Blunaa - FPV Invaders v2.3.0

Stand 26.12.2026 · v2.3.0 · Neuaufbau prüfen: höchste Bildrate, stabilste Gegnerposition; nichts davon umgesetzt

## Kurzfassung (Einschätzung)

- Kein kompletter Neubau in anderer Sprache oder Engine. Kern neu ordnen und zuerst einen Prüfstand mit echten Flugaufnahmen bauen.
- Die Bildrate ist im Ruhezustand durch den Mod selbst auf 30 begrenzt. Die Kamera liefert rund 50 [1].
- Die Stabilität begrenzt vor allem, dass Entfernung und Drohnenlage unbekannt sind.

## Messung auf der Brille (dein Log, Version 2.2.0)

| Wert | Median | 90 % liegen darunter | Höchstwert |
|---|---|---|---|
| Zeit je Bild | 35 ms | 49 ms | 103 ms |
| Verfolgung | 10 ms | 16 ms | 20 ms |
| Zeichnen | 12 ms | 27 ms | 46 ms |
| Senden | 6 ms | 13 ms | 71 ms |
| Verzug Kamerabild bis Overlay | 24 ms | 169 ms | 511 ms |

- Grundlage: 52 Messfenster zu je 5 s; 89 % von 6756 Bildern wurden verfolgt, 16 Abschüsse.
- Mit 2.0.0 waren es rund 130 ms je Bild.
- Der Verzug ist ein gleitender Wert am Ende jedes Fensters, kein Mittel über alle Bilder.
- ⚑ Das Log stammt von 2.2.0. Die Drehansichten (2.3.0) sind darin nicht enthalten.

## Was die Plattform hergibt

| Punkt | Befund | Quelle |
|---|---|---|
| Rechner | Unisoc E3T, 4× Cortex-A55 | [2] [3] (Dritte, nicht von DJI) |
| Grafikchip für Apps | keine OpenGL-Bibliotheken gefunden, Zeichnen in Software | [2] |
| Bildebenen | eine Videoebene (NV12), zwei Grafikebenen | [3] |
| Kamerakanal | 1440×1080, rund 50 Bilder/s | [1] |
| Lagesensor | nur der in der Brille (Kopf), 100 Hz | [4] |
| Flugdaten der Drohne | in tinkerglass 0.4.0 keine Schnittstelle gefunden | [4] |
| Mod-Bau | C mit dem Android NDK | [5] |

⚑ Der Lagesensor der Brille hilft nicht: Er misst deinen Kopf, das Video zeigt die Drohnenkamera.

## Vorschläge

| Nr | Vorschlag | Bildrate | Stabilität | Aufwand | Urteil |
|---|---|---|---|---|---|
| R1 | Prüfstand: Flugaufnahme einmal aufzeichnen, am Rechner immer wieder durchrechnen [6] | – | sehr hoch (macht messbar) | klein | ✓ zuerst |
| R2 | Kern neu ordnen: Aufnahme, Verfolgung, Weltmodell, Zeichnen, Ausgabe als getrennte Stufen | mittel | mittel | mittel | ✓ |
| R3 | Eigener Anker je Gegner (S1) | – | hoch | klein bis mittel | ✓ |
| R4 | Von 30 auf 50 Bilder/s | hoch in ruhigen Phasen | weniger Nachlauf | klein, plus Messung | ✓ mit Vorbehalt Wärme |
| R5 | Fertige Gegnerbilder statt Zeichnen beim Start; Zeichnen auf mehrere Kerne (F4, F5) | hoch | – | mittel | ✓ |
| R6 | Muster-Verfolger je Gegner (MOSSE) zum Wiederfinden [7] | etwas Kosten | mittel | mittel | ○ nach R3 |
| R7 | Ebenen-Modell (Homographie) [8] | etwas Kosten | im Flug über Boden mittel | mittel | ○ nur nach Messung in R1 |
| R8 | C++ mit OpenCV | unklar | gleiche Verfahren, fertig erprobt | groß | ○ Größe und Bau ungeprüft |
| R9 | Vollständiges 3D-SLAM (PTAM, ORB-Art) [9] | niedriger | unter Flugbedingungen unsicher | sehr groß | ✗ |
| R10 | Sichtbild plus Lagesensor (wie LEVIO) [10] | – | wäre hoch | sehr groß | ✗ kein Drohnensensor |
| R11 | Flugdaten über OSD oder Funke beschaffen | – | unbekannt | Erkundung | ○ offen, keine Schnittstelle gefunden |
| R12 | Video selbst anzeigen und Gegner fest hineinrechnen | – | exakt deckungsgleich | groß | ✗ verzögert das Flugbild |
| R13 | Rechnen auf PC oder Handy | – | mehr Rechenleistung | groß | ✗ Kabel und Verzug |
| R14 | Spiel-Engine (Godot, Unity) oder Neubau in Rust | unklar | – | sehr groß | ✗ kein Grafikzugriff belegt, Mod-Bau ist C |

## Analyse (Einschätzung)

**Bildrate**
- Bei 50 Bildern bleiben 20 ms je Bild. Verfolgung läuft schon auf eigenem Kern; Zeichnen plus Senden lagen im Median bei rund 18 ms, in vollen Momenten bei 40 ms. 50 werden also nicht durchgehend erreicht.
- R4 zuerst als Schalter bauen und Wärme und Akku auf der Brille beobachten.

**Stabilität**
- Das Overlay erscheint nach dem Video, zu dem es gehört. Verzugsspitzen lassen Gegner schwimmen. R2 und R4 verkleinern das.
- Bei Nahem und Fernem zugleich ist R3 der größte bekannte Gewinn: im Versuch mit gezeichneten Bildern 30,7 auf 1,6 Verfolgungs-Pixel.
- R9 und R10: Eine einzelne Kamera kennt keinen Maßstab, und bei reiner Drehung lässt sich keine Tiefe bestimmen [9]. FPV-Flug besteht zu großen Teilen aus schnellen Drehungen.
- R10 läuft auf sehr kleiner Hardware (20 Bilder/s auf 160×120) [10]; das zeigt, dass Rechenleistung nicht das Haupthindernis ist.

## Empfohlene Reihenfolge (Einschätzung)

1. R1: Du zeichnest einmal am PC auf, ich baue das Abspielen.
2. R3 gegen diese Aufnahme bauen und messen.
3. R4 und R5 für die Bildrate.
4. R2 schrittweise dabei, mit den vorhandenen Tests als Netz.
5. R6 oder R7 nur, wenn R1 zeigt, dass noch etwas fehlt.

## Lücken

- Keine Aufnahme aus deinem Flug vorhanden; alle Genauigkeitswerte stammen aus gezeichneten Bildern.
- Ob der Drohnenkanal mit angeschlossenem O4 auch 50 Bilder an unseren Mod liefert, ist nicht gemessen.
- Angaben zu Rechner und Grafik stammen von Dritten [2] [3].

## Quellen (Abruf 26.12.2026)

1. https://github.com/tinkerglass-org/tinkerglass/blob/main/docs/safety.md (gelesen im Stand b461e9a)
2. https://habr.com/ru/articles/1119314/
3. https://github.com/ggurov/dji-goggles3-display-unit/blob/master/AGENTS.md
4. https://github.com/tinkerglass-org/tinkerglass/blob/main/docs/architecture.md (Stand b461e9a)
5. https://github.com/tinkerglass-org/tinkerglass/blob/main/docs/mods.md (Stand b461e9a)
6. https://github.com/tinkerglass-org/tinkerglass/blob/main/docs/dev.md (Aufzeichnung mit „tg screencast --out“, Stand b461e9a)
7. https://mlanthology.org/cvpr/2010/bolme2010cvpr-visual
8. https://docs.opencv.org/4.x/d1/de0/tutorial_py_feature_homography.html
9. https://arxiv.org/pdf/1607.00470
10. https://arxiv.org/html/2602.03294v1
