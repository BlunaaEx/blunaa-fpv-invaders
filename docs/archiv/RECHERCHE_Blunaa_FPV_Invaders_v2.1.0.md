# Recherche Blunaa - FPV Invaders v2.1.0: Bildrate und Verankerung

Stand 26.12.2026 · v2.1.0

## Stand der Umsetzung

- F1, F2, F3, A1, A2, A3 sind seit v2.1.0 eingebaut, auf der Brille nicht getestet. Einzelheiten im Statuspapier.
- Der folgende Text ist der Entscheidungsstand von v2.0.0.

## Ausgangslage

- 0.2.1 auf der Brille: meist 72–94 ms je Bild, rund 11–14 Bilder/s (deine Reports; berechnet).
- Während der Testkarte (kleine Fläche): 38–48 ms. Darin steckt die Kameraverfolgung; genaue Aufteilung erst mit 2.0.0 im Log.
- Die Bildquelle liefert etwa 50 Bilder/s, der Mod fordert 30 an [1]; die Warteschlange fasst 1 Bild [2].
- Die Brille hat vier Prozessorkerne [3]; unser Spiel rechnet nacheinander in einem.

## Bildrate: 3 Vorschläge

| | Vorschlag | Was passiert | Risiko |
|---|---|---|---|
| F1 | Verfolgung schneller | Suche auf Ganzzahlen und NEON-Befehle umstellen [4] | Genauigkeit muss die vorhandenen Verfolgungstests bestehen |
| F2 | Zwei Threads | Verfolgung und Zeichnen parallel auf zwei Kernen | Takt nach der langsameren Stufe; Verzögerung je Bild bleibt |
| F3 | Weniger zeichnen | HUD und Waffe nur bei Änderung neu; optional kleinere Waffe | Mehr Zustände, Gefahr von Bildresten |

⚑ Eine kleinere Zeichenfläche mit Hochskalieren sieht die Overlay-Schnittstelle nicht vor [5].

Einschätzung: zuerst die Messung aus 2.0.0 abwarten, dann F1 und F2.

## Verankerung: woher die Ungenauigkeit kommt

- Die Überlagerung entsteht aus einem Bild, das bei Fertigstellung schon eine Bildzeit alt ist (Einschätzung: Gegner hängen bei Bewegung nach).
- Das Verfahren kennt nur Verschieben, Rollen und Zoomen [6]. Das Objektiv der O4 hat 117,6° Bildwinkel [7]; Verzerrung und Perspektive bildet das Modell nicht ab.
- Jeder neue Bezugsausschnitt addiert einen kleinen Fehler (Drift) [6].
- Gesucht wird in kleinem Umkreis; schnelle Bewegungen gehen verloren [6].

## Verankerung: 3 Vorschläge

| | Vorschlag | Was passiert | Risiko |
|---|---|---|---|
| A1 | Vorausrechnen | Kamerabewegung um die gemessene Verzögerung fortschreiben | Überschwingen beim Abbremsen |
| A2 | Besseres Verfolgen | markante Ecken und Lucas-Kanade auf Bildpyramiden [8][9], Verzerrung herausrechnen | mehr Rechenzeit; Objektivwerte müssen gemessen werden |
| A3 | Ortsgedächtnis | mehrere Bezugsbilder speichern; beim Zurückschauen wiedererkennen und Gegner zurücksetzen (Prinzip Relokalisierung [10]) | Speicher und Rechenzeit; in gleichförmiger Umgebung unsicher |

Einschätzung: A1 ist der kleinste Schritt gegen Nachhängen, A3 wirkt gegen Drift, A2 gegen schnelle Bewegung und Ränder.

## Grenzen

- ⚑ Ein Kamerabild allein liefert keine Entfernung; beim seitlichen Flug verschieben sich nahe und ferne Dinge verschieden, was keiner der drei Vorschläge vollständig löst (Einschätzung).
- ⚑ Der Lagesensor, den tinkerglass anbietet, misst den Kopf (Brille), nicht die Drohne [11].
- ⚑ Lagedaten des Flugreglers zur Brille: nicht belastbar belegt, nicht geprüft.
- ⚑ Zahlen aus [9] stammen von Desktop-Rechnern und sind nicht auf die Brille übertragbar.

## Quellen (Abruf 25.12.2026)

1. https://github.com/tinkerglass-org/tinkerglass/tree/v0.4.0/mods/screencast (drone.c, Kommentar zur Bildrate)
2. https://github.com/tinkerglass-org/tinkerglass/blob/v0.4.0/contract/device.json
3. https://github.com/tinkerglass-org/tinkerglass/blob/v0.4.0/docs/safety.md
4. https://developer.android.com/ndk/guides/cpu-arm-neon
5. https://github.com/tinkerglass-org/tinkerglass/blob/v0.4.0/device/sdk/tg_popup.h
6. https://github.com/BlunaaEx/blunaa-fpv-invaders/blob/main/src/track.c
7. https://www.dji.com/o4-air-unit/specs
8. https://docs.opencv.org/4.x/d4/dee/tutorial_optical_flow.html
9. https://arxiv.org/pdf/1701.03572
10. https://arxiv.org/pdf/1502.00956
11. https://github.com/tinkerglass-org/tinkerglass/blob/v0.4.0/device/core/hub/mod.json
