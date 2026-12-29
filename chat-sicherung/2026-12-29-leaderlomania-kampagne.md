# Chat-Sicherung: Leaderlomania-Kampagne (29.12.2026)

Fortsetzung von `2026-12-29-leaderlomania-speichertest.md`. Ältere Teile des
Verlaufs liegen nur zusammengefasst vor; hier stehen die seitdem zugänglichen
Nachrichten.

## Verlauf

**Nutzer:** „alle tests bestanden. versuche jetzt selbständig die kampagne zu
bauen, orientier dich am vorbild vom orginal. nach jeder gewonnenen insel
automatisch speichern. dann sparen wir schon mal ein speichermenu.
100 leute pro epoche, leute gehen in die nächste epoche mit.
wenn du was löschen musst damit alles platz hat nim sprach samples deiner wahl.
oder versuche erst noch zu optimieren, ohne die ui dabei zu beschneiden“

(„alle tests bestanden“ bezieht sich auf den Speichertest am Gerät: Schreiben
hinter die Editorinseln, Aus- und Einschalten, Inseln unverändert.)

**Assistent:** Kampagne gebaut. Platz kam allein durch höhere
Compiler-Optimierung (`--max-allocs-per-node 50000`, rund 2,7 KiB); keine
Sprachprobe und keine UI gestrichen.

## Getroffene Annahmen

* 8 Epochen × 3 eigene Inseln (1, 2, 3 Gegner), Reihenfolge frei.
* Vorrat: 100 Start, +100 je neuer Epoche, Rest wird mitgenommen.
  Einsatz in Fünferschritten, je weitere offene Insel bleiben 10 übrig.
* Jede KI setzt je Insel 34 Leute ein.
* Überlebende kommen nicht zurück; Niederlage = Insel wiederholen, ohne
  Kosten. Gespeichert wird beim `ENTER` nach einem Sieg.
* Schwierigkeit wird nicht gespeichert.

## Stand für die Fortsetzung

* BIN: `examples/leaderlomania6000/out/leaderlomania-play-20261229-231336-730910Z.bin`
  (SHA-256 `9834d014383d3174c603bcd491bee017844f94c6e8603b9951e3d5187fed9bc6`).
* Regeltest und 21 Cart-Tests im Modell bestanden. Kampagne am Gerät noch
  nicht geprüft; Inseln nicht durch Spieltests ausbalanciert.
* Spielstand: Block `KAMPAGNE / EPOCHE n / INSELN xyz / LEUTE nnn / ENDE`
  (`play/island.c`); Kampagne und Inseldaten in `play/menu.c`.
* Die feste Testinsel ist nicht mehr über das Menü erreichbar; die Cart-Tests
  starten sie im Modell.
* Freie Bytes: gemeinsam 269, Bänke 0–3: 916, 1098, 125, 1291; RAM 193.
* Bauen: `make -j8 -C examples/leaderlomania6000 play-cart PYTHON=…`.
* Offen: Netzwerkmodus; kein Abbruch einer laufenden Partie ins Menü.
