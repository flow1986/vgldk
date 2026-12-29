# Leaderlomania – Flackern der Spiel-Testcart

Stand vor dem Push vom 29.12.2026, ergänzt
[den vorigen Stand](2026-12-29-leaderlomania-spieletest.md).

## Nutzer

> spiel läuft soweit, bin alledings noch nicht sehrweit gekommen weil es arg flackert.
> sprachausgabe geht. der kartenteil flackert nicht aber alles andere

## Ursache und Änderung

Jeder Neuaufbau löschte den sichtbaren Bildschirm und zeichnete ihn dann
rund 0,45 s lang neu, bei jedem Spielschritt. Nur die Karte wurde pixelweise
aktualisiert. Jetzt wird jedes Bild in einem Puffer bei `D000–DBB7`
aufgebaut und fertig auf das Display kopiert. Im Z80-Modell bleibt der
Bildschirm während des Zeichnens unverändert.

Neue Cart:
[leaderlomania-play-20261229-153420-114629Z.bin](../examples/leaderlomania6000/out/leaderlomania-play-20261229-153420-114629Z.bin).
Am Gerät noch nicht getestet. Während des Zeichnens steht der Mauszeiger
kurz; falls das beim Spielen stört, ist das der nächste Punkt.

Offen: Rückmeldung zum Flackern, Spielgefühl, Tempo und KI.
