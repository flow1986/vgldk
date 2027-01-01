# Leaderlomania 6000

## Spielanleitung für Einsteiger

Du brauchst Gigalomania nicht zu kennen. Leaderlomania ist ein davon inspiriertes
Echtzeit-Strategiespiel: Auf einer kleinen Insel leitest du deine Leute,
erforschst Waffen, stellst Truppen auf und besiegst gegnerische Parteien.
Während du überlegst, läuft die Zeit weiter – mit `G` kannst du pausieren.

Das Spiel ist noch in Entwicklung. Die Bilder zeigen eine ältere
Version im Z80-Modell, keine Fotos vom GL6000SL. Der Nutzer meldete, dass die
vorige Cart am Gerät rund läuft; die jüngsten Änderungen und ein umfassender
Playtest stehen am Gerät noch aus.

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
Schwierigkeit gilt auch für Editorinseln und wird nicht gespeichert.

## Kampagne und Startfeld

![Inselwahl in der Kampagne](screenshots/inselwahl.png)

*Die Inselwahl zeigt Karte, Startepoche, Leute und Vorrat.*

Jede Epoche hat drei Inseln mit einem, zwei oder drei Gegnern. Du bestimmst
die Reihenfolge: `A`/`D` wechselt die Insel, `W`/`S` verändert die
eingesetzte Personenzahl. Die Vorschau zeigt vier mal vier Geländefelder:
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

Freie Leute vermehren sich mit der Zeit. Du verteilst sie auf Aufgaben:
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

Weitere Details und Einschränkungen stehen in der [Projekt-README](README.md)
und den [Spielregeln](REGELN.md). Balance, Sprache, Speichern und Bedienung
können sich während der Entwicklung noch ändern.
