# Leaderlomania – Truppenrückruf und Gesprächsstand

Stand vor dem vorgesehenen Push vom 29.12.2026. Diese Sicherung ergänzt
[den bisherigen Stand](2026-12-29-leaderlomania-fertigungstasten.md).
Ältere Gesprächsteile und der gelöschte Codespace sind nicht vollständig
zugänglich; fehlende Wortlaute werden nicht erfunden.

## Stand für die Fortsetzung

* [Aktuelle UI-Testcart](../examples/leaderlomania6000/out/leaderlomania-ui-20261229-032052-660299Z.bin)
  für 27C512, 65.536 Bytes, SHA-256
  `acae66584d9916d29b9c7d12157db22791d605f6d6616f9d47f1cd580c791d6d`.
  [Anleitung und Grenzen](../examples/leaderlomania6000/README.md).
* `U` ruft im Truppenmenü alle eigenen Truppen in die Burg zurück.
  `M` öffnet die Fabrik; `H` bleibt im Verteidigungsmenü für die Platzwahl.
  Die Rückrufzeile kann weiterhin angeklickt werden.
* Host-Modelltest und 34 Z80-Tests bestanden. Das Image stimmt mit dem
  gelinkten Programm überein; die anderen drei 16-KiB-Banken sind mit `FF`
  gefüllt. `_CODE` belegt 16.264 Bytes ab `0x8020`; in der ersten Bank
  bleiben 88 Bytes. `_DATA` belegt 1.989 Bytes einschließlich 768 Bytes
  Stack-Messbereich. Sichere Bankwechsel und eine tatsächliche RAM- und
  Stackreserve sind noch nicht nachgewiesen.
* Dies ist eine UI-Demo, kein fertiges Spiel. Die neue Cart ist noch nicht am
  Gerät getestet; insbesondere `U`, Lesbarkeit und Stackspur prüfen. Pro
  Cart-Variante nur die drei neuesten zeitgestempelten BINs behalten.
* Die in der vorigen Sicherung beschriebenen Mehrfach-Rohstoffkosten sind für
  die spätere Spiellogik vorgemerkt und noch nicht implementiert.

## Zugänglicher Austausch seit der vorigen Sicherung

### Assistent

Vorgemerkt für die nächste Sitzung. Alles inklusive Chatsicherung ist gepusht:
`3693433`.

### Nutzer

> trupp alle in burg liegt auf m? das ist glaub auch doppelt belegt? nimm nen freien buchstaben dafür

### Assistent

Die Sammelrückkehr lag auf `H`, das im Verteidigungsmenü ebenfalls verwendet
wird; `M` öffnet die Fabrik. Die neue Belegung `U` wurde implementiert und die
oben verlinkte Testcart erstellt. 34 Z80-Tests bestanden; Gerätetest stand aus.

### Nutzer

> bei dem font ist MNH recht ähnlich hab ich verwechselt

### Assistent

Kein Problem, die Buchstaben sehen tatsächlich ähnlich aus. Die neue Belegung
mit `U` bleibt erst mal so.

### Nutzer

> push
