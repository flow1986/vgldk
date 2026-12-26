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
[Aufnahmeliste aller 34 Laute](AUFNAHMELISTE.md), auch
[druckfertig als PDF](AUFNAHMELISTE.pdf).
Eine separate [Wikimedia-Mischversion](WIKIMEDIA_VOKALE.md) verwendet
inzwischen 28 aus menschlichen Aufnahmen gewonnene Lautbausteine
einschließlich `ng`; sechs Konsonanten bleiben synthetisch.
Für die erste eigene Sprachaufnahme gibt es eine
[separate Wiedergabe-Testcart](../voice_recording_gl6000sl/README.md)
mit Gesamtaufnahme und einzelnen Schnitten, ohne TTS.

## Bedienung

Nach dem Start zum Beispiel eintippen und `ENTER` drücken:

```text
sag "hallo welt"
sag "dieser satz soll heute aus dem kleinen computer gesprochen werden"
```

Anführungszeichen sind optional: `sag hallo welt` geht ebenfalls.
Groß-/Kleinschreibung ist egal. Die Anführungszeichen sind auf der deutschen
Tastatur mit `SHIFT` + `2` erreichbar. `BACKSPACE` löscht das letzte
Zeichen, `ESC` leert die Eingabe. Während der Wiedergabe beenden `ESC` oder
`ENTER` die Ausgabe; `OFF` schaltet auch während der Berechnung oder
Wiedergabe ab. Nach dem Ende soll das Terminal automatisch wieder erscheinen.
Wenn die Wiedergabe nicht automatisch endet, mit `ESC` abbrechen.

Buchstaben, Umlaute und `ß` sowie Leerzeichen, `, . ! ? -` werden
angenommen. Ziffern werden **einzeln** gesprochen, `10` also als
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

Der aktuelle Linker-Build belegt 9.050 Bytes im `8020–BFBF`-Fenster;
7.238 Bytes bleiben dort für weitere Daten und Code. `_DATA` belegt
2.747 Bytes ab `C000`, inklusive Eingabe- und Sprachpuffer; der Build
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
