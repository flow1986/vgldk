# GL6000SL: experimentelle Terminal-TTS-Cart

Eine **separate 64-KiB-Cartridge für OneROM im 27C512-Modus**. Sie nimmt
Text entgegen und setzt daraus auf dem GL selbst einen LPC-Sprachstrom
zusammen. Das ist ein erster einfacher Prototyp für die spätere
Cyberangriff-Cart, keine vollständige deutsche Sprachsynthese.

**Hardware-Rückmeldung vom 25.12.2026:** Die Terminal-TTS-Cart funktioniert
auf dem GL6000SL ohne hörbares Knacken, ist aber etwas unverständlich.
Das gilt für den gemeldeten Versuch und belegt weder die Verständlichkeit
noch die elektrische Sicherheit jeder möglichen Eingabe. Bei ungewöhnlichem
Knacken, Displayflackern, Spannungseinbruch oder Hängen sofort ausschalten
und den Versuch nicht wiederholen.

Für einen möglichen Vergleich mit menschlicher Stimme gibt es eine
[Aufnahmeliste mit 43 Lautkandidaten](AUFNAHMELISTE.md), auch
[druckfertig als PDF](AUFNAHMELISTE.pdf).
Sie enthält Hinweise zum Pegel sowie Probe- und Vergleichsaufnahmen.
Eine separate [Wikimedia-Mischversion](WIKIMEDIA_VOKALE.md) verwendet
inzwischen 28 aus menschlichen Aufnahmen gewonnene Lautbausteine
einschließlich `ng`; sechs Konsonanten bleiben synthetisch.
Für die erste eigene Sprachaufnahme gibt es eine
[separate Wiedergabe-Testcart](../voice_recording_gl6000sl/README.md)
mit Gesamtaufnahme und einzelnen Schnitten, ohne TTS.

## Piper-Variante: experimentelle Thorsten-Stimme

**Rückmeldung vom 26.12.2026:** Die LPC-PC-Hörproben und die direkt aus
isolierten IPA-Lauten erzeugten Piper-Vokale wurden als unverständlich
beschrieben. Dagegen waren die direkt von Piper gesprochenen ganzen Sätze
verständlich. Ein Hardwaretest dieser Variante ist nicht bestätigt.

Eine separate Variante verwendet 43 mit Piper erzeugte Lautbausteine.
Text wird weiterhin **auf dem GL** mit einfachen Regeln in diese LPC-Daten
umgesetzt; das neuronale Piper-Modell selbst läuft nur beim Erzeugen der
Bausteine am PC und ist nicht auf der Cart. Die Stimme ist **nicht**
gleichbedeutend mit der Qualität vollständiger Piper-Sätze: isolierte Laute,
fehlende Übergänge und LPC können sie stark verändern.

[Piper-Cartridge-BIN (64 KiB)](out/gl6000sl-tts-piper-20261226-190816-341689Z.bin)
für OneROM im 27C512-Modus.

**Ein Hardwaretest dieser Variante ist nicht bestätigt.** Beim Test der eigenen Aufnahme
wurden leichtes Knacksen und mögliche Obertöne gemeldet. Die Ursache ist
offen; daher **vorerst nicht am Gerät testen**, bis sie genauer untersucht
wurde. Bei ungewöhnlichem Knacken, Displayflackern, Spannungseinbruch oder
Hängen sofort ausschalten und den Versuch nicht wiederholen.

Die Piper-Variante ergänzt gegenüber der ursprünglichen Cart `ng`, `pf`,
vokalisiertes `r` und kurze/lange Vokalvarianten. Sie berücksichtigt
`tsch`, `sch`, `ch`, `ei`/`ai`, `au`, `eu`/`äu`, `ie`, `qu`, `ck`,
`tz` und `ph`; nach `a`, `o`, `u` oder `au` wird `ch` zum Ach-Laut,
sonst zum Ich-Laut. `st`/`sp` am Wortanfang, stimmhaftes `s` vor
Vokal und `ss` sind gesondert behandelt. Am Wortende werden `b`, `d`,
`g` zu `p`, `t`, `k`; doppelte Konsonanten sowie `ck`/`tz` markieren
hier kurze Vokale, Doppelvokale und Dehnungs-`h` längen sie näherungsweise.
`er` am Wortende und `r` nach Vokal am Wortende verwenden ein vokalisiertes
`r`. Vor Vokalen am Wortanfang steht ein Stilleframe als sehr grobe
Knacklaut-Näherung.

Das ist **kein vollständiges deutsches Regelwerk**: Silben- und Wortfugen,
Fremdwörter, Vokallänge in vielen anderen Kontexten, Betonung und Ausnahmen
werden nicht zuverlässig erkannt; `s` vor Vokal ist nur eine einfache
Näherung. Es gibt keine versprochene Anzahl von 250–400 Regeln und kein
Wörterbuch. Die Softwaretests prüfen ausgewählte Beispiele und die Struktur
der LPC-Streams, nicht korrekte Aussprache oder Verständlichkeit.

Als Stimme dient
[Thorsten-Voice/Piper-Thorsten-CC0](https://huggingface.co/Thorsten-Voice/Piper-Thorsten-CC0)
Revision `f452178c9105bdcbd662c219756dc3a177b4f6d5`; laut Modellkarte
stehen **Modell, Konfiguration und Trainingsaufnahmen unter CC0 1.0**.
Dies ist der vom Sprecher veröffentlichte CC0-Nachfolger älterer Thorsten-
Modelle, nicht pauschal eine Aussage über alle Piper-Stimmen. Piper selbst
ist GPL-3.0, Python Wizard MIT; beide sind PC-Werkzeuge und nicht Teil
der Cart. Der Programmcode bleibt unter der Projektlizenz.

Für den dokumentierten lokalen Build wurden Piper 1.9.2, Python 3.14.2,
NumPy 2.5.5, SciPy 1.18.1 und Python Wizard Revision
`add73ebf3c8fed306225dffd2e0229aee1a38e8f` verwendet. Piper rendert
einzelne IPA-Laute mit `noise_scale=0`, `noise_w_scale=0` und Lautstärke
0,75. FFmpeg konvertiert auf 8 kHz/16 Bit/Mono mit Hochpass 75 Hz und
Tiefpass 3,7 kHz; anschließend folgen Pre-Emphasis 0,18 und eine
Spitzenbegrenzung auf 80 %. Python Wizard codiert explizit mit
`-T tms5220 -S`; die Einzelbausteine erhalten keinen Stop-Frame.
Die Cart ergänzt am Ende des gesamten Sprachstroms 32 Stilleframes und
genau einen Stop-Frame. Python Wizard gibt teilweise die bereits bekannte
Warnung `invalid value encountered in scalar divide` aus; gültige
Frame-Struktur garantiert keinen guten Klang oder sichere Hardware.

```sh
make -C examples/tts_gl6000sl generate-piper-units \
  PYTHON=/pfad/zur/venv/bin/python \
  PIPER_MODEL=/pfad/zu/de_DE-thorsten_cc0-medium.onnx \
  WIZARD=/pfad/zu/python_wizard/python_wizard
GL6000SL_ROM=/pfad/zu/gl6000sl.zip make -C examples/tts_gl6000sl check-piper
```

Die Modellkonfiguration muss neben der ONNX-Datei liegen; das Modell wird
nicht mitgeliefert. Der Build erzeugt eine 64-KiB-BIN mit Zeitstempel und
eine gleichlautende Datei ohne Zeitstempel. Der Z80-Test nutzt optional die
lokal vorhandene Original-ROM-NMI, nicht aber einen echten Sprachchip.
Der Zehn-Wort-Beispielsatz belegt bei diesem Build 1.125 von 2.560
Sprachpufferbytes; andere Eingaben können länger sein.

PC-Hörproben aus dem kompilierten Z80-Sprachstrom:
[Hallo Welt](hoerproben-piper/hallo-welt.wav) und
[Zehn-Wort-Satz](hoerproben-piper/zehn-woerter.wav). Sie wurden mit
ti_lpc Revision `41ea471` als TMS5220 decodiert (8 kHz, 16 Bit, Mono).
Das sind **keine Aufnahmen des GL** und kein Sicherheitsnachweis.

## Piper-Auswahl: Cart aus den angehörten Lauten

[Piper-Auswahl-Cart (64 KiB)](out/gl6000sl-tts-selected-20261226-221849-774295Z.bin)
für OneROM im 27C512-Modus; die Anzeige lautet `PIPER AUSWAHL`. Sie nutzt
dieselben Textregeln wie die Piper-Variante oben, aber andere Lautbausteine.

Die [43 verwendeten WAVs](wav-auswahl/) stammen aus Thorsten-Piper-Wörtern;
das [Manifest](wav-auswahl/manifest.json) nennt Referenzwort, Auswahl und
SHA-256. Die nicht beanstandeten Ausgangsproben wurden nicht alle einzeln
bestätigt. Bei `PF` wurde die akzeptierte Variante B verwendet; `ACH`
(33) und `R_VOWEL` (36) waren nur die jeweils bevorzugten Annäherungen.
Die geschätzten Lautgrenzen können Nachbarlaute enthalten, insbesondere bei
`B`, `J` und `PF`. Pipers Wort-Phonemisierung verwendet für `R`, `EU`,
`R_VOWEL` und `A_LONG` `r`, `ɔø`, `ɜ` und `ɑː` statt `ʁ`, `ɔʏ`, `ɐ`
und `aː`.

Für neue manuelle Schnitte gibt es ein separates
[Audacity-ZIP mit 43 vollständigen Wörtern](thorsten-woerter-audacity.zip).
Die Wörter wurden mit den gewünschten Referenzwörtern und um 10–15 %
langsamer als Pipers Normaltempo neu erzeugt; sie sind noch **nicht** in der
Cart. Die Anleitung im ZIP erläutert unter anderem, dass „unten“ ein kurzes
U und „öffentlich“ ein kurzes Ö enthalten.

Die angehörten WAVs sind **vor** der LPC-Codierung; die Verständlichkeit der
Cart ist damit nicht bestätigt. Zur Codierung werden sie auf 8 kHz/16 Bit/
Mono mit 75-Hz-Hochpass und 3,7-kHz-Tiefpass gefiltert, mit Pre-Emphasis
0,18 und Pegelbegrenzung vorbereitet und durch Python Wizard mit
`-T tms5220 -S` codiert. Der Header wurde mit dem oben genannten
Werkzeugstand bytegenau reproduziert. Python Wizard meldet dabei
`invalid value encountered in scalar divide`; gültige Frame-Struktur
garantiert weder guten Klang noch sichere Hardware.

PC-Hörproben aus dem **kompilierten Z80-LPC-Strom**:
[Hallo Welt](hoerproben-auswahl/hallo-welt.wav) und
[Zehn-Wort-Satz](hoerproben-auswahl/zehn-woerter.wav). Sie wurden mit
ti_lpc Revision `41ea471` als TMS5220 decodiert (8 kHz, 16 Bit, Mono).
Der Zehn-Wort-Satz belegt 1.649 von 2.560 Sprachpufferbytes. Andere Eingaben
können länger sein. Dies sind keine Aufnahmen des GL und kein Sicherheitsnachweis.

**Auch diese Variante vorerst nicht am Gerät testen:** Beim Test der eigenen
Aufnahme wurden leichtes Knacksen und mögliche Obertöne gemeldet; die Ursache
ist offen. Elektrische Sicherheit und Klang am Gerät sind nicht bestätigt.

```sh
make -C examples/tts_gl6000sl generate-selected-units \
  PYTHON=/pfad/zur/venv/bin/python \
  WIZARD=/pfad/zu/python_wizard/python_wizard
GL6000SL_ROM=/pfad/zu/gl6000sl.zip make -C examples/tts_gl6000sl check-selected
```

Der normale `selected-cart`-Build verwendet den eingecheckten Header; ein
Piper-Modell ist dafür nicht nötig. Der ROM-NMI-Test ist optional und nutzt
ein lokales ROM, keinen echten Sprachchip.

### Zwei vollständige Piper-Sätze

Zusätzlich sind zwei vollständige Thorsten-Aufnahmen eingebaut, die **nicht**
aus einzelnen Lauten zusammengesetzt werden. Im Terminal eingeben:

* `probe 1`: „Hallo Welt.“
* `probe 2`: „Dieser Satz soll heute aus dem kleinen Computer gesprochen werden.“

`sag "hallo welt"` und andere `sag`-Befehle verwenden weiterhin die
Lautbausteine. Die vollständigen Sätze werden wie diese über den Sprachchip
wiedergegeben und müssen dafür LPC-codiert werden. Ihre Verständlichkeit
nach der Codierung oder am Gerät ist nicht bestätigt.

Die direkt erzeugten Piper-Quellen sind
[Hallo Welt](wav-saetze/hallo-welt.wav) und
[Zehn Wörter](wav-saetze/zehn-woerter.wav). PC-Hörproben der **eingebauten
LPC-Daten**, mit ti_lpc aus dem kompilierten Z80-Strom decodiert:
[Hallo Welt](hoerproben-auswahl/piper-satz-hallo-welt.wav) und
[Zehn Wörter](hoerproben-auswahl/piper-satz-zehn-woerter.wav).
Dies sind keine Aufnahmen des GL. Das Generatorverfahren entspricht dem der
ausgewählten Lautbausteine; die Quellen verwenden das oben genannte
Thorsten-CC0-Modell, `noise_scale=0`, `noise_w_scale=0` und Lautstärke 0,75.
Python Wizard meldet auch hier die oben beschriebene Warnung.

Zum Reproduzieren der Quell-WAVs und des Satz-Headers:

```sh
make -C examples/tts_gl6000sl generate-selected-sentences \
  PYTHON=/pfad/zur/venv/bin/python \
  PIPER_MODEL=/pfad/zu/de_DE-thorsten_cc0-medium.onnx \
  WIZARD=/pfad/zu/python_wizard/python_wizard
```

Bei dem dokumentierten Werkzeugstand wurden beide Quellen und der Satz-Header
bytegenau reproduziert.

## Bedienung

Nach dem Start zum Beispiel eintippen und `ENTER` drücken:

```text
sag "hallo welt"
sag "dieser satz soll heute aus dem kleinen computer gesprochen werden"
```

Anführungszeichen sind optional: `sag hallo welt` geht ebenfalls.
Groß-/Kleinschreibung ist egal. Auf der deutschen Tastatur erreicht man
Anführungszeichen mit `SHIFT` + `2`.

* `s` und danach **`SYMBOL` + `I`** vervollständigt `s` zu `sag `.
  Diese Tastenkombination erzeugt im Tastaturtreiber das Tab-Zeichen;
  eine eigene Tab-Taste wird nicht vorausgesetzt. Auch `sa` wird ergänzt.
* **Links/Rechts** bewegen den sichtbaren Cursor. Text wird an der
  Cursorposition eingefügt; bei längeren Eingaben scrollt die Eingabezeile
  seitlich mit. `BACKSPACE` löscht links vom Cursor,
  `SHIFT` + `EINFG`/`ENTF` das Zeichen unter dem Cursor.
* **Hoch/Runter** blättern durch die drei letzten syntaktisch und hinsichtlich
  des Sprachpuffers gültigen Befehle. Ein begonnener Entwurf wird beim ersten
  Hoch gespeichert und nach dem neuesten Verlaufseintrag mit Runter
  wiederhergestellt. Bearbeitungen an angezeigten alten Einträgen ändern
  den gespeicherten Verlauf nicht. Der Verlauf liegt nur im RAM und geht
  beim Neustart verloren.
* `ESC` leert die aktuelle Eingabe. Während der Wiedergabe beenden `ESC`
  oder `ENTER` die Ausgabe; `OFF` schaltet auch während Berechnung oder
  Wiedergabe ab. Nach dem Ende soll das Terminal automatisch wieder
  erscheinen. Wenn die Wiedergabe nicht automatisch endet, mit `ESC`
  abbrechen.

Die neuen Tastenkombinationen und der Cursor sind im Z80-Emulator mit
Tastaturmatrix geprüft, aber noch nicht am echten Gerät bestätigt.

Buchstaben, **ä, ö, ü und ß** sowie Leerzeichen, `, . ! ? -` werden direkt
über die entsprechenden Tasten angenommen; `SHIFT` bzw. Feststelltaste
erzeugt Großbuchstaben und große Umlaute. `ae` statt `ä` ist nicht nötig
und wird nicht automatisch gleich ausgesprochen. Ziffern werden **einzeln** gesprochen, `10` also als
„eins null“, nicht als „zehn“. Weitere Zeichen erzeugen eine sichtbare
Fehlermeldung. Die Eingabe umfasst höchstens **160 Zeichen einschließlich
Befehl und Anführungszeichen**. Ein separater 2.560-Byte-Sprachpuffer
begrenzt zusätzlich die tatsächlich mögliche Länge. Bei Überlauf wird
**nichts abgespielt**, sondern ein Fehler angezeigt.

**Zehn Wörter gehen im Softwaretest:** Das zweite Beispiel enthält genau zehn
Wörter und benötigt 1.581 Pufferbytes. Das ist keine Garantie für jeden
Zehn-Wort-Satz: Lange Wörter oder viele lange Vokale können den Puffer
überschreiten. Eine konkrete Bestätigung für den Zehn-Wort-Beispielsatz
und das automatische Ausgabeende liegt bislang nicht vor.

## PC-Hörproben

* [hallo welt](hoerproben/hallo-welt.wav)
* [Zehn-Wort-Satz](hoerproben/zehn-woerter.wav)

Hierzu wurde **der kompilierte Z80-Code** im Emulator ausgeführt, der dabei
erzeugte LPC-Strom ohne das GL-Präfix mit ti_lpc Revision `41ea471` als
TMS5220 decodiert und als 8-kHz-/16-Bit-Mono-WAV gespeichert. Die WAVs sind
nicht die Ausgabe eines echten GL. Sie zeigen den PC-Decoder und die
konkreten Beispieldaten, nicht die Qualität oder Sicherheit anderer Eingaben.

## Umsetzung und Grenzen

* Der Text wird über einfache Regeln in **33 vorcodierte Lautbausteine**
  umgesetzt. Erkannt werden unter anderem `sch`, `tsch`, `ch`, `ei`, `eu`,
  `au`, `ie`, `ck`, `tz`, `ph`, `qu` und `ng`; `st`/`sp` am Wortanfang
  bekommen einen `sch`-Laut. `ng` ist bislang nur eine Näherung aus `n`
  und `g`. Es gibt kein Wörterbuch, keine umfassenden Ausspracheausnahmen
  und keine Zahlwort- oder Grammatikregeln.
* Die Lautbausteine wurden einzeln mit eSpeak-NG 1.51 (`de`, `-s 145`,
  phonemische Eingabe) erzeugt und mit FFmpeg 6.1.1 zu PCM 8 kHz, 16 Bit,
  Mono konvertiert. Python Wizard Revision
  `add73ebf3c8fed306225dffd2e0229aee1a38e8f`, Python 3.14.2,
  NumPy 2.5.5 und SciPy 1.18.1 codierten sie mit `-T tms5220 -S -f hex`.
  Der Generator entfernt führende und abschließende Null-Energieframes
  sowie den Stop-Frame; jeder Baustein muss mit einem eigenen vollständigen
  Koeffizientenframe beginnen. Die generierten Daten sind im
  [Header](tts_units.h) enthalten.
* Der GL fügt die ausgewählten Frames bitgenau im RAM zusammen, ergänzt
  Pausen und einen einzigen Stop-Frame. Am Ende stehen 32 Stilleframes vor
  dem Stop-Frame, damit beim automatischen Ende möglichst keine Sprachdaten
  mehr in der Chip-Warteschlange sind. Die exakte FIFO-Größe und zeitliche
  Wirkung auf dem unbekannten GL-Sprachchip sind nicht bestätigt.
* Die vorhandene Firmware-NMI liest den RAM-Puffer mit inklusiver Endadresse
  und schreibt an Port `11`. Die Cart initialisiert/stoppt wie der bisherige
  Speech-Test über Port `10` und stellt die verwendeten NMI-Zeiger wieder
  her. Ein beschäftigter Speech-NMI oder ein nicht bereiter Port wird
  angezeigt; eine laufende Wiedergabe wird nicht übernommen.
* Die Bausteine besitzen praktisch keine Koartikulation oder Wortbetonung.
  Namen, Fremdwörter, Umlaute und manche deutschen Lautverbindungen können
  schlecht oder falsch klingen. Reine Bitstream-Gültigkeit beweist keine
  Verständlichkeit. Für wichtige Spielansagen bleiben die getesteten
  vollständigen Sätze geeigneter.
* Python Wizard meldet bei der Erzeugung `invalid value encountered in
  scalar divide`. Die Warnung wird ausgegeben, nicht unterdrückt. Die
  erzeugten Streams bestehen den Frame-/Stop-Test, was weder Audioqualität
  noch elektrische Sicherheit beweist.

Der aktuelle Standard-Linker-Build belegt 10.010 Bytes im `8020–BFBF`-Fenster;
6.278 Bytes bleiben dort für weitere Daten und Code. `_DATA` belegt
3.395 Bytes ab `C000`, inklusive Eingabe-, Verlaufs- und Sprachpuffer; der Build
begrenzt diesen Bereich auf `C000–CDFF`, um Abstand zum Stack bei `D000`
zu halten. Die anderen 48 KiB des Images sind nicht ohne getestetes Banking
zusätzlicher unmittelbar nutzbarer Code-/Datenspeicher.

## Bauen und prüfen

Mit SDCC/SDAS und Python 3:

```sh
make -C examples/tts_gl6000sl
make -C examples/tts_gl6000sl check
```

Der Build erzeugt unter `out/` eine 64-KiB-BIN mit UTC-Zeitstempel sowie
eine gleichlautende Datei ohne Zeitstempel. Die Tests benötigen das bereits
in diesem Repository für Z80-Tests verwendete Python-Modul `z80`. Optional
testet der folgende Aufruf zusätzlich die lokal vorhandene Original-ROM-NMI
mit dem gesamten Zehn-Wort-Puffer. Das ROM wird weder mitgeliefert noch
veröffentlicht:

```sh
GL6000SL_ROM=/pfad/zu/gl6000sl.zip make -C examples/tts_gl6000sl check
```

Die Simulation prüft die Bytefolge und den Endzeiger, aber keine reale
Interrupt-Taktung und keinen Sprachchip.

Die Bausteine werden nur für eine Änderung der TTS-Daten benötigt; der
normale Build verwendet den eingecheckten Header. Zur Reproduktion mit
einer Python-Umgebung, die NumPy und SciPy enthält, sowie einem separaten
Checkout der oben angegebenen Python-Wizard-Revision:

```sh
make -C examples/tts_gl6000sl generate-units \
  PYTHON=/pfad/zur/venv/bin/python \
  WIZARD=/pfad/zu/python_wizard/python_wizard
```

Danach `make ... check` ausführen. Beim dokumentierten Werkzeugstand wurde der
Header bytegenau reproduziert.
