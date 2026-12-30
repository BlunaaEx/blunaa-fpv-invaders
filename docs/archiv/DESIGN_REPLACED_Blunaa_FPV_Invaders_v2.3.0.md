# Design REPLACED Blunaa - FPV Invaders v2.3.0

Stand 26.12.2026 · v2.3.0 · Vorschläge 10–14 nach deiner Beschreibung; nichts davon ist im Mod

## Grundlage

- REPLACED ist am 14.04.2026 für Windows und Xbox erschienen; Schauplatz ist ein anderes Amerika der 1980er mit der Stadt Phoenix City [1].
- 3D-Welt im Pixel-Look, Figuren von Hand gezeichnet, viele Lampen für die Figuren, bis zu 60 Lichtquellen [2].
- Die Entwickler nennen Licht den Kern jeder filmischen Szene [3], dazu dynamische Schatten und Nebel [4].
- ⚑ Genaue Farbanteile und Texturauflösung, wie in deiner Vorlage verlangt, standen in keiner Quelle. Die Farben folgen deiner Beschreibung.
- Die Figuren, Waffen und Geräte sind eigene Entwürfe.
- Gezeichnet in 320×240, dreifach vergrößert. Alle Schleier sind reine Transparenz, also das, was die Brillen-Überlagerung kann. Der Hintergrund steht für das Drohnenbild.

## 10. Natriumdampf

![Natriumdampf](design_v2.3.0_10_Natrium.png)

| Merkmal | Inhalt (Einschätzung) |
|---|---|
| Bild | Wächter mit Gasmaske, warmes Licht links, blaugrünes rechts; Pistole mit Dämpfer und Röhrenziffern |
| Stärke | Lesbar, nah an der Vorgabe |
| Haken | Balken und Abdunklung nehmen Sicht |

## 11. Neonregen

![Neonregen](design_v2.3.0_11_Neonregen.png)

| Merkmal | Inhalt (Einschätzung) |
|---|---|
| Bild | Überwachungsdrohne, Magenta und Cyan als Randlicht; Maschinenpistole mit roter LED-Anzeige, Regen |
| Stärke | Stärkste Farbwirkung |
| Haken | Regen und Farbschleier ändern jedes Bild alle Bildpunkte |

## 12. Suchscheinwerfer

![Suchscheinwerfer](design_v2.3.0_12_Suchlicht.png)

| Merkmal | Inhalt (Einschätzung) |
|---|---|
| Bild | Spinnenmaschine im Lichtkegel; Gewehr mit Reflexvisier und durchsichtigem Magazin |
| Stärke | Figur hebt sich am besten ab |
| Haken | Lichtkegel kennt keine echte Umgebung |

## 13. Wingman

![Wingman](design_v2.3.0_13_Wingman.png)

| Merkmal | Inhalt (Einschätzung) |
|---|---|
| Bild | Verstrahlter Koloss; Revolver rechts, Armgerät links mit Munition und Abschüssen; ohne Balken |
| Stärke | Volle Sicht, billigste Variante |
| Haken | Armgerät belegt eine Ecke |

## 14. Mündungsfeuer

![Mündungsfeuer](design_v2.3.0_14_Muendungsfeuer.png)

| Merkmal | Inhalt (Einschätzung) |
|---|---|
| Bild | Röhrenkopf-Gestalt im Moment des Schusses; Flinte, Hülsen, kurzer Lichtblitz |
| Stärke | Gutes Trefferfeedback |
| Haken | Nur ein Augenblick, kein Dauerstil |

## Was klappt und was nicht

| | Punkt aus deiner Vorlage | Warum (Einschätzung) |
|---|---|---|
| ✓ | Grober Pixel-Look, ungefiltert | in kleiner Auflösung zeichnen und vergrößern |
| ✓ | Zwei farbige Lichter auf Gegnern und Waffe | vorab berechnet, im Flug kostenlos |
| ✓ | Waffe mit 1980er-Mechanik | reine Zeichenarbeit |
| ✓ | Anzeigen am Gerät statt Schwebe-HUD | Röhren, LED, Armgerät |
| ✓ | Lichtblitz und Hülsen beim Schuss | zweite, vorab beleuchtete Fassung |
| ✗ | Unscharfer Hintergrund | die Überlagerung kann das Video nicht verändern |
| ✗ | Spiegelungen auf Boden und Pfützen | der Mod kennt die Geometrie nicht |
| ✗ | Echte Lichtstrahlen und Nebel im Raum | nur flache, durchscheinende Flächen |
| ✗ | Dauerhaft Regen, Korn, Farbschleier | jedes Bild alle Bildpunkte neu; heute werden nur geänderte Kacheln geschrieben |
| ✗ | 21:9-Balken | verdecken im 4:3-Bild rund 43 %; in den Entwürfen 30 % |
| ✗ | Kopfwippen und Kamerakippen | stört die Verankerung und die Flugsicht |

## Mein Vorschlag (Einschätzung)

- 13 als Grundlage, dazu das Zweifarbenlicht aus 10 und der Blitz aus 14.
- Ohne Balken, Regen und Farbschleier.
- Gegner vorab am Rechner beleuchtet und als fertige Bilder mitliefern, je drei Drehansichten. Bei 96×96 Bildpunkten wären das für 5 Gegner und 8 Schritte rund 4,4 MB unkomprimiert (Rechnung); heute belegen die Ansichten rund 21 MB.

## Quellen (Abruf 26.12.2026)

1. https://en.wikipedia.org/wiki/Replaced_(video_game)
2. https://bonus-action.com/feature/replaceds-director-taught-himself-everything-from-scratch-to-make-the-most-beautiful-pixel-art-game-of-the-year-i-just-got-a-keen-eye-on-things/
3. https://gamingbolt.com/replaced-interview-inspirations-for-art-style-ranged-and-melee-combat-exploration-and-more
4. https://store.epicgames.com/news/the-inspirations-and-innovations-of-replaced?lang=en-US
