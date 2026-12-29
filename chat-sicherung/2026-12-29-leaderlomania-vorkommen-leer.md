# Leaderlomania: Ansage bei erschöpftem Vorkommen

Sicherung des zugänglichen Verlaufs; ältere Teile stehen in den früheren
Dateien dieses Ordners. Antworten sind sinngemäß zusammengefasst.

## Verlauf

**Nutzer:** „gibt ja ne sprachausgabe wenn rohstoff nicht mehr abbaubar, oder?“

**Assistent:** Nein. Vorschlag: Thorsten sagt „Rohstoff erschöpft“, dazu eine
Meldung wie „EISN LEER 2-3“, nur für Felder mit eigener Burg.

**Nutzer:** „ja, gerne einbauen“

**Assistent:** Eingebaut und Play-Cart neu gebaut.

## Stand für die Fortsetzung

* BIN: `examples/leaderlomania6000/out/leaderlomania-play-20261229-215531-469698Z.bin`
  (SHA-256 `47b856cde10c0edec9570405bff5a488ea789c86c0cdc55208962dab83160223`).
* Regeltest, 10 Cart-Tests und Sprach-Cart-Tests im Modell bestanden; am Gerät
  noch nicht geprüft.
* Neue Sprachprobe (Index 14) nur in der Play-Cart; die separate Sprachtest-Cart
  behält ihre 14 Sätze.
* Leeren sich mehrere Vorkommen gleichzeitig, gibt es eine Ansage und die
  zuletzt geleerte Stelle wird angezeigt.
