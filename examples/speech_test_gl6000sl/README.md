# GL6000SL Sound- und Speech-Testcartridge

Experimentelle 64-KiB-Cartridge für ein OneROM im **27C512-Modus**. Sie
stellt manuelle Einzeltests bereit; es gibt keine automatische Klangfolge,
keine zufälligen Portdaten und keine Dauerschleife.

## Auswahl

| Taste | Test | Datenquelle |
|---|---|---|
| `2` | kurzes „Bing“ | GL6000SL-ROM-Adresse `6D131`, 11 Bytes |
| `3` | Jingle | GL6000SL-ROM-Adresse `6D13B`, 146 Bytes |
| `4` | tiefer Ton | GL6000SL-ROM-Adresse `6D8A9`, 149 Bytes |
| `5` | mittlerer Ton | GL6000SL-ROM-Adresse `6D941`, 121 Bytes |
| `6` | hoher Ton | GL6000SL-ROM-Adresse `6D9BA`, 169 Bytes |
| `G` | neun deutsche Wortproben zum Vergleich | eSpeak-NG/TMS-Express |
| `W` | dieselben neun Wörter, neu encodiert | eSpeak-NG/Python Wizard |
| `P` | drei vollständige Sätze | eSpeak-NG/Python Wizard |
| `S` | Status von Port `10` anzeigen | Nur lesen; startet keinen Ton |

### Sätze

Im Menü `P` startet jede Taste genau eine vollständig codierte Satzprobe:

| Taste | Satz | Cart-Daten inklusive Präfix |
|---|---|---:|
| `1` | Stromnetz wird angegriffen, suche den Stromkasten | 649 Bytes |
| `2` | Wasserversorgung wird angegriffen, suche den Tümpel | 638 Bytes |
| `3` | Willkommen zu Noahs 9. Geburtstag | 506 Bytes |

Für die Aussprache wurde `9.` als **„neunten“** ausgeschrieben. Laut
Nutzerrückmeldung vom 25.12.2026 sind alle drei Sätze auf dem GL6000SL
verständlich: Satz 1 und 2 etwas zu schnell, Satz 3 sehr gut verständlich.
Die Wiedergabe startet nach Tastendruck; `ENTER` oder `ESC` beendet den Test,
`OFF` schaltet aus. Für jeden weiteren Satz einen neuen Test auswählen.

### Deutsche TMS-Wortproben

Im Untermenü `G` sind neun vollständige deutsche Wörter verfügbar:

| Taste | Wort | Gezielter Lautkontext (IPA laut eSpeak-NG) |
|---|---|---|
| `1` | JA | [jˈɑː] |
| `2` | DA | [dˈɑː] |
| `3` | NEIN | [nˈaɪn] |
| `4` | ICH | [ˈɪç] — ich-Laut |
| `5` | ACH | [ˈax] — ach-Laut |
| `6` | ÜBEN | [ˈyːbən] — langes ü |
| `7` | SCHÖN | [ʃˈøːn] — sch und ö |
| `8` | ZEIT | [tsˈaɪt] — z-Affrikate und ei |
| `9` | PFERD | [pfˈeːɾt] — pf-Anlaut |

Das sind **Wortproben**, keine isolierten Allophone oder Phoneme. Sie testen,
ob vom Encoder erzeugte deutsche Sprache samt ausgewählter Lautkontraste auf
dem GL verständlich wiedergegeben wird. Die Aussprache/IPA-Anzeige stammt aus
eSpeak-NG, nicht aus einer Messung am Sprachchip.

Die Samples wurden mit eSpeak-NG 1.51 in der Stimme `de` als WAV erzeugt und mit
[TMS-Express 2.0.2](https://github.com/tornupnegatives/TMS-Express/releases/tag/v2.0.2)
bei 22,5-ms-Fenstern als TMS5220-Bitstreams codiert. Der Cartridge-Generator
fügt jeweils die zwei für den GL verwendeten Nullbytes voran.
`german_tms_samples.h` enthält die erzeugten Bytes; die normale Cart kann
ohne eSpeak-NG oder TMS-Express gebaut werden. Zur Neugenerierung:

```sh
make -C examples/speech_test_gl6000sl generate-german-samples
```

Dafür müssen `espeak-ng` und `tmsexpress` im `PATH` sein. Die Encoder-Ausgabe
wurde mit dem vorhandenen Talkie-Parser auf einen gültigen Stopframe geprüft.
Das belegt das Bitstreamformat im lokalen Parser, nicht die Wiedergabequalität
oder elektrische Sicherheit auf echter Hardware. TMS-Express-Wörter bitte
einzeln testen und bei Knacken, Flackern oder Spannungseinbruch sofort
ausschalten.

### WAV-Dateien zum Vergleichen

* [eSpeak-Quellen](wav/) ([ZIP](speech-cart-deutsche-wavs.zip)): mit denselben
  Einstellungen neu erzeugt; ihre erneute Codierung stimmt bytegenau mit den
  Cartridge-LPC-Daten überein. Die ursprünglichen WAV-Zwischendateien waren
  nicht erhalten.
* [Decodierte Cart-Daten](wav-decodiert/)
  ([ZIP](speech-cart-decodiert-tms5220.zip)): mit ti_lpc als TMS5220
  decodiert, ohne die zwei GL-Präfixbytes.
* [Stille-Test](wav-decodiert-stille-test/)
  ([ZIP](speech-cart-decodiert-stille-test.zip)): PC-Hörvergleich, bei dem
  ausschließlich die auffälligen End-Frames durch Stille ersetzt wurden.
  Keine neue Cartridge und kein Hardwaretest.
* [QBoxPro-Eingaben](wav-qbox/) ([ZIP](speech-qbox-8000hz.zip)): die
  eSpeak-Wortproben als PCM-WAV mit 8 kHz, 16 Bit, Mono und DOS-kompatiblen
  Dateinamen; in QBoxPro selbst noch nicht getestet.
* [Python-Wizard-Hörproben](python-wizard-wav/)
  ([ZIP](python-wizard-hoerproben.zip)) und
  [zugehörige LPC-Daten](python-wizard-lpc/)
  ([ZIP](python-wizard-lpc.zip)): dieselben QBox-Eingabe-WAVs mit
  [python_wizard](https://github.com/ptwz/python_wizard) (Revision
  `add73eb`, TMS5220, `-S`, Standardparameter) encodiert und mit ti_lpc
  decodiert. Die letzten 200 ms der decodierten WAVs sind digital still.
* Satzproben: [8-kHz-Eingabe-WAVs](python-wizard-saetze-wav/),
  [LPC-Rohdaten](python-wizard-saetze-lpc/) und
  [am PC decodierte Hörproben](python-wizard-saetze-decoded/).

Die neue Cartridge spielt die Python-Wizard-Proben über `W` und die Tasten
`1`–`9` ab; `G` enthält weiterhin die bisherigen TMS-Express-Proben. Die
neun `W`-Wortproben funktionieren laut Nutzerrückmeldung vom **25.12.2026**
auf dem GL6000SL und sind recht gut verständlich. Dies bestätigt nicht
automatisch alle möglichen LPC-Daten. Die LPC-Dateien
enthalten nicht das zweibyteige GL-Präfix; der Cartridge-Generator
fügt es hinzu und entfernt alle Bits nach dem ersten Stop-Frame.
Python Wizard meldete bei digitaler Stille Rechenwarnungen
(`invalid value encountered in scalar divide`). Bei allen neun Eingaben
traten nicht-endliche Analysewerte nur in den jeweils zwölf letzten
Stille-Frames auf; deren encodierter Energieindex ist `0`. Bei den drei
Sätzen betraf das 17, 16 bzw. 12 Frames: überprüft wurden Null-Eingangsfenster
und Energieindex `0`. Das garantiert weder Klangqualität noch elektrische
Sicherheit.

### So wurden die Python-Wizard-Proben gebaut

1. **Text zu WAV:** `espeak-ng -v de -w wort.wav Ja` mit eSpeak-NG 1.51.
   Die ursprünglichen Wort-Zwischen-WAVs waren nicht mehr vorhanden und
   wurden mit denselben Einstellungen neu erzeugt. Die Satztexte stehen in
   [generate_wizard_sentences.py](tools/generate_wizard_sentences.py).
2. **8 kHz:** mit FFmpeg 6.1.1 zu Mono, PCM signed 16-bit little-endian und
   8.000 Hz konvertieren, ohne die Stille am Ende abzuschneiden:
   `ffmpeg -i wort.wav -map_metadata -1 -fflags +bitexact -flags:a +bitexact -ac 1 -ar 8000 -c:a pcm_s16le ausgabe.wav`.
3. **LPC:** [python_wizard](https://github.com/ptwz/python_wizard) Revision
   `add73ebf3c8fed306225dffd2e0229aee1a38e8f`, Python 3.14.2,
   NumPy 2.5.5 und SciPy 1.18.1. Aufruf:
   `python python_wizard -T tms5220 -S -f hex ausgabe.wav`.
   `-S` fügt einen Stop-Frame hinzu; die ausgegebenen Hexbytes wurden als
   binäre `.lpc`-Dateien gespeichert. Der Encoder erzeugt außerdem zusätzliche
   Bits nach dem Stop-Frame.
4. **Cart:** [generate_python_wizard_samples.py](tools/generate_python_wizard_samples.py)
   liest die LPC-Frames bis einschließlich des ersten Stop-Frames, verwirft
   nachfolgende Bits, füllt das letzte Byte mit Nullbits auf und setzt zwei
   `00`-Bytes voran. Die resultierenden Arrays stehen in
   [python_wizard_samples.h](python_wizard_samples.h). Die Wortproben wurden
   vor der Hardwarefreigabe auf diesem Weg gebaut.
5. **Hörkontrolle:** ti_lpc, Revision `41ea471`, als TMS5220 decodiert die
   LPC-Daten am PC zu 8-kHz-Mono-WAV. Das ist eine Software-Nachbildung,
   kein Beleg für identisches Verhalten des unbekannten GL-Sprachchips.

Zur vollständigen Neugenerierung der Sätze benötigt die aufrufende Python-
Umgebung NumPy und SciPy, außerdem `espeak-ng`, `ffmpeg` und einen separaten
Checkout der oben genannten Python-Wizard-Revision:

```sh
python tools/generate_wizard_sentences.py --wizard /pfad/zu/python_wizard/python_wizard
make -C examples/speech_test_gl6000sl generate-wizard-samples
```

Den ersten Befehl im Verzeichnis `examples/speech_test_gl6000sl` ausführen;
den zweiten vom Repository-Hauptverzeichnis. Für den normalen Cart-Build
genügen die bereits enthaltenen Daten und der generierte Header.
Zur Platzplanung und zu möglichen Wegen für eigene Eingaben siehe die
[TTS-Machbarkeitsstudie](../../info/gl6000sl_speech_lpc/TTS_MACHBARKEIT.md).
Ein erster, noch nicht hardwaregetesteter Eingabe-Prototyp steht als
[separate Terminal-TTS-Cart](../tts_gl6000sl/README.md) bereit.

Die [Untersuchung des Pfeifens](../../info/gl6000sl_speech_lpc/README.md#pfeifen-am-ende-der-deutschen-wortproben)
beschreibt die Tests und ihre Grenzen.

Die früheren englischen Talkie-Wörter und die daraus zusammengesetzten
Frame-Mischungen sind in dieser veröffentlichten Version wegen ungeklärter
Nutzungsrechte nicht enthalten. Auch die frühere „Affirmative“-Probe wurde
vorsichtshalber weggelassen, da ihre ursprünglichen Rechte nicht geklärt sind.
Die [früheren Hardwarebefunde](../../info/gl6000sl_speech_lpc/README.md)
bleiben dokumentiert. Die hier enthaltenen Wörter sind neu generierte
Ausgaben; die Werkzeuge eSpeak-NG und TMS-Express sind jeweils GPL-lizenziert
und werden weder mit der Cart verlinkt noch mitgeliefert.

Nach Start eines Wiedergabetests mit **ENTER**, **ESC** stoppen. Die
**OFF-Taste** schaltet über den bekannten GL6000SL-Poweroff-Pfad aus.
Jeder Versuch wird einzeln gestartet; bei ungewöhnlichem Knacken,
Displayflackern, Spannungseinbruch oder Hängen sofort ausschalten und den
Versuch nicht wiederholen.

## Erster Hardwarelauf

Nutzerrückmeldung vom 22.12.2026:

| Taste | Ergebnis |
|---|---|
| `1` frühere „Affirmative“-Probe | Verständlich hörbar; in dieser Cart nicht enthalten. |
| `2` Bing | Funktioniert. |
| `3` Jingle | Nichts hörbar. |
| `4` tiefer Ton | Ton mit metallischem Klirren am Ende. |
| `5` mittlerer Ton | Mittlerer Ton hörbar. |
| `6` hoher Ton | Rauschen mit Knacksen am Ende. |

Jeder Test wurde zweimal ausgeführt. Die dazugehörige Audioaufnahme enthält
auch die Klicks der Tastatur.

Bei den späteren deutschen eSpeak-NG-/TMS-Express-Proben waren laut
Nutzerrückmeldung vom 23.12.2026 Teile verständlich, am Ende aber häufig
ein metallisches Knacksen zu hören. Welche Wörter betroffen sind und wodurch
das Knacksen entsteht, ist noch ungeklärt. Bei auffälligen Geräuschen,
Displayflackern oder Spannungseinbruch nicht weiter testen.
Die [Sprachtest-Notiz](../../info/gl6000sl_speech_lpc/README.md#prestige-handbuch-und-lokal-vorhandenes-elite-rom)
dokumentiert außerdem die Untersuchung der Prestige-ROMs und des BASIC-Befehls
`VOICE`.

Damit ist die Wiedergabe einer vorcodierten TMS-kompatiblen Sprachprobe
auf diesem Gerät praktisch nachgewiesen; das ist kein Text-to-Speech.
Die Klangprobleme bei `4` und `6` sind nicht als Zeichen
einer erfolgreichen oder sicheren Tonerzeugung zu werten; diese Proben
vorerst nicht wiederholen.

## Technischer Ansatz und Grenzen

Die Cartridge verwendet für alle Wiedergabetests den Speech-NMI der
Originalfirmware und die Ports `10/11`. Sie setzt die Zeiger bei `F981/F983`
und nutzt ein **inklusives Endbyte** (`start + Länge - 1`). Die neuen
deutschen Wortproben liegen im Cartridge-ROM. Die fünf ROM-Sounds werden über das
interne Bankfenster `4000–7FFF` angesprochen; dafür wird Port `51` während
des Tests auf `1B` gesetzt und danach der vorherige Wert wiederhergestellt.
Diese Bankzuordnung folgt dem analysierten ROM-/MAME-Modell und ist auf
echter Hardware noch zu bestätigen.

Die Ausgabe identifiziert weder den exakten Sprachchip noch belegt sie
Text-to-Speech oder eine Silbenliste. Die internen ROM-Schnipsel sind bekannte
Sound-/Ton-Kandidaten, keine verifizierten Sprachassets; sie werden vom Gerät
gelesen und sind nicht im Cartridge-Image enthalten.

Der `S`-Test liest ausschließlich Port `10`. Die Testauswahl schreibt keine
anderen Sound-I/O-Ports als `10/11` und beim internen ROM-Sound `51`.
Display und Tastatur verwenden zusätzlich wie üblich die Ports `30–3F`
bzw. `40–42`. Während der Test läuft,
überschreibt die Cartridge vorübergehend die dokumentierten NMI-Variablen
`F97A`, `F97E`, `F981` und `F983` und stellt sie nach dem Abbruch zurück.
Eine bereits laufende Sprachwiedergabe wird nicht übernommen: ist
`F97A` beim Start ungleich null, wird der Test abgelehnt.

## Auf echter Hardware

1. Vor dem Flashen den bisherigen OneROM-Inhalt und die Einstellungen sichern.
   Die BIN ist ein vollständiges **65.536-Byte-ROM-Image**, keine Firmware.
2. Den GL6000SL ausschalten, dann das Image mit OneROM auf **27C512** laden
   und die Cartridge einsetzen. Nicht im eingeschalteten Zustand wechseln.
3. Die deutschen Wortproben über `G` und `1–9` einzeln testen; mit ENTER oder
   ESC endet der jeweilige Versuch, OFF schaltet aus. Für die neuen
   Python-Wizard-Wörter `W` und `1–9`, für die Sätze `P` und `1–3` wählen.
   Die alten ROM-Sounds `2–6` sind
   weiterhin auswählbar; `4` und `6` wegen früherer Störgeräusche vorerst
   nicht wiederholen.
4. Bei Brownout-Anzeichen sofort ausschalten und den Test nicht wiederholen.
   Wenn der Bildschirm nach dem Einschalten leer bleibt, Gerät ausschalten
   und die vorherige OneROM-Konfiguration wiederherstellen.

Die Firmware-/MAME-Analyse und die Warnung vor hohem Strombedarf und
Brownouts stehen in der [ROM-Analyse](../../info/gl6000sl_rom_analyse/README.md).
Auch mit den begrenzten Proben ist ein Brownout nicht ausgeschlossen. Ein
stabiler, strombegrenzter Versorgungsaufbau und eine erreichbare Möglichkeit,
das Gerät auszuschalten, bleiben Voraussetzung. Ein MAME-Smoke-Test bestätigt
nur, dass das Image im Emulator startet; MAME emuliert hier keine Audioausgabe.

## Bauen und prüfen

```sh
make -C examples/speech_test_gl6000sl cart
make -C examples/speech_test_gl6000sl check
```

Der Build erzeugt `out/gl6000sl-sound-speech.bin` sowie eine identische
zeitgestempelte Datei `out/gl6000sl-sound-speech-<UTC-Zeit>.bin`. Beide
Images sind 65.536 Bytes groß und verwenden die größere 6×8-Schrift; die
zeitgestempelten Images bleiben erhalten. `make check` benötigt zusätzlich das Python-Paket
`z80==1.2.0`; die Tests prüfen Image, LPC-Präfix, Menüpfade, ROM-Bankzugriff,
Satzdaten und -auswahl, den inklusiven Endzeiger, Status-Leseweg und
OFF-Abbruch im Z80-Modell. Sie
ersetzen keinen Test auf echter Hardware.
