# Leitfaden Blunaa - FPV Invaders v2.5.0: Mod in tinkerglass bereitstellen

Stand 28.12.2026 · v2.5.0 · Mod-Version 2.5.0

## Kurzantwort

| Weg | Für wen | Stand |
|---|---|---|
| A: eigene Web-App | jeder mit dem Link | läuft, nur „Just try it“ |
| B: Original-tinkerglass, Entwicklerversion | jeder mit Repo-Adresse | vorbereitet, noch nicht veröffentlicht |
| C: Mod-Katalog, geprüft | jeder, ohne Zusatzschalter | braucht Prüfung durch tinkerglass-Maintainer |

⚑ **tinkerglass.org (Release 0.4.0) kann keine fremden Mods aufnehmen.** Katalog und Repo-Adresse gibt es im Hauptzweig (dev.tinkerglass.org) [1][3][4].

⚑ Der offizielle Build nutzt SDK 1.9.0; tinkerglass 0.4.0 hat SDK 1.1.0 und lehnt das Paket ab [1].

## A: heute nutzen

1. https://blunaaex.github.io/blunaa-fpv-invaders/app/ in Chrome oder Edge öffnen, Brille per USB, Connect.
2. More → Developer mode. Mods → Add or remove mods → Blunaa - FPV Invaders.
3. **Just try it (until restart)**. ⚑ Nie Install drücken.

## Lab-Mod (seit 2.5.0)

- Zweiter Eintrag „Blunaa - FPV Invaders Lab“ in derselben App, zum Vergleichen; Ablauf im TESTPLAN.
- Nur über Weg A; der offizielle Paket-Build enthält ihn nicht.
- ⚑ „Own display plane“ hält DJIs Dienst „dji_arhome“ an: nur am Tisch.

## B: veröffentlichen (einmalig, macht du selbst)

- [ ] Brillentest bestanden (empfohlen, bevor andere den Mod laden)
- [x] Offizieller Paket-Build läuft in CI (SDK 1.9.0)
- [x] Release-Workflow im Repo, startet nur bei einem Versions-Tag
- [ ] GitHub → Repo → About (Zahnrad) → Topics: `tinkerglass-mod` [1]
- [ ] GitHub Desktop: History → Rechtsklick auf den neuesten Commit → Create Tag → `v2.5.0` → Push origin [5]
- [ ] Actions → „Mod release“ grün; unter Releases liegt `tinkerglass-mod.zip` [1]

Danach meldet der Workflow das Release an den öffentlichen Katalog-Server api.tinkerglass.org [1].

⚑ Release nicht von Hand in der GitHub-Weboberfläche anlegen: der Workflow legt es selbst an und würde an einem vorhandenen Release scheitern (Einschätzung aus dem Workflow-Code [2]).

⚑ Veröffentlichung ist öffentlich. Kopien und Katalog-Zwischenspeicher lassen sich nicht sicher zurückholen (Einschätzung).

## B: so laden es andere

1. https://dev.tinkerglass.org/ öffnen, App starten, Brille verbinden.
2. Developer mode → „Show and install untrusted mods“ (gilt nur für diese Sitzung) [1][3].
3. Adresse einfügen: `https://github.com/BlunaaEx/blunaa-fpv-invaders`
4. Preview → Try.

⚑ dev.tinkerglass.org ist laut eigener Seite ein ungetesteter Entwicklungsstand [4].
⚑ Ob dort „Try“ auch bei fest installiertem tinkerglass angeboten wird: nicht geprüft.
⚑ Der normale „Download report“ enthält unser game.log nicht; das kann nur Weg A.

## C: auf der Mod-Übersicht mit Version

- Die Übersicht zeigt Name und Version; der Name enthält „v2.5.0“.
- **Ohne angeschlossene Brille zeigt der öffentliche Katalog nur geprüfte (trusted) Versionen** [1]. Dein Wunsch braucht deshalb die Prüfung.

Schritte zur Prüfung:

1. Weg B abschließen.
2. Bei tinkerglass-mods ein Issue „Mod review“ öffnen [6]: https://github.com/tinkerglass-org/tinkerglass-mods/issues/new?template=mod-review.yml
3. Release-Link: `https://github.com/BlunaaEx/blunaa-fpv-invaders/releases/tag/v2.5.0`
4. Angaben wahrheitsgemäß: aktuell „Not tested on a device“; Kameradaten lesen, Overlay zeichnen, Liste der Tongeräte lesen, Töne auf einer USB-Tonkarte abspielen.
5. Ein Maintainer prüft den Quellcode und attestiert das Paket [6].

⚑ Annahme oder Dauer der Prüfung ist nicht zugesagt.
⚑ Jede neue Version braucht neues Release und neue Prüfung [6].

Ohne Prüfung siehst du die Version ohne Brille hier: GitHub → Releases (nach Weg B) und in der Themenliste https://github.com/topics/tinkerglass-mod (Repo, ohne Garantie für eine Versionsanzeige).

## Neue Version herausgeben

1. Version in `mod.json` (Feld, Name, Menütext) und README ändern; die Tests prüfen die Übereinstimmung.
2. Tag `v<Version>` wie oben.
3. Bei Weg C erneut zur Prüfung einreichen.

## Lizenz

Der Mod bleibt ein eigenes Repo; eine Übernahme in den tinkerglass-Code ist dafür nicht nötig [1][7]. AGPL-3.0 und deine NOTICE-Namensnennung gelten weiter. Ob die Maintainer den Zusatz akzeptieren: unbekannt.

## Quellen (Abruf 25.12.2026)

1. https://github.com/tinkerglass-org/tinkerglass/blob/main/docs/mods.md
2. https://github.com/tinkerglass-org/tinkerglass/blob/main/.github/workflows/mod-release.yml
3. https://github.com/tinkerglass-org/tinkerglass (README, Stand main und v0.4.0)
4. https://dev.tinkerglass.org/
5. https://docs.github.com/en/desktop/managing-commits/managing-tags-in-github-desktop
6. https://github.com/tinkerglass-org/tinkerglass-mods (README, Formular mod-review.yml)
7. https://github.com/topics/tinkerglass-mod (im README von [3] genannt)
