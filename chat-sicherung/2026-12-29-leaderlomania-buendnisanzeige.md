# Leaderlomania: Anzeige der Bündnisse

Ergänzung zur Sicherung `2026-12-29-leaderlomania-schwierigkeit-buendnisse.md`.

## Nutzer (wortgetreu)

> das sieht sehr gut aus! können wir im menu hinter bund noch ne zahl
> schreiben: 0: kein bündnis, 1: 1 bündnis, 2: 2bündnisse
> kann es auch passieren, dass sich 2 kis verbünden? das müsste auch im
> bündnismenu angezeigt werden.

## Umgesetzt

* Zahl hinter „(X)BUND“: alle Bündnisse auf der Insel (Dreierbündnis = 1).
* Computergegner können sich untereinander verbünden; in einer Simulation
  kam das in 60 von 100 Partien vor. Der Bündnisbildschirm zeigt die Partner
  jeder Partei hinter „MIT“.
* SDCC hatte dabei eine verschachtelte Schleife weggelassen; die Schleife
  steht jetzt in einer eigenen Funktion. Ein einmaliger Vergleich von fünf
  Partien zwischen PC-Build und Z80-Build ergab identische Spielzustände.

## Stand

* Cart: `examples/leaderlomania6000/out/leaderlomania-play-20261229-212524-490398Z.bin`
* Regeltest und Z80-Modelltests bestanden; am Gerät noch nicht geprüft.
