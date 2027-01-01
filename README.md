# Sandfall für FreeGEOS

**Version 1.0.3 (30. Dezember 2026):** Ursache der Schraffur im Info-Fenster behoben: Der GString des Info-Logos fehlte die Endemarke `GSEndString()` (die Programmsymbole hatten sie schon). Nur diese eine Zeile im Logo plus Versionsnummer geändert, sonst unverändert. Die Zeile „Programmiert mit Hilfe von KI (Muse, ChatGPT und Claude)“ steht weiterhin im Info-Fenster. Von Johannes am 30. Dezember 2026 bestätigt („sandfall geht alles“) und hochgeladen.

> **Version 1.0.2** (28. Dezember 2026): Info-Fenster um die Zeile „Programmiert mit Hilfe von KI (Muse, ChatGPT und Claude)“ ergänzt; sonst unverändert. Lokal, nichts hochgeladen.

Sand-Block-Spiel nach dem Vorbild der Sand-Block-Spiele am iPhone – die
FreeGEOS-Fassung von [Sandfall 1.0 für GeoWorks 1](https://github.com/JMGeithain/geoworks-1-sandfall),
mit denselben Regeln. Formen aus einfarbigem Sand fallen auf bunte
Sandberge. Reicht eine Farbe ohne Unterbrechung von Wand zu Wand,
verschwindet sie. Bleibt Sand über der roten Linie liegen, ist das Spiel
vorbei.

![Sandfall maximiert in FreeGEOS, 800 × 600, 64K Farben](bilder/freegeos.png)

*Bildschirmfotos aus FreeGEOS (Ensemble, Build 1728) in DOSBox.*

## Installation

`fertig/sandfall.geo` (oder `sandfallec.geo`, die Fehlerprüf-Version) in
den Ordner `WORLD` der FreeGEOS-Installation kopieren, FreeGEOS starten und
„Sandfall“ öffnen.

## Spielregeln

* Rechts liegen drei Formen aus Sand, jede in einer Farbe. Man lässt sie
  nacheinander auf das Spielfeld fallen; nach drei Würfen gibt es drei neue.
* Jedes Sandkorn fällt gerade nach unten; ist darunter besetzt, rutscht es
  schräg nach unten links oder rechts, wenn dort frei ist. So entstehen
  Sandberge.
* Reicht eine Farbe ohne Unterbrechung von der linken bis zur rechten Wand,
  verschwindet der ganze zusammenhängende Sand dieser Farbe. Die Körner
  müssen sich berühren, auch schräg über Eck. Die Körner blinken dreimal
  weiß, dann rutscht der Sand darüber nach und kann eine **Kette** auslösen.
* Bleibt nach einem Wurf Sand über der roten Linie liegen, ist das Spiel
  vorbei.

Punkte: 6 je Block einer Form, 1 je verschwundenem Korn mal der Runde der
Kette. Ab 10 000 Punkten (Stufe 2) kommt Orange als fünfte Farbe hinzu, ab
30 000 Lila als sechste. Der Rekord wird in der GEOS.INI gemerkt
(`[Sandfall] Rekord`).

## Bedienung

| Eingabe | Wirkung |
|---|---|
| Klick auf eine Form rechts / **1 2 3** | Form wählen (erscheint über dem Feld) |
| Ziehen mit gedrückter Maustaste, loslassen | Form folgt der Maus und fällt beim Loslassen |
| Klick ins Feld, ziehen, loslassen | dasselbe mit der gewählten Form |
| Loslassen über der Ablage rechts | abbrechen, die Form bleibt gewählt |
| Pfeil links / rechts | Form verschieben |
| Leertaste, Eingabe, Pfeil runter | fallen lassen |
| Pfeil hoch | nächste Form |
| **N**, F2 | neues Spiel |
| F11 | Vollbild ein/aus |
| F1 | Hilfe |

## Menüs

* **Spiel** – Neues Spiel, Info über Sandfall, Beende Sandfall (F3).
  Das Spiel-Menü ist zugleich das Datei-Menü, wie bei BlockOut.
* **Optionen** – Vollbild ein/aus, Ton an, 16 Farben / Echtfarben (RGB).
  Bei 16-Farben-Treibern wird automatisch „16 Farben“ gewählt; in
  Echtfarben haben die Körner feine dunkle Sprenkel.

Ton, Farbwahl und Vollbild werden in der GEOS.INI gemerkt.

![16 Farben](bilder/16farben.png)

## Bildschirmfüllend

Das Fenster lässt sich frei vergrößern und maximieren (F11). Korngröße,
Feld und Ablage richten sich nach der Fenstergröße: bei 640 × 480 sind die
Körner 4 Punkte groß, bei 800 × 600 5 bis 6, auf größeren Bildschirmen
entsprechend mehr. Beim ersten Start nimmt das Fenster drei Viertel des
Bildschirms ein.

![Spiel vorbei](bilder/spielende.png)

## Aufbau

| Datei | Inhalt |
|---|---|
| `Sandfall/sandfall.goc` | Oberfläche, Aufteilung, Zeichnen, Ablauf eines Wurfs (Timer), Klänge |
| `Sandfall/slogic.h` | Spiellogik in reinem C (Formen, Sandregel, Abräumen, Punkte) |
| `Sandfall/sicon.goh` | Programmsymbol – erzeugt mit `tools/make_icon.py` |
| `Sandfall/slogo.goh` | Logo im Info-Fenster |
| `test/test.c` | Prüfstand für die Spiellogik (gcc) |
| `hilfe/sandfall.txt` | Text der Hilfe, mit `tools/hilfe.py` zur Hilfedatei gebaut |

Das Feld hat 60 × 80 Sandkörner, eine Form besteht aus Blöcken von 6 × 6
Körnern, die rote Linie liegt unter Zeile 20 – alles wie in der
GeoWorks-1-Fassung. Gezeichnet werden je Bild nur die Körner, die sich
geändert haben, gleichfarbige Nachbarn einer Zeile als ein Rechteck.

Der Prüfstand lässt den Sand auf 200 zufälligen Feldern fallen (keine
Körner verloren, Sand liegt stabil), vergleicht das Abräumen mit einer
einfachen Vergleichsrechnung und spielt 300 ganze Spiele bis zum Ende:

```
make -C test
```

### Bauen

Wie GeoSand, BlockOut und Klavier mit dem FreeGEOS-SDK und Open Watcom –
siehe `.github/workflows/bauen.yml`. Alle Texte und die Farbtabelle liegen
in der Ressource `StringsUI` – im ResEdit übersetzbar.

Kennung `SFAL`, Hersteller-ID 16506.

---
2026 © by Möllerjaner – Johannes Möller, Syhra · Apache-2.0

## Echte GeoWrite-Hilfe (25. Dezember 2026)

Aus `hilfe/sandfall.txt` wurde die compilierte Hilfedatei `fertig/SANDFH.000` („Sandfall Hilfe“) erzeugt (mit `tools/hilfe.py`; Inhaltsverzeichnis mit blauen Pfeilen). Sie gehört nach `USERDATA\HELP`; F1 bzw. das Fragezeichen öffnet sie. Nur eine Sprachfassung mit demselben Langnamen darf dort liegen. Version 1.0.1 (25. Dezember 2026): F1 löst die Hilfe nicht mehr selbst per `HelpSendHelpNotification()` aus – diese Routine alloziert zuerst ihren Block (bewegliche Ressourcen können dabei wandern) und kopiert die Text-Literale erst danach über die alten Zeiger, was bei GeoWeihnacht 1.3 mit KR-09 abstürzte, sobald die Hilfedatei installiert war. F1 geht jetzt wie eine unbekannte Taste per `MSG_META_FUP_KBD_CHAR` an die Oberfläche, die die Hilfe über `ATTR_GEN_HELP_FILE` (Programmobjekt) und `ATTR_GEN_HELP_CONTEXT "TOC"` (Hauptfenster) öffnet – derselbe Weg wie der Fragezeichen-Knopf, kein Doppel-Öffnen. Nur lokal gebaut und in Basebox geprüft, noch nicht hochgeladen; Johannes' Retest steht aus.
