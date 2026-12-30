# Leaderlomania: Balance der Kampagne und Hauptmenü (30.12.2026)

Ältere Teile des Verlaufs stehen in den früheren Sicherungen. Antworten sind
hier zusammengefasst, nicht wörtlich.

## Nachricht des Nutzers (wörtlich)

> läuft gut!
> kannst du jetzt noch ein paar playtest runden machen um das balancing vor
> allem in späteren runden zu opimieren?
>
> und am startbildschirm menu noch außen rum die 4 gebäude und unten einen text
> mit danksagung an hotkeymuc, jeder der sonst an vgldk beteiligt ist rein packen
> außerdem die versionsnummer (timestamp) der bin

„läuft gut“ bezieht sich auf die Cart mit dem neuen Speicheraufbau
(`leaderlomania-play-20261229-233612-065687Z.bin`), damit am Gerät bestätigt.

## Ergebnis

* Simulation `tests/sim_campaign.c` (`make play-balance`): ein Computer spielt
  anstelle des Spielers alle 24 Inseln. Wichtig für faire Werte: Der
  Ersatzspieler entscheidet direkt nach dem Rohstoffabbau wie der erste
  Computer, sonst ist er deutlich benachteiligt.
* Ursache der schweren Inseln: Die Leute wachsen schnell (10 % je 20 Schritte),
  also zählt vor allem die Zahl der Computerparteien, kaum ihr Startbestand.
* Änderung: In der Kampagne wachsen die Computer bei zwei Gegnern alle 35, bei
  drei alle 50 Schritte. Grundzahl der KI je Insel jetzt 20 + Epoche (vorher
  15 + 5 × Epoche) plus halber Überschuss des Spielers.
* Offen: Gegen schwer bleiben einzelne Inseln in Epoche 7/8 sehr hart. In
  Epoche 8 mit einem Gegner gewinnt der mittlere Ersatzspieler gegen leicht nur
  rund ein Drittel; Ursache nicht geklärt (Vermutung „zufällige Forschung der
  Rakete“ wurde getestet und widerlegt).
* Hauptmenü: vier Gebäude außen, Dank an hotkeymuc (Bernhard Slawik) und kresp0
  (Santiago Crespo), Stimme Thorsten, Version = Zeitstempel der BIN (wird vom
  Build-Skript in einen Platzhalter geschrieben).

## Stand

Neue Cart: `leaderlomania-play-20261229-235827-382201Z.bin`, SHA-256
`376436a722c415db8f58c0b297dbfe25bf32c2148fccd81cb7067c048099c996`.
22 Cart-Tests und der Regeltest bestanden. Noch nicht am Gerät getestet.
