# Leaderlomania: Wartezeit bei Bündnisanfragen

Ergänzung zur Sicherung `2026-12-29-leaderlomania-buendnistasten.md`.

## Nutzer (wortgetreu)

> bei x bündnis sagen die gegner manchmal direkt nein, manchmal steht bitte
> warten und sie sagen nichts, gehen aber dann kein bündnis ein. ist das so
> gewollt?

Antwort: Ja, aber missverständlich. „BITTE WARTEN“ hieß, dass die Anfrage wegen
der Sperrzeit nicht abgeschickt wurde. Vorschlag: Countdown und Sperre je
Gegner.

> ich sehe deinen vorschlag nicht

Vorschlag wurde wiederholt.

> ja bitte einbauen

## Umgesetzt

* Statt „BITTE WARTEN“ steht „WARTEN: n“ (restliche Spielschritte).
* Die Sperre des Spielers gilt je Gegner; der Computer wartet wie bisher.
* Nebenwirkung in der Simulation: Der starke Ersatzspieler gewinnt gegen
  leichte Gegner 70 statt 58 von 100 Partien, weil er öfter anfragen kann.

## Stand

* Cart: `examples/leaderlomania6000/out/leaderlomania-play-20261229-214805-407244Z.bin`
* Regeltest und Z80-Modelltests bestanden; am Gerät noch nicht geprüft.
