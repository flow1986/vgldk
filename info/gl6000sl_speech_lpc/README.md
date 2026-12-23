# GL6000SL: LPC-Sprachtests

Stand: 22.12.2026. Diese Notiz fasst die LPC-Tests auf echter GL6000SL-Hardware
zusammen. Die Test-Cartridge verwendet die GL6000SL-NMI-Routine und LPC-Daten
im Talkie/TMS-Format; die genaue Identität des Sprachchips ist weiterhin nicht
bestätigt.

## Hardwarebefunde

Der Nutzer bestätigt, dass die vier unveränderten englischen Talkie-Wörter
`YES`, `NO`, `NOT` und `COMPUTER` auf dem Gerät verständlich wiedergegeben
werden.

Anschließend wurden drei kurze deutsche Zielwörter durch Aneinanderhängen
ausgewählter englischer LPC-Frames ausprobiert:

| Zielwort | Frame-Quellen | Rückmeldung am GL6000SL |
|---|---|---|
| `JA` | Anfang von `YES` + Anfang von `ARE` | Nur sehr undeutlich verständlich; leichtes Knacken |
| `DA` | Anfang von `DO` + Anfang von `ARE` | Nur sehr undeutlich verständlich; leichtes Knacken |
| `NEIN` | Anfang von `NO` + `I` + Wortende von `ON` | Sehr gut verständlich |

Die Versuche zeigen, dass sich LPC-Frames grundsätzlich zusammensetzen lassen:
`NEIN` blieb für den Hörer klar erkennbar, während die beiden anderen
Zusammensetzungen deutlich schlechter ausfielen. Das ist ein positiver
Machbarkeitsnachweis für einfache Frame-Konkatenation, aber noch kein
allgemeines deutsches Text-to-Speech. `JA` und `DA` beruhen auf geschätzten
Schnittstellen; die englischen Ausschnitte sind koartikulierte Teile ganzer
Wörter und keine sauberen, isolierten Phoneme.

## Herkunft der Wort- und Lautbausteine

Die Sprachausgabe stammt aus den LPC-Wortarrays des
[Talkie-Projekts](https://github.com/going-digital/Talkie):

* [UK Acorn Vokabular](https://github.com/going-digital/Talkie/blob/master/Talkie/examples/Vocab_UK_Acorn/Vocab_UK_Acorn.ino):
  englische Wörter wie `YES`, `NO`, `NOT`, `DO`, `I` und `ON`.
* [US TI-99 Vokabular](https://github.com/going-digital/Talkie/blob/master/Talkie/examples/Vocab_US_TI99/Vocab_US_TI99.ino):
  unter anderem das englische Wort `ARE`.
* Das [Talkie-README](https://github.com/going-digital/Talkie#word-dictionaries)
  beschreibt die Vokabulare als Wortdaten aus englischen Acorn- bzw.
  TI-99-Sprechsystemen. Dort ist kein deutsches Vokabular aufgeführt.

Die im Test zusammengesetzten Folgen waren:

| Ziel | Verwendete Ausschnitte |
|---|---|
| `JA` | `YES` Frames 0–1 + `ARE` Frames 0–8 |
| `DA` | `DO` Frame 0 + `ARE` Frames 0–8 |
| `NEIN` | `NO` Frames 0–1 + `I` Frames 0–16 + `ON` Frames 12–14 |

Frame-Nummern beginnen bei 0. Die Zuschnitte wurden aus den Bitströmen
übernommen; es gibt in den Quelldateien keine Phonemgrenzen oder
Phonem-Bezeichnungen. Die Lautzuordnung ist daher eine Näherung.

Für die Ziellaute wurde die Übersicht der
[standarddeutschen Phonologie und IPA-Lautschrift](https://en.wikipedia.org/wiki/Standard_German_phonology)
herangezogen. Die Versuche zielen grob auf `/j aː/` für `JA`, `/d aː/` für
`DA` und `/n aɪ̯ n/` für `NEIN`. Die englischen Laute aus `YES`, `DO`, `ARE`,
`I` und `ON` stimmen nicht zwingend exakt mit diesen deutschen Lauten überein.

## Was daraus folgt

* Der GL6000SL kann die getesteten Talkie/TMS-LPC-Wortdaten abspielen; die
  vier englischen Wörter sind auf dem konkreten Gerät verständlich.
* Das klare `NEIN` zeigt, dass das Aneinanderhängen vollständiger LPC-Frames
  nicht grundsätzlich scheitert. Die undeutlichen `JA`-/`DA`-Versuche zeigen
  zugleich, wie empfindlich die Erkennbarkeit auf die gewählten Ausschnitte
  und Übergänge reagiert.
* Eine belastbare TTS-Lösung braucht weiterhin ein deutsches Text-zu-Phonem-
  Verfahren und passende, kontextabhängige Sprachbausteine. Eine bloße Liste
  isolierter Phoneme wäre voraussichtlich nicht ausreichend.
* [TMS-Express](https://github.com/tornupnegatives/TMS-Express) kann laut
  Projektbeschreibung Audiodateien in TMS5220-LPC-Bitstreams umwandeln. Damit
  wäre ein nächster sauberer Vergleich möglich: selbst aufgenommene deutsche
  Wörter encodieren und mit den englischen Frame-Mischungen vergleichen.
  TMS-Express ist ein Audio-Encoder, kein Text-to-Speech; die Ausgabe muss
  zusätzlich auf GL6000SL-Kompatibilität getestet werden.

Die GL6000SL-NMI-Voraussetzungen (zwei führende Nullbytes, Start-/Endzeiger
und Speech-Ports) sind in
[speech.h](../../include/arch/gl6000sl/speech.h) dokumentiert. Die beiden
zusätzlichen Nullbytes werden vor die externen LPC-Daten gesetzt.

## Datenrechte und Veröffentlichung

Das Talkie-Repository weist keine Lizenz aus. Sein README nennt die historischen
Acorn- und TI-99-Sprachsysteme als Datenherkunft; eine öffentliche
Weiterverwendung oder Weiterveröffentlichung der Wortarrays und daraus
zusammengesetzten Samples ist dadurch nicht freigegeben.

Aus diesem Grund dokumentiert diese Notiz nur Herkunft, Frame-Auswahl und
Hardwarebefunde. Die frühere Cartridge mit Talkie-Daten bleibt lokal.
Die [veröffentlichte Test-Cartridge](../../examples/speech_test_gl6000sl/README.md)
enthält stattdessen neu generierte deutsche eSpeak-NG-/TMS-Express-Wortproben;
ihre Wiedergabe auf echter Hardware ist noch nicht bestätigt.
