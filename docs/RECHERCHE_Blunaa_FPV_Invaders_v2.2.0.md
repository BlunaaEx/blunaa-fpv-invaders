# Recherche Blunaa - FPV Invaders v2.2.0

Stand 26.12.2026 · v2.2.0 · Marker-Idee, Vor/Zurück, Vorschläge zu Bildrate und Stabilität, Design

## Kurzfassung

- Marker-Idee: umsetzbar und nach Versuch am Rechner sinnvoll, als Ergänzung zum jetzigen Verfahren.
- Vor/Zurück: bei gleich weit entferntem Bild gut, bei Nahem und Fernem zugleich schwach.
- Zur Frage, welcher Grafikstil bei Spielern am besten ankommt, habe ich keine belastbare Quelle für AR-Spiele gefunden.

## 1. Idee: eigener Marker je Monster

Gemeint ist eine gut erkennbare Stelle im Videobild (kein gedruckter oder sichtbarer Marker), an der das Monster hängt. Beim nächsten Monster wird eine neue Stelle gesucht.

| Punkt | Bewertung (Einschätzung) |
|---|---|
| Vorteil: richtige Entfernung | Die Stelle bewegt sich wie ihre Umgebung, auch wenn Nahes und Fernes verschieden schnell wandern |
| Vorteil: Aufwand | Ein Monster braucht rund 25 Punkte; das jetzige Verfahren nutzt bis zu 48 |
| Nachteil: braucht Struktur | Himmel, Wasser, Nebel: keine Stelle; Monster kann dort nicht erscheinen oder muss zurückfallen |
| Nachteil: bewegte Dinge | Hängt die Stelle an Auto, Person oder Ast, wandert das Monster mit |
| Nachteil: außer Sicht | Außerhalb des Bildes gibt es keine Stelle; dort gilt weiter das jetzige Verfahren mit Ortsgedächtnis |
| Nachteil: Größe und Winkel | Bei starkem Näherkommen muss die Stelle neu gewählt werden |

Vorschlag: Mischform. Das jetzige Verfahren läuft weiter; solange das Monster sichtbar ist, korrigiert der eigene Anker. Der Erscheinungsort wird nicht mehr rein zufällig gewählt, sondern dort, wo das Bild Struktur hat.

- Vergleichbar: ARCore setzt Objekte an Anker und rät, Objekte höchstens 8 m vom Anker entfernt zu halten [1].
- Eine Google-Arbeit verankert Objekte mit einem Bereichs-Tracker plus Gyroskop [2]. Die Drohnen-Gyrodaten stehen uns nicht zur Verfügung.

## 2. Test vor und zurück

Versuch am Rechner: gezeichnete Bilder, Annäherung und Rückweg. Werte in Verfolgungs-Pixeln (240 breit); auf dem 1440 breiten Schirm mal 6. „Anker“ ist ein Versuchsaufbau, nicht im Mod.

| Fall | Heute, größter Fehler | Mit Anker, größter Fehler |
|---|---|---|
| Alles gleich weit, Faktor 1,8 vor und zurück | 0,5 | 0,6 |
| Vorwärts: Fernes 1,2, Nahes 1,8; naher Punkt | 30,7 | 1,6 |
| Rückwärts: Fernes 0,85, Nahes 0,6; naher Punkt | 10,9 | 1,6 |
| Seitwärts: Fernes 20 px, Nahes 60 px; naher Punkt | 36,6 | 5,4 |

- Nach dem Rückweg liegt der Fehler heute bei 1,4 (vorwärts) und 4,1 (rückwärts).
- ⚑ Der Test im Repository hält die Schwäche mit zwei Entfernungen als bekannte Grenze fest.

## 3. Bildrate: 3 neue Vorschläge

Ausgang (2.0.0 auf der Brille): Verfolgung 23 ms, Zeichnen 57 ms, Senden 48 ms. Werte für 2.1.0 und neuer fehlen noch.

| Nr | Vorschlag | Inhalt | Einschätzung |
|---|---|---|---|
| F4 | Zeichnen und Senden auf mehrere Kerne | Bildstreifen parallel bearbeiten; die Brille hat vier Kerne [3] | wirkt auf die größten Posten; mehr Wärme |
| F5 | Monsterbild in Stufen vorrechnen | einmal je Größe skalieren, danach nur kopieren | bei einem Monster wenig Speicher; Größe springt in Stufen |
| F6 | Gleich im Zielformat zeichnen | die Overlay-Karte erwartet vormultiplizierte Farben [4]; Umrechnung beim Senden entfiele | größerer Umbau der Zeichenfunktionen |

## 4. Stabilität: 3 neue Vorschläge

| Nr | Vorschlag | Inhalt | Einschätzung |
|---|---|---|---|
| S1 | Eigener Anker je Monster | Abschnitt 1 | größter gemessener Gewinn (30,7 auf 1,6) |
| S2 | Perspektive mitrechnen | Homographie statt Verschieben, Drehen, Zoom; braucht mindestens vier richtige Punkte [5] | hilft beim Kippen über ebenem Boden, löst zwei Entfernungen nicht |
| S3 | Aussehen der Stelle merken | Korrelationsfilter (MOSSE) findet die Stelle nach Verlust wieder; erkennt Verdeckung [6] | sinnvoll als zweiter Schritt nach S1 |

## 5. Design: was die Quellen hergeben

- Retro-Shooter: PC Gamer beschrieb 2023 ein weiteres starkes Jahr für das Genre und nennt mehrere gut aufgenommene Titel [7]. ⚑ Der Artikel ist von Dezember 2023.
- Lesbarkeit über Bildern: eine Übersichtsarbeit nennt undurchsichtige Hinterlegungen als wirksamsten Stil; bei Video-Durchsicht hilft eine 1 px schmale Kontur, breitere bringt nichts. Als Kontrast wird dort für Video-Durchsicht 7:1 genannt [8]. Die Studien betreffen Schrift in AR-Brillen, nicht Spiele im Drohnenbild.
- Steam-Auswertung Q1 2026 betrachtet Genres, keine Grafikstile [9].

## Quellen (Abruf 26.12.2026)

1. https://developers.google.com/ar/develop/developer-guides/anchors
2. https://arxiv.org/pdf/1907.06796
3. https://github.com/tinkerglass-org/tinkerglass/blob/main/docs/safety.md (Stand Commit b461e9a)
4. https://github.com/tinkerglass-org/tinkerglass (Datei tg_popup.h, Stand Commit b461e9a)
5. https://docs.opencv.org/4.x/d1/de0/tutorial_py_feature_homography.html
6. https://mlanthology.org/cvpr/2010/bolme2010cvpr-visual
7. https://www.pcgamer.com/uk/it-was-another-great-year-for-boomer-shooters-but-can-we-call-them-something-else-now/
8. https://link.springer.com/article/10.1007/s10055-024-00949-6
9. https://howtomarketagame.com/2026/05/14/2026-q1-games/
