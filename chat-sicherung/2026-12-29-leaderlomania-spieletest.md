# Leaderlomania – spielbare Testcart

Stand vor dem vorgesehenen Push vom 29.12.2026. Diese Sicherung ergänzt
[den vorigen Stand](2026-12-29-leaderlomania-sprach-banktest.md). Der Verlauf
ist aus zugänglichen Nachrichten und Zusammenfassungen wiedergegeben;
frühere Zwischenantworten sind nicht wörtlich vollständig verfügbar und
werden nicht erfunden.

## Stand für die Fortsetzung

* [Spiel-Testcart](../examples/leaderlomania6000/out/leaderlomania-play-20261229-132459-089008Z.bin)
  (27C512): eine Testinsel, eine KI, Startepoche 6, Regeln aus
  [REGELN.md](../examples/leaderlomania6000/REGELN.md), Sprache und Kampflaute,
  Bankwechsel über Port `52` (Bank 0 Eingabe, 1 Anzeige, 2 Regeln, 3 KI und
  Sprachdaten).
* Bedienung, Vereinfachungen, Speicherstand und Build:
  [README](../examples/leaderlomania6000/README.md#spiel-testcart-eine-insel-gegen-die-ki).
* Code in [play/](../examples/leaderlomania6000/play/), Builder
  `build_play_image.py`, `make play-cart`; Tests
  `tests/test_play_rules.c` und `tests/test_play_cart.py` bestanden.
* **Noch nicht am Gerät getestet.** Tempo-Stufen sind nur geschätzt.
* Nicht enthalten: Bündnisse, Netzwerk, Editor, Kampagne, Speichern. Später
  speichert die Speicherfunktion nur die Levelauswahl (Insel, Leute usw.),
  kein laufendes Spiel.
* Nächster Schritt: Rückmeldung zum Spielgefühl (Tempo, KI-Stärke,
  Bedienung, Sprache), danach Netzwerk, Editor und Kampagne.

## Zugänglicher Austausch seit der vorigen Sicherung

### Nutzer

> gepusht?

> alle 4 bänke einbezogen?

(Die Antworten zum damaligen Sprach- und Banktest liegen nicht wörtlich vor.
Der Test nutzte Bank `20` sowie die Zusatzbanken `21`–`23`.)

### Nutzer

> die speech und bankswitch cart funktiniert. die sätze sind soweit verständlich.
> das ui für hauptmenu spieleinstieg usw machen wir später.
> bauen wir jetzt eine spieletestcart: eine insel, ein gegner mit ki, sprachausgabe, sprachsounds bei kampf, implementieren aller besprochenen regeln. starten bei epoche 6 (dann kommen wir bis zur atomrakete und können testen)
> für bankswitching optimieren mit den späteren anpassungen zu netzwerk usw im hinterkopf. bündniss muss noch nicht implementiert werden, gibt ja nur einen gegener. ich will haupsächlich wissen wie das spielgefühl ist bevor wir netzwerk, editor und kampagne einbauen. speicherfunktion auch noch nicht nötig. für später reicht in der speicherfunktion die aktuelle insel und männer usw. die speicherfunktion muss kein gerade laufendes spiel speichern sondern nur die levelauswahl. pushe wenn du fertig bist

### Assistent

Die Spiel-Testcart wurde in C mit vier Bänken neu gebaut (Regeln, KI, Anzeige,
Eingabe), die Bildschirmausgabe beschleunigt und im Z80-Modell geprüft. Im
Simulationslauf forschte, fertigte, baute und griff die KI an; auch die
Atomrakete kam vor. Spielen auf echter Hardware steht noch aus.
