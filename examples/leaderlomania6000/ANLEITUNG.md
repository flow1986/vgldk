# Leaderlomania 6000

## Spielanleitung für Einsteiger

Du brauchst Gigalomania nicht zu kennen. Leaderlomania ist ein davon inspiriertes
Echtzeit-Strategiespiel: Auf einer kleinen Insel leitest du deine Leute,
erforschst Waffen, stellst Truppen auf und besiegst gegnerische Parteien.
Während du überlegst, läuft die Zeit weiter – mit `G` kannst du pausieren.

Das Spiel ist noch in Entwicklung. Die Bildschirmbilder zeigen eine ältere
Version im Z80-Modell, keine Fotos vom GL6000SL. Die Grafiken im
Nachschlagewerk stammen aus dem aktuellen Spiel. Der Nutzer meldete, dass
die vorige Cart am Gerät rund läuft; die jüngsten Änderungen und ein
umfassender Playtest stehen am Gerät noch aus.

## Schnellstart: die erste Insel

1. **Vorbereiten:** Sichere deine Gerätedaten und den OneROM-Inhalt. Lege in
   der internen Textverarbeitung bei Bedarf ein Dokument für eigene Inseln
   an. Fehlt ein erkanntes Dokument, legt das Spiel beim Speichern eines an
   und kann dabei vorhandene Daten überschreiben. Schalte das Gerät aus, stecke die
   Cart im 27C512-Modus und schalte es ein. Cart nur bei ausgeschaltetem Gerät
   stecken oder ziehen.
2. **Kampagne wählen:** Im Hauptmenü mit `W`/`S` wählen, mit `ENTER`
   bestätigen. Die Schwierigkeit steht zunächst auf **LEICHT**. Bei einem
   vorhandenen Spielstand kannst du **WEITER** oder **NEU** wählen.
3. **Insel und Leute:** Die erste Insel hat einen Gegner. Lass zum Einstieg
   die vorgeschlagenen 33 Leute stehen und bestätige mit `ENTER`. Nicht
   eingesetzte Leute bleiben für die anderen Inseln im Vorrat.
4. **Startfeld:** Die Reihenfolge wird ausgelost. Wähle mit `W`/`A`/`S`/`D`
   oder Pfeiltasten ein freies Landfeld und drücke `ENTER`, dann noch einmal
   `ENTER` zum Start. Ein Waldfeld ist für die erste Epoche ein guter Anfang.
5. **Forschen:** Drücke `F`. Mit `A`/`D` wählst du einen verfügbaren
   Bauplan und mit `H` Rezept A oder B; `!` bedeutet nicht verfügbar.
   Drücke mehrmals `W`, um freie Leute der Forschung zuzuweisen.
   Falls noch kein Plan gesetzt ist, wird der angezeigte dabei automatisch
   gewählt. Warte, bis der Entwurf fertig ist.
6. **Truppen aufstellen:** Drücke `T`. Wähle mit `A`/`D` die erforschte
   Waffe und schicke mit `W` einige Leute aufs Feld. Frühe Waffen werden
   beim Ausrüsten aus verfügbaren Rohstoffen bezahlt.
7. **Angreifen:** Drücke `Z`. Bewege den Cursor mit den Pfeiltasten auf ein
   benachbartes Landfeld und drücke dort **zweimal `ENTER`**. Alle eigenen
   Truppen des Ausgangsfelds ziehen dorthin; auf freien Feldern bauen sie
   eine Burg. Führe sie ebenso weiter zum Gegner.
8. **Gewinnen:** Besiege alle gegnerischen Burgen und Truppen. Drücke danach
   `ENTER` und warte auf **GESPEICHERT**. Bei einem Speicherfehler kannst du
   spielen, aber der Fortschritt ist nicht gesichert.

> **Tipp:** Mit `G` mehrmals das Tempo durchschalten; `0` bedeutet Pause.
> `ESC` bringt dich aus einem Spielmenü zurück zur Übersicht.

## Das Hauptmenü

![Hauptmenü der Testcart](screenshots/hauptmenue.png)

*Das Hauptmenü. Die Versionsnummer enthält Datum und Uhrzeit der BIN.*

| Punkt | Bedeutung |
|---|---|
| **Kampagne** | Spiele nacheinander Inseln in acht Epochen. |
| **Editor** | Spiele eine Insel aus dem Dokument der internen Textverarbeitung. |
| **Schwierigkeit** | Mit `A`/`D` oder `ENTER` zwischen leicht, mittel und schwer wechseln. |
| **Netzwerk** | Noch nicht implementiert. |

Im Menü bestätigen `ENTER` oder die Leertaste; `ESC` geht zurück. Die
Schwierigkeit gilt auch für Editorinseln. Sie wird im geöffneten
Editor-Dokument gespeichert und beim nächsten Start geladen. Ohne Dokument
kann die Einstellung nicht dauerhaft gespeichert werden.

## Kampagne und Startfeld

![Inselwahl in der Kampagne](screenshots/inselwahl.png)

*Die Inselwahl zeigt Karte, Startepoche, Leute und Vorrat.*

Jede Epoche hat drei Inseln mit einem, zwei oder drei Gegnern. Du bestimmst
die Reihenfolge: `A`/`D` wechselt die Insel, `W`/`S` verändert die
eingesetzte Personenzahl einzeln. Mit `SHIFT`+`W`/`S` stellst du sie in
Zehnerschritten ein; gehaltene Tasten wiederholen die Eingabe. Die Vorschau
zeigt vier mal vier Geländefelder:
`W` Wasser, `F` Wald, `E` Ebene, `G` Berg, `D` Wüste, `S` Sumpf.

Du beginnst mit 100 Leuten im Kampagnenvorrat. Nach den drei gewonnenen Inseln
kommt der Rest mit in die nächste Epoche und 100 Leute kommen dazu. Für jede
noch offene Insel müssen mindestens zehn Leute übrig bleiben. Nur bei einem
Sieg werden die eingesetzten Leute vom Vorrat abgezogen; Überlebende aus der
Partie kehren nicht in den Kampagnenvorrat zurück. Nach einer Niederlage
versuchst du die Insel mit unverändertem Vorrat erneut.

![Auswahl des Startfeldes](screenshots/startfeld.png)

*Die Reihenfolge rechts wird ausgelost; wähle ein freies Landfeld.*

Jede Partei beginnt mit einer Burg auf einem Landfeld. Wer vor dir an der
Reihe ist, hat bereits gesetzt; die übrigen Gegner setzen danach automatisch.
Die Geländewahl beeinflusst, welche Rohstoffe du später abbauen kannst.
Wasser ist kein Start- oder Bewegungsziel.

## Den Spielbildschirm lesen

![Spielübersicht mit Karte und Burg](screenshots/uebersicht.png)

*Links Karte und Personenzahlen, in der Mitte das ausgewählte Feld, rechts die Menüs.*

* Die **4×4-Karte links oben** zeigt die Insel. Bewege den Cursor mit den
  Pfeiltasten auf ein Feld und wähle es mit `ENTER` aus.
* **FREI** sind Personen in deiner Burg ohne Auftrag. **BAU**, **FOR**,
  **ROH** und **FA** zeigen zugewiesene Bauleute, Forscher, Rohstoffarbeiter
  und Fabrikarbeiter. **TR** zeigt deine Truppen auf dem ausgewählten Feld.
* In der Mitte siehst du die Gebäude des ausgewählten Feldes und ihren
  Zustand. Links davon stehen deine Truppen, rechts andere Parteien.
* Die Buchstaben rechts öffnen die jeweiligen Menüs direkt; alternativ
  kannst du sie mit dem Cursor anklicken.
* `(G)` zeigt das Spieltempo, `(C)` die Cursorgeschwindigkeit. `G` schaltet
  durch Pause und drei Tempostufen, `C` durch drei Cursorgeschwindigkeiten.
  Die Spielgeschwindigkeit beeinflusst die Cursor-Einstellung nicht.
* Gebäude ändern ihr Aussehen mit der Epoche ihres Feldes.

Jede Burg hat eigene Leute, Gebäude, Vorräte, Pläne und eine eigene Epoche.
Achte darauf, welches Feld gerade ausgewählt ist. Auf fremdem oder freiem
Land kannst du keine Aufträge für eine eigene Burg vergeben.

## Leute, Rohstoffe und Gebäude

Freie Leute vermehren sich mit der Zeit. Mindestens **eine Person muss immer
frei** bleiben. Deshalb kannst du die letzte freie Person weder einer Arbeit
oder Verteidigung zuweisen noch als Einheit aufstellen. Du verteilst die
übrigen auf Aufgaben:
Mehr Personen beschleunigen den jeweiligen Auftrag. Sind Bau oder Forschung
abgeschlossen, werden die zugewiesenen Personen wieder frei.

Mit `R` öffnest du die Rohstoffübersicht. `W`/`S` wählt dort den Rohstoff,
`D` weist eine Person zu und `A` nimmt eine zurück. Holz, Stein und Knochen
werden auf passenden Feldern automatisch gesammelt; für andere Rohstoffe brauchst
du Arbeiter. Die Vorkommen sind begrenzt. Ist eines leer, werden die dort
arbeitenden Leute frei. Bei mehr als acht angezeigten Rohstoffen blättert
die Liste mit der Auswahl auf eine zweite Seite.

Mit `B` öffnest du **Bau**. Wähle mit `A`/`D` ein verfügbares Gebäude,
weise mit `W` Leute zu und nimm sie mit `S` zurück. Das erste `W` setzt den
angezeigten Plan automatisch; mit `P` kannst du einen Plan ein- oder
ausschalten. Nicht verfügbare Gebäude werden nicht angeboten:

| Gebäude | Verfügbar ab | Zweck |
|---|---:|---|
| Burg | Spielbeginn | Beherbergt Leute und Vorräte. Auf freien Feldern bauen Truppen eine neue Burg. |
| Mine | Epoche 4 | Erschließt tief liegende Rohstoffe. |
| Fabrik | Epoche 5 | Fertigt Ausrüstung späterer Epochen. |
| Labor | Epoche 6 | Wird für Forschung ab Epoche 7 benötigt. |

In Epoche 1 ist es daher normal, dass du noch keine Mine bauen kannst.
Fange mit der Forschung an. Welche Rohstoffe und Pläne sichtbar sind, hängt
vom Gelände, der Epoche und den vorhandenen Gebäuden ab.

## Forschen und Ausrüstung herstellen

![Forschungsmenü mit einem zugewiesenen Forscher](screenshots/forschung.png)

*Im Forschungsmenü wählst du einen Entwurf und weist Leute zu.*

Öffne mit `F` die Forschung. Blättere mit `A`/`D`, weise mit `W` Leute zu
und nimm sie mit `S` zurück. `P` setzt oder entfernt den Plan. Die Anzeige
zeigt Fortschritt, Epoche, Typ (`A` Angriff, `V` Verteidigung, `R` Schild)
und beide Rohstoffrezepte. `H` wählt das Rezept; ein `!` markiert ein
unverfügbares Rezept. Erforsche zum Beispiel
zuerst eine Angriffswaffe, anschließend eine Verteidigung oder einen Schild.
Bereits erforschte Pläne kannst du mit `L` ansehen. Dort vergisst zweimal
`P` den ausgewählten Plan; einen laufenden Fertigungsauftrag für ihn vorher
beenden. Ausrüstung und erreichte Epochen bleiben erhalten.

Bis einschließlich Epoche 4 wird Ausrüstung bei Bedarf direkt aus den
Rohstoffen bezahlt. Ab Epoche 5 musst du sie erst in der **Fabrik** fertigen:
Mit `M` öffnen, mit `A`/`D` den erforschten Gegenstand wählen, mit `P` den
Auftrag einschalten, mit `+`/`-` die Menge einstellen und mit `W` Leute
zuweisen. Fehlen Rohstoffe, pausiert die Fertigung. Baue oder sammle die
benötigten Rohstoffe und starte nötigenfalls einen passenden Auftrag.

Durch Forschung entwickelt sich jedes Burgfeld einzeln weiter. Dafür sind
mindestens drei Pläne der aktuellen Epoche nötig, darunter eine Waffe und
eine Verteidigung oder ein Schild. Ab späteren Epochen muss außerdem das
passende Gebäude vorhanden sein. Auf einer Insel erreichst du höchstens zwei
Epochen über ihrer Startepoche, insgesamt höchstens Epoche 8.

## Truppen, Bewegung und Kampf

![Truppenmenü](screenshots/truppen.png)

*Im Truppenmenü stellst du Leute auf das Feld oder holst sie in die Burg zurück.*

`ANG` zeigt die Stärke je Einheit. Forschung, Fertigung und Baupläne zeigen
`A:` für Angriff, `V:` für Verteidiger und `R:` für den Reparaturwert eines
Schildes; im Verteidigungsmenü steht die Stärke des gewählten Verteidigers.
`L` markiert Luftabwehr. Gatling und Kampfpanzer treffen beide Flugzeuge,
Verteidiger aus Epoche 6 nur den Doppeldecker und ab Epoche 7 auch den Jet.
Gegen eine Atomrakete hilft nur ABWEHR. Bei der Rakete steht `---`, da sie
keine normale Angriffsstärke hat.

Mit `T` öffnest du **Truppen**. `A`/`D` wählt den Typ; `W` stellt eine
Einheit auf, `S` holt eine zurück. `MANN` ist unbewaffnet und kann ebenfalls
ziehen und bauen. Je nach Waffe braucht eine Einheit eine oder mehrere
Personen. Mit `U` holst du alle eigenen Truppen des Feldes in die eigene Burg
zurück: Die Leute werden frei, Waffen werden eingelagert.

Mit `Z` öffnest du **Ziehen**. Wähle ein Ziel auf der kleinen Karte mit dem
Cursor und drücke auf dem Ziel zweimal `ENTER`. Alle eigenen Truppen auf
dem Ausgangsfeld ziehen gemeinsam; du wählst keine einzelnen Typen aus.
Bodentruppen ziehen auf benachbarte Landfelder, auch diagonal. Nach dem Zug
ist das Ziel aktiv, sodass du deine Truppen auf gleiche Weise weiterführen
kannst. `ESC` beendet das Ziehen-Menü.

Auf einem freien Feld bauen ankommende eigene Truppen automatisch eine Burg
und gehen hinein; Waffen bleiben dort für spätere Ausrüstung im Lager.
Auf einem feindlichen Feld beginnt der Kampf automatisch. Besiege Gegner und
ihre Verteidigung, um Gebäude anzugreifen. Flugzeuge können weiter fliegen;
die Atomrakete wird gesondert abgefeuert und erreicht jedes Landfeld.

Mit `V` besetzt du Verteidigungsplätze: Typ mit `A`/`D` wählen, mit `H`
den Platz, mit `W` setzen oder mit `S` zurückholen. Mit `E` reparierst du
beschädigte Gebäude, sofern ein passender Schild verfügbar ist. `R:` im
Reparaturmenü zeigt die möglichen Reparaturwerte der drei Schild-Epochen;
verwendet wird der stärkste verfügbare Schild, höchstens bis zum maximalen
Gebäudezustand. `N` schaltet
in der Übersicht die Anzeige der Truppennamen um.

## Bündnisse

Mit `X` öffnest du die Bündnisübersicht. Wähle mit `W`/`S` eine Partei und
frage mit `D` ein Bündnis an; mit `A` verlässt du dein eigenes Bündnis.
Verbündete greifen sich nicht an, aber gewinnen kann nur eine Partei.
Eine Anfrage wird nicht immer angenommen. Wenn dich ein Gegner fragt,
antworte mit `J` oder `N`. Nach einer Anfrage musst du etwas warten, bevor
du dieselbe Partei erneut fragen kannst.

## Speichern und eigene Inseln

Die Kampagne speichert **nach einem Sieg**, nachdem du `ENTER` gedrückt hast.
Der Spielstand wird hinter dem Text des internen Dokuments abgelegt und dort
bei späteren Siegen ersetzt. **Notiere oder sichere vorhandene Inseltexte und
wichtige Daten vorher.** Wird kein Editor-Dokument erkannt, legt das Spiel
beim Speichern ein neues an und kann dabei vorhandene Daten überschreiben.
Bei Platzmangel oder einem Fehler meldet das Spiel, dass nicht gespeichert
wurde. Ein laufendes Inselgefecht
wird nicht gespeichert. `NEU` überschreibt einen vorhandenen Spielstand erst
beim ersten Sieg. Aus einer laufenden Partie gibt es noch keinen Menüpunkt
zum Verlassen; `OFF` schaltet das Gerät aus.

Für eine eigene Insel schreibe im internen Textprogramm zum Beispiel:

```text
Insel 1:
EP1
WFGD
WWEF
WEEW
WWFW
50
```

`EP1` ist die Startepoche, die vier Zeilen sind die Karte und `50` die
Startleute pro Partei. Im Editor-Menü wählst du Insel, Personenzahl und
Gegnerzahl und danach dein Startfeld. Das Menü liest den Text nur; ein
grafischer Insel-Editor ist noch nicht vorhanden. Achte auf zusammenhängende
Landwege: Über Wasser getrennte Bereiche können eine Partie unentscheidbar
machen. Die vollständige Beschreibung steht in der
[Projekt-README](README.md#inseln-für-den-editor-schreiben).

## Tastenübersicht

| Taste | Funktion |
|---|---|
| Pfeile, `ENTER` | Cursor bewegen und Feld oder Schaltfläche auswählen |
| `ESC` | Zur Übersicht beziehungsweise im Startmenü zurück |
| `B` / `F` / `R` | Bau / Forschung / Rohstoffe |
| `T` / `Z` | Truppen / Ziehen |
| `V` / `E` | Verteidigung / Reparieren |
| `M` / `L` | Fabrik / erforschte Baupläne |
| `X`, `J` / `N` | Bündnis; Anfrage mit Ja / Nein beantworten |
| `W` / `S`, `A` / `D` | Einträge auswählen oder Leute zuweisen; Beschriftung des jeweiligen Menüs beachten |
| `P`, `+` / `-` | Plan beziehungsweise Auftrag; Fertigungsmenge |
| `G` / `C` | Spieltempo einschließlich Pause / Cursortempo |
| `U` / `H` | Alle Truppen in die Burg zurückholen / Verteidigungsplatz wechseln |
| `OFF` | Gerät ausschalten |

Sprachansagen melden unter anderem, wenn eine Aktion nicht verfügbar ist,
freie Leute oder ein Gebäude fehlen oder kein Platz mehr vorhanden ist.

---

# Nachschlagewerk

Die folgenden Tabellen beschreiben den Stand der Spiel-Cart. Werte und
Balance können sich noch ändern. Die Schreibweisen in Großbuchstaben sind
die Kürzel auf dem Gerät. Auf einer Insel stehen jeweils nur die Start-
epoche und bis zu zwei folgende Epochen zur Verfügung. Forschung und
Vorräte gehören immer zum jeweiligen Burgfeld.

## Epochen und Gebäude

| E | Epoche | Neue Möglichkeiten |
|---|---|---|
| 1 | Steinzeit | Burg, offene Rohstoffe |
| 2 | Bronzezeit | Erz und Kupfer im Tagebau |
| 3 | Antike | Weitere Baupläne |
| 4 | Mittelalter | Mine |
| 5 | Spätmittelalter | Fabrik; Ausrüstung ab Epoche 5 muss gefertigt werden |
| 6 | Industriezeit | Labor |
| 7 | Weltkriege | Doppeldecker; Forschung benötigt Labor |
| 8 | Atomzeit | Düsenjäger und Atomrakete |

| Gebäude | Ab E | Bauzeit | Zustand | Aufgabe |
|---|---:|---:|---:|---|
| Burg | 1 | 80 | 99 | Leute, Lager und Baupläne; auf freiem Land von Truppen gebaut |
| Mine | 4 | 40 | 60 | Macht die vier Mineralvorkommen des Feldes zugänglich |
| Fabrik | 5 | 40 | 60 | Fertigt erforschte Ausrüstung |
| Labor | 6 | 40 | 60 | Voraussetzung für Forschung ab Epoche 7 |

Die Bauzeit zählt Arbeitseinheiten, keine Sekunden. Das Aussehen der Gebäude
folgt der Epoche des Feldes. Neu verfügbare Gebäude müssen tatsächlich gebaut
werden; ihre Grafik in einer Übersicht bedeutet nicht, dass sie schon stehen.
Geht die Burg verloren, verschwinden auch die anderen Gebäude des Feldes.

**Epochenaufstieg:** Erforsche auf dem Feld drei der fünf Pläne seiner
aktuellen Epoche, darunter mindestens eine Angriffswaffe und mindestens eine
Verteidigung oder einen Schild. Zusätzlich muss in Epoche 4 die Mine, in
Epoche 5 die Fabrik und in Epoche 6 beziehungsweise 7 das Labor stehen.
Ein Feld erreicht höchstens die Startepoche der Insel plus zwei, höchstens
aber Epoche 8.

![Gebäudegrafiken aller acht Epochen](screenshots/sprites/gebaeude.svg)

*Die Original-Gebäudegrafiken, vergrößert. Ein Stern markiert Varianten,
deren Gebäude in der jeweiligen Epoche noch nicht baubar ist.*

## Rohstoffe und Vorkommen

Holz, Stein und Knochen werden automatisch gesammelt. Für die anderen
Rohstoffe müssen mit `R` Leute eingeteilt werden. Erz und Kupfer sind ab
Epoche 2 zugänglich, Lehm schon ab Epoche 1. Mineralien benötigen eine
gebaute Mine. Lager und Vorkommen sind verschieden: Das Vorkommen im Boden
ist endlich, die Restmenge wird im Spiel nicht angezeigt. Ist es erschöpft,
werden die dort eingeteilten Leute frei; vorhandener Lagerbestand bleibt.

| Anzeige | Rohstoff | Gewinnung |
|---|---|---|
| HOLZ | Holz | automatisch |
| STEN | Stein | automatisch |
| KNOCH | Knochen | automatisch |
| ERZ | Erz | Tagebau, ab E 2 |
| KUPF | Kupfer | Tagebau, ab E 2 |
| LEHM | Lehm | Tagebau, ab E 1 |
| KOHLE | Kohle | Mine |
| EISN | Eisen | Mine |
| OEL | Öl | Mine |
| URAN | Uran | Mine |
| SALZ | Salz | Mine |
| SCHWF | Schwefel | Mine |
| SILBR | Silber | Mine |
| GOLD | Gold | Mine |
| TITAN | Titan | Mine |
| KRIST | Kristall | Mine |

### Anfangsvorkommen nach Gelände

Die Zahlen geben die anfänglichen Einheiten **pro Feld** an, nicht den
aktuellen Bestand. Jedes Landfeld hat die sechs offenen Rohstoffe sowie
Kohle, Eisen und zwei geländeabhängige Mineralien. Wasser hat keine
Vorkommen und kann nicht besiedelt werden.

| Gelände | HOLZ | STEN | KNOCH | ERZ | KUPF | LEHM |
|---|---:|---:|---:|---:|---:|---:|
| Wald (`F`) | 150 | 60 | 150 | 60 | 60 | 80 |
| Ebene (`E`) | 60 | 60 | 150 | 60 | 80 | 120 |
| Gebirge (`G`) | 60 | 200 | 60 | 120 | 120 | 60 |
| Wüste (`D`) | 60 | 150 | 60 | 60 | 80 | 100 |
| Sumpf (`S`) | 150 | 60 | 60 | 60 | 60 | 150 |

| Gelände | KOHLE | EISN | Weitere Mineralien |
|---|---:|---:|---|
| Wald | 60 | 60 | SALZ 60, SCHWF 60 |
| Ebene | 60 | 60 | SILBR 60, GOLD 60 |
| Gebirge | 80 | 180 | TITAN 60, KRIST 60 |
| Wüste | 60 | 60 | OEL 180, URAN 60 |
| Sumpf | 150 | 60 | SALZ 60, SILBR 60 |

Das sind Richtwerte der Geländeart: Jedes Anfangsvorkommen liegt zufällig
zwischen 80 und 120 Prozent des Tabellenwerts. Bei einem Landfeld wird
zusätzlich mit 20 Prozent Wahrscheinlichkeit das vierte Mineral gegen ein
geländetypisches Alternativmineral ausgetauscht. Rohstoffvorkommen bleiben
damit an das Gelände gebunden, sind aber nicht auf jeder Insel gleich.

Beispiel: Für Öl und Uran brauchst du ein Wüstenfeld **und** eine Mine.
Ein anderes Feld besitzt diese beiden Vorkommen nicht, selbst wenn es eine
Mine hat. Die erste geeignete Burg mit begrenzten Rohstoffen sorgfältig
entwickeln; verbrauchte Vorkommen können den weiteren Aufstieg erschweren.

## Angriffswaffen und Einheiten

`Mann` ist die Zahl der benötigten Leute pro Einheit. Die Stärke gilt pro
Einheit, nicht pro Mann. Rezept A und B sind Alternativen; im
Forschungsmenü mit `H` wählen. Die angegebenen Kosten gelten **je Stück**.
Bis E 4 wird Ausrüstung bei Bedarf direkt bezahlt, ab E 5 vorher in der
Fabrik gefertigt. `L` bedeutet: Diese Einheit kann Flugzeuge angreifen;
das macht eine Bodeneinheit nicht selbst flugfähig.

![Die Truppengrafiken des Spiels](screenshots/sprites/truppen.svg)

*MANN und eine eigene Grafik für jede der 24 Waffen; die Waffen belegen die
Grafikplätze lückenlos in ihrer Reihenfolge.*

![Waffennamen und ihre Grafikplätze nach Startepoche](screenshots/sprites/waffen-zuordnung.svg)

*Slot 1 gehört zur ersten Waffe, Slot 24 zur letzten. Jede Waffe behält ihre
eigene Grafik, auch wenn sie in einer anderen Startepoche verfügbar wird.*

| E | Anzeige (Einheit) | Stärke | Mann | Rezept A | Rezept B |
|---|---|---:|---:|---|---|
| 1 | STEIN | 2 | 1 | 1 STEN + 1 KNOCH | 1 KNOCH + 1 LEHM |
| 1 | KEULE | 2 | 1 | 1 HOLZ | 1 KNOCH + 1 LEHM |
| 1 | SCHLEUDR (Schleuder) | 3 | 1 | 1 KNOCH + 1 STEN | 1 HOLZ + 1 KNOCH |
| 2 | SCHWERT | 4 | 1 | 2 ERZ | 1 ERZ + 1 KNOCH |
| 2 | AXT | 4 | 1 | 1 HOLZ + 1 KUPF | 1 HOLZ + 1 ERZ |
| 2 | STRWAGEN (Streitwagen) | 6 | 2 | 2 HOLZ + 1 ERZ | 2 HOLZ + 2 KNOCH |
| 3 | PIKE | 6 | 1 | 1 HOLZ + 1 ERZ | 2 HOLZ + 1 STEN |
| 3 | REITER | 7 | 1 | 1 ERZ + 2 KNOCH | 2 HOLZ + 2 KNOCH |
| 3 | KATAPULT | 10 | 2 | 3 HOLZ + 1 ERZ | 2 HOLZ + 2 STEN + 1 KNOCH |
| 4 | LANGBOG (Langbogen) | 9 | 1 | 2 HOLZ + 1 KNOCH | 1 HOLZ + 1 EISN |
| 4 | RITTER | 12 | 1 | 2 EISN + 1 KOHLE + 1 SALZ | 3 ERZ + 1 KNOCH |
| 4 | RAMMBOCK | 14 | 2 | 3 HOLZ + 1 EISN | 3 HOLZ + 2 STEN |
| 5 | TRIBOCK | 20 | 2 | 3 HOLZ + 1 EISN | 3 HOLZ + 2 STEN + 1 ERZ |
| 5 | MUSKETE | 16 | 1 | 1 EISN + 1 KOHLE + 1 SCHWF | 1 ERZ + 1 KOHLE + 1 HOLZ |
| 5 | KUERASS (Kürassier) | 18 | 1 | 2 EISN + 1 SILBR | 2 EISN + 1 ERZ |
| 6 | KANONE | 40 | 3 | 3 EISN + 1 GOLD | 3 ERZ + 2 KOHLE |
| 6 | DRAGONER | 25 | 1 | 1 EISN + 1 TITAN + 1 KNOCH | 1 ERZ + 2 KOHLE |
| 6 | GATLING (L) | 34 | 2 | 2 EISN + 2 KOHLE | 2 ERZ + 1 EISN + 1 KOHLE |
| 7 | DOPPELD (Doppeldecker, L) | 55 | 2 | 2 HOLZ + 1 EISN + 2 OEL | 2 ERZ + 2 OEL |
| 7 | HAUBITZE | 80 | 3 | 4 EISN + 2 KOHLE + 1 KRIST | 3 EISN + 2 ERZ + 2 KOHLE |
| 7 | PANZER | 70 | 3 | 4 EISN + 2 OEL | 4 EISN + 3 KOHLE |
| 8 | DUESENJ (Düsenjäger, L) | 120 | 1 | 2 EISN + 3 OEL | 2 ERZ + 2 EISN + 2 KOHLE |
| 8 | KPANZER (Kampfpanzer, L) | 130 | 3 | 4 EISN + 3 OEL | 4 EISN + 3 KOHLE |
| 8 | ATOM (Atomrakete) | – | 1 | 3 URAN + 3 EISN | 3 URAN + 2 ERZ + 2 KOHLE |

Unbewaffnete `MANN` brauchen keine Waffe, können ziehen und auf freiem
Land eine Burg bauen. Doppeldecker und Düsenjäger können jedes Landfeld
erreichen. Bei einem nicht benachbarten Ziel fliegen nur Flugzeuge, während
Bodentruppen zurückbleiben. Eine Atomrakete fliegt einzeln zu einem
beliebigen Landfeld und wird verbraucht; sie hat keine normale Stärke.

## Verteidigungen und Schilde

Verteidiger werden mit `V` auf Burgplätze gesetzt; Schilde werden mit `E`
für Reparaturen verbraucht. Im Reparaturmenü zeigen drei Werte die möglichen
Schild-Epochen der Insel. Das Spiel nutzt automatisch den stärksten
verfügbaren Schild und repariert höchstens bis zum maximalen Gebäudezustand.

| E | Verteidiger | Stärke | Rezept A | Rezept B |
|---|---|---:|---|---|
| 1 | STOCK | 3 | 1 HOLZ + 1 KNOCH | 1 KNOCH + 1 LEHM |
| 2 | SPEER | 6 | 1 HOLZ + 1 ERZ | 1 HOLZ + 1 STEN |
| 3 | BOGEN | 10 | 2 HOLZ + 1 KNOCH | 1 HOLZ + 1 ERZ |
| 4 | OELKESSL (Ölkessel) | 16 | 2 EISN + 1 HOLZ | 2 ERZ + 2 HOLZ |
| 5 | ARMBRUST | 25 | 1 HOLZ + 1 EISN | 2 HOLZ + 1 ERZ |
| 6 | GEWEHR (L) | 40 | 1 EISN + 1 KOHLE | 1 ERZ + 2 KOHLE |
| 7 | MG (L) | 70 | 2 EISN + 1 KOHLE | 3 ERZ + 2 KOHLE |
| 8 | ABWEHR (L) | 120 | 2 EISN + 2 OEL | 2 EISN + 2 KOHLE |

| Luftangriff | Wirksame Verteidiger |
|---|---|
| Doppeldecker | GEWEHR, MG, ABWEHR |
| Düsenjäger | MG, ABWEHR |
| Atomrakete | nur ABWEHR; wird dabei verbraucht |

Gatling und Kampfpanzer bekämpfen beide Flugzeugtypen, aber keine
Atomrakete. Auch die Flugzeuge selbst können andere Flugzeuge angreifen.

| E | Schild | Reparatur | Rezept A | Rezept B |
|---|---|---:|---|---|
| 1 | SCHILD1 | 10 | 2 HOLZ | 2 KNOCH |
| 2 | SCHILD2 | 15 | 2 HOLZ + 1 ERZ | 2 HOLZ + 1 STEN |
| 3 | SCHILD3 | 20 | 2 STEN + 1 ERZ | 3 STEN |
| 4 | SCHILD4 | 25 | 2 STEN + 1 EISN | 3 STEN + 1 ERZ |
| 5 | SCHILD5 | 30 | 2 EISN | 2 ERZ + 1 STEN |
| 6 | SCHILD6 | 40 | 2 EISN + 1 KOHLE | 3 STEN + 2 KOHLE |
| 7 | SCHILD7 | 50 | 3 EISN | 3 ERZ + 1 OEL |
| 8 | SCHILD8 | 60 | 2 EISN + 1 URAN | 3 EISN + 1 ERZ |

Weitere Details und Einschränkungen stehen in der [Projekt-README](README.md)
und den [Spielregeln](REGELN.md). Balance, Sprache, Speichern und Bedienung
können sich während der Entwicklung noch ändern.
