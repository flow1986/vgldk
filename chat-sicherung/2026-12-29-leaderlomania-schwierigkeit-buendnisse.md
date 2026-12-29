# Leaderlomania: Schwierigkeitsgrade und Bündnisse

Ergänzung zu den früheren Sicherungen. Teile des Gesprächs wurden in der
Sitzung zusammengefasst; frühere Antworten sind hier nicht wortgetreu
enthalten.

## Nutzer (wortgetreu)

> Funktioniert soweit, aber ist recht schwer, hatte bisher nie eine chance.
>
> Vielleicht können wir noch 3 Schwierigkeitsgrade einbauen?
>
> Ich weiß nicht wie die ki aktuell programmiert ist, aber vielleicht lässt
> sich ja so ein system implementieren: bei Entscheidungen wir eine
> Zufallszahl zwischen 1 und 3 generiert. Auf stufe 1 ist nur die 1 (also 33%
> der Entscheidungen die optimale Entscheidung), auf stufe 2 dann 2/3(66%)
> und stufe 3 dann 3/3(100%)
>
> Oder hast du ne bessere idee? Ist nur ein Vorschlag von mir weil ich nicht
> weiß wie die KI gerade programmiert ist... Entscheide selber wie das am
> besten umzusetzen ist
>
> Die nächste cart machen wir startepoche 1 und 3 ki gegner. Und versuchen das
> Bündnis system einzubauen. Ich weis noch nicht genau nach welchen Kriterien
> ein Bündnis an oder abgelehnt werden soll? Reiner Zufall oder nach nem
> bestimmten system? Kannst du da aus dem gigalomania Quellcode was raus lesen?
> Entscheide hier auch selber was am besten ist.
>
> Schwierigkeitsgrad auf leicht.
> Schwierigkeitsgrad soll später Global im Hauptmenü vor dem Spiel das wir
> später auch noch bauen müssen eingestellt werden, dann gilt der für kampagne
> und Gefechte auf eigenen editor karten. Während einem Kampagnen Durchlauf
> muss der Schwierigkeitsgrad nicht umgestellt werden können.
>
> Cursor ist aktuell auch wieder sehr langsam, aber zur not vertretbar wenn es
> zuviel Aufwand ist und Gefahr besteht das andere dinge kaputt gehen wenn wir
> den schneller machen. Pushe dann alle Änderungen

## Umgesetzt

* Schwierigkeit: Zufallsidee des Nutzers (1/3, 2/3, 3/3 gute Entscheidungen),
  dazu je Stufe andere Arbeiterzahl und Angriffszeiten. Testcart: leicht.
* Startepoche 1, drei Computergegner, Bündnisse nach Kräfteverhältnis mit
  Zufall (Gigalomania entscheidet überwiegend zufällig).
* Ursache für die Härte mit behoben: Bei gleicher Entfernung hätten alle
  Gegner das Feld mit der kleinsten Nummer (Spielerburg) angegriffen.
* Cursorwiederholung deutlich schneller.
* Regeln in `examples/leaderlomania6000/REGELN.md`, Cart-Beschreibung in der
  README daneben.

## Stand

* Cart: `examples/leaderlomania6000/out/leaderlomania-play-20261229-211204-354861Z.bin`
* Regeltest und Z80-Modelltests bestanden; am Gerät noch nicht geprüft.
* Offen: Rückmeldung zum Spielgefühl; danach Hauptmenü (mit
  Schwierigkeitsgrad), Editor, Kampagne, Netzwerk, Speichern.
