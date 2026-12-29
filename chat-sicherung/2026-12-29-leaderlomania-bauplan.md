# Leaderlomania – Bauplananzeige und Gesprächsstand

Stand vor dem vorgesehenen Push vom 29.12.2026. Diese neue Sicherung
ergänzt [den vorherigen UI-Stand](2026-12-29-leaderlomania-ui-fertigung.md).
Der gelöschte Codespace und ältere Gesprächsteile sind nicht vollständig
zugänglich; fehlende Wortlaute werden nicht erfunden.

## Stand für die Fortsetzung

* [Aktuelle UI-Testcart](../examples/leaderlomania6000/out/leaderlomania-ui-20261229-030346-612350Z.bin)
  für 27C512, 65.536 Bytes, SHA-256
  `5a33b3b3d0b70a64886d2e0dc8908f9f6d7fc83f61b36076d0d299e91c46b7cf`.
  [Anleitung und Grenzen](../examples/leaderlomania6000/README.md).
* Das rechte Hauptmenü enthält anklickbare Einträge `(M)FABRIK` und
  `(L)PLAENE`. Zwei Zahlen unter jedem Gebäude zeigen Verteidigerplätze:
  `0` leer, `1` Wache, `2` Kanone, `3` Rakete. Dieselben Nummern stehen
  hinter den Namen im Verteidigungsmenü.
* Die Bauplanansicht zeigt für jeden ausgewählten Typ `FERT: FABRIK JA`
  beziehungsweise `NEIN` je nach ausgewähltem Feld. Das entspricht der
  derzeitigen Demoregel: **Alle** Fertigungsaufträge benötigen eine Fabrik.
  Unterschiedliche Epochen- und Gebäudevoraussetzungen sind nicht
  implementiert und dürfen nicht als fertig ausgegeben werden.
* Host-Modelltest und 31 Z80-Tests bestanden. Die neue BIN stimmt mit dem
  gelinkten Programm überein; die anderen drei 16-KiB-Banken sind mit `FF`
  gefüllt. `_CODE` belegt 16.237 Bytes ab `0x8020`; in der ersten Bank
  bleiben 115 Bytes. `_DATA` belegt 1.989 Bytes einschließlich 768 Bytes
  Stack-Messbereich. Sichere Bankwechsel und eine tatsächliche RAM- und
  Stackreserve sind noch nicht nachgewiesen.
* Dies ist eine UI-Demo mit Beispielregeln, kein fertiges Spiel. Die neue
  Version wurde noch nicht am echten Gerät getestet. Lesbarkeit der engeren
  Menüeinträge, Verteidigerzahlen, Bauplananzeige und Stackwert mit `Q`
  prüfen. Pro Cart-Variante nur die drei neuesten zeitgestempelten BINs
  behalten.

## Zugänglicher Austausch seit der vorigen Sicherung

### Nutzer

> ok, aber ich hab keine ansicht das mich im spiel darauf hinweist m oder l zu drücken?
> kann man vielleicht noch irgendwie ins menu packen?oder sinnvoll in untermenus (zwischenmenus) aufteilen?

### Assistent

Ja – rechts im Hauptmenü stehen jetzt **(M)FABRIK** und **(L)PLAENE**,
auch anklickbar. Dafür sind die Menüpunkte etwas enger angeordnet.

[Neue Testcart herunterladen](../examples/leaderlomania6000/out/leaderlomania-ui-20261229-025823-903069Z.bin).
29 Z80-Tests bestanden; der Gerätetest steht noch aus. Nicht gepusht.

### Nutzer

> statt den beiden kästchen unter den gebäuden für die verteidiger machen wir zahlen: 0 ist nichts, 1 ist verteiger 1 (wache), 2 ist verteidiger 2 (kanone) usw. bitte auch die zahlen in klammern hinter den namen im verteidigungsmenu

### Assistent

[Neue Testcart herunterladen](../examples/leaderlomania6000/out/leaderlomania-ui-20261229-030121-532186Z.bin)

Unter jedem Gebäude stehen jetzt **0 = leer, 1 = Wache, 2 = Kanone,
3 = Rakete**. Die Nummern stehen auch im Verteidigungsmenü.

30 Z80-Tests bestanden; Gerätetest steht noch aus. Nicht gepusht.

### Nutzer

> in der bauplanansicht benötigen wir pro typ noch die zeile was benötigt wird, also ob fabrik usw benötigt wird. bau das noch ein und pushe dann

### Assistent

Die Bauplanansicht zeigt jetzt die in der Demo geltende
Fabrikvoraussetzung und deren Status. Die oben beschriebenen Prüfungen
bestanden; diese Sicherung wird zusammen mit den Änderungen committed,
bevor der angeforderte Push ausgeführt wird.
