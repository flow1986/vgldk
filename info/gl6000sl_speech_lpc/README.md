# GL6000SL: LPC-Sprachtests

Stand: 23.12.2026. Diese Notiz fasst die LPC-Tests auf echter GL6000SL-Hardware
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
laut Nutzerrückmeldung vom 23.12.2026 sind Teile verständlich, häufig ist am
Ende jedoch metallisches Knacksen zu hören. Die Ursache ist nicht bestätigt.

## Prestige-Handbuch und lokal vorhandenes Elite-ROM

Das [archivierte PreComputer-Prestige-Handbuch](https://web.archive.org/web/20130509054920id_/http://www.vtechkids.com/assets/data/products/%7BEFFDA597-DE22-42FF-9D84-B6F1A73F0A5A%7D/manuals/PreComputer_Prestige.pdf)
dokumentiert auf den gedruckten Seiten 51–52 den BASIC-Befehl `VOICE(X)`:
`0` bis `10` sind „zero“ bis „ten“, `11` bis `35` sind A bis Y, `36` ist
Z („Zed“) und `37` Z („Zee“). Die Fortsetzung auf Seite 52 war in der
ersten Auswertung übersehen worden. Das Handbuch heißt *PreComputer Prestige*,
das vorhandene ROM ist als *PreComputer Prestige Elite* identifiziert; die
Übereinstimmung der BASIC-Versionen ist damit nicht belegt. Der
[MAME-Treiber](https://github.com/mamedev/mame/blob/master/src/mame/vtech/prestige.cpp)
ordnet die ROM-Beschriftung `27-6020-02` ausdrücklich einer Prestige-Elite-
Platine zu. Das ist ein Hinweis auf unterschiedliche Modelle, jedoch kein
Nachweis, welche BASIC-Funktionen das Elite-ROM grundsätzlich unterstützt.

Die erneut hochgeladenen Archive `prestige.zip`, `prestige (1).zip` und
`prestige (2).zip` sind bytegleich mit dem zuvor lokal untersuchten Archiv
(ZIP-SHA-256 `f0c5739d79a1b25e3cf6211f9c19ee6a593bc336645369bf85eb6a134a52cc3d`).
Sie enthalten denselben 1-MiB-Dump
`27-6020-02.u2` (SHA-1 `5d51fc3fd799e7f01ee99c453f9005fb07747b1e`).
Ein Emulatorversuch mit MAME 0.264 und spanischer Oberflächenauswahl öffnete
das BASIC des Dumps: `VOICE(0)` ergab `?SYNTAX ERROR`; als unabhängige
Kontrolle wurde `PRINT 1` angenommen und gab `1` aus. Auch bei englischer
Oberflächenauswahl ergab `VOICE(0)` einen Syntaxfehler, während `PRINT 1`
funktionierte. Das spricht gegen eine unmittelbare Übertragbarkeit des
Handbuchs auf dieses Elite-BASIC: Eine andere BASIC-Version ohne den
dokumentierten Befehl ist eine plausible Erklärung. Es beweist aber weder,
dass andere Aktivitäten keine Sprache verwenden, noch dass alle Schreibweisen
oder Programmkontexte untersucht wurden. MAME emuliert den Soundchip hier
nicht; das Ergebnis sagt nichts über die Audioausgabe auf echter Hardware.

Die Firmware enthält einen NMI-Sprachdatenpfad; die Zuordnung konkreter
ROM-Bereiche zu `VOICE(0)`–`VOICE(37)` ist damit aber **nicht
nachgewiesen**. Es wurden noch keine solchen Samples extrahiert und keine
ROM-Inhalte veröffentlicht. Der Emulatorversuch ist mit dem eigenen
ROM-Archiv reproduzierbar:

```sh
PRESTIGE_PROBE=voice PRESTIGE_SNAPSHOT=/tmp/prestige-voice.png \
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy /usr/games/mame prestige \
  -rompath examples/zips -skip_gameinfo -video none -sound none -nothrottle \
  -autoboot_delay 0 -autoboot_script info/gl6000sl_rom_analyse/probe_prestige_voice.lua \
  -seconds_to_run 50
```

Für den Kontrolllauf `PRESTIGE_PROBE=print` und einen anderen Snapshot-Pfad
verwenden. Für die englische Oberfläche zusätzlich `PRESTIGE_LANGUAGE=english`
setzen und `-seconds_to_run 51` verwenden. Der Screenshot muss visuell
geprüft werden; der NMI-Pointer-Tap allein beweist keine Sprachausgabe.
