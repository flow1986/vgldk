# Leaderlomania: Truppen schneller ziehen

Ergänzung zur Sicherung `2026-12-29-leaderlomania-buendnisanzeige.md`.

## Nutzer (wortgetreu)

> kleine ui anpassung noch:
> truppen ziehen ist recht mühsam, weil man ja immer nur ein feld ziehen kann
> (außer flugzeug)
> verbesserung hierfür: man drückt z für ziehen, wählt dann das feld mit dem
> cursoer aus, drückt enter um es zu markieren, drückt nochmal enter (statt
> bisher w) um die truppen da hin zu ziehn, und das aktive feld auf der karte
> springt dann auf das feld, sodass man diesen schirtt recht schnell machen
> kann um einfach truppen über mehrere felder ziehen zu können

## Umgesetzt

* Zweites `ENTER` auf dem markierten Ziel zieht die Truppen.
* Danach ist das Ziel das aktive Feld; das Ziehen-Menü bleibt offen (`ESC`
  beendet).
* `W` bzw. die Schaltfläche „(W) SENDEN“ wirken weiterhin genauso.
* Beim Raketenstart wechselt das aktive Feld nicht.

## Stand

* Cart: `examples/leaderlomania6000/out/leaderlomania-play-20261229-213239-605436Z.bin`
* Regeltest und Z80-Modelltests bestanden; am Gerät noch nicht geprüft.
