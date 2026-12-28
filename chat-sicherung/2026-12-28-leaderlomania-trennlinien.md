# Leaderlomania – Trennlinien und Fortsetzungsstand

Stand unmittelbar vor dem Push vom 28.12.2026. Diese Datei ergänzt die
[vorherige Sicherung](2026-12-28-leaderlomania.md), ohne sie zu überschreiben.
Aus dem gelöschten Codespace ist der nicht gesicherte Verlauf weiterhin nicht
verfügbar; weitere ältere Gesprächsteile liegen nur zusammengefasst vor.

## Fortsetzungsstand

* Das [Projekt](../examples/leaderlomania6000/) bleibt eine Grafik- und
  Bedienungs-Testcart, kein vollständiges Spiel. Wirtschaft, Kampf, KI,
  Maussteuerung und Netzwerk sind noch nicht implementiert.
* Die neue
  [27C512-Testcart](../examples/leaderlomania6000/out/leaderlomania-test-20261228-002938-148688Z.bin)
  ist 65.536 Bytes groß; SHA-256:
  `aeaab9b6bd57d7f1690849b84995be501a534fb929ffc219577988f8c34e2c35`.
  Der Z80-Modelltest bestand mit 27 Tests. Ein Test auf dem Gerät steht aus.
* In jeder belegten Truppenzeile folgen auf Buchstabe und Einheitensprite die
  gemeinsame Truppenzahl und danach bis zu drei Partei-Symbole. Gepunktete
  Linien trennen die neun Zeilen auf beiden Seiten.
* Der `T`-Testschrittzähler steht über dem Menü, Geschwindigkeit und
  Lauf-/Pausenstatus darunter. Der Dauerhinweis `1/2 SPRACHE` entfällt; die
  Tasten `1` und `2` bleiben aktiv. Bei laufender Ausgabe oder Sprachfehlern
  erscheint weiterhin ein Status unter dem Menü.
* Der vollständige Name eines mit Enter ausgewählten Truppentyps steht unten
  links. Die auswählbaren Typen, Einheiten und Namen sind weiterhin Demo.
* Der Testzähler misst keine FPS. Die 99er-Grenze je Charakter und Typ gilt
  für die Demo; spätere Spielmechanik muss sie durchsetzen.
* Frühere Sprachtests zeigten teilweise Knacksen. Die Modelltests beweisen
  weder das Timing des echten Sprachchips noch elektrische Sicherheit;
  die Hinweise in der Projektanleitung beachten.
* Build: `make -C examples/leaderlomania6000 cart`; benötigt SDCC, SDAS,
  Python 3 und `z80==1.2.0`. Pro Cart bleiben die drei neuesten
  zeitgestempelten BINs erhalten.

## Zugänglicher Gesprächsverlauf seit der vorherigen Sicherung

### Nutzer

noch ne änderung: tausche charaktersymbole und einheitenzahl. für besseren überblick. mir ist eigentich egal wer mich angreift, aber ich muss besser zuordnen können welcher gegnertyp mit welcher truppenstärke angreift, und wenn gegnersmbole und einheitenanzahl getauscht sind fällt mir der überblick leichter

### Assistent

Reihenfolge: **Einheit – Anzahl – Partei-Symbole**. 24 Modelltests bestanden;
Gerätetest stand aus. Diese Zwischenversion wurde zunächst nicht gepusht.

### Nutzer

wenn wir jetzt noch die speedanzeige ganz unten unter da menu bringen und läuft auch und die counteranzeige dahin wo jetzt testcart steht und die 1/2 sprache anzeige raus nehmen (also nur die anzeige nicht dir funktion) dann haben wir unten noch platz gewonnen und können zwischen die truppen gepunktete linien setzen um bessere zeilenlesbarkeit zu erhalten. pushe dann
