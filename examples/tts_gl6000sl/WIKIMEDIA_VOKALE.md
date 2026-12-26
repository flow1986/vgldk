# TTS-Vergleich mit menschlich gesprochenen Lauten

Wikimedia Commons bietet tatsächlich menschlich eingesprochene IPA-Laute
zum Download an. Diese **experimentelle Mischversion** hat 34 Bausteine:
28 aus menschlichen Aufnahmen und sechs synthetische. Menschlich sind
`A E I O U AE OE UE SCHWA EI AU EU F H J L M N R S SH V Z TS TSH CH ACH NG`.
`V` steht für deutsches `w`, `Z` für stimmhaftes `s`, `TS` für `z`,
`TSH` für `tsch`. Die sechs Laute `B D G K P T` stammen weiterhin aus
eSpeak-NG/Python Wizard; sie konnten aus den betrachteten Silben nicht
hinreichend zuverlässig als kurze Einzelbausteine isoliert werden.

Der neue `NG`-Baustein ersetzt in dieser Mischversion die bisherige
Näherung `N` + `G`; die ursprüngliche synthetische Cart behält diese
Näherung. Die Commons-Aufnahmen sind allgemeine IPA-Beispiele und einzelne
deutsche Wörter, keine durchgehend von einer Person eingesprochene deutsche
TTS-Bibliothek. `E` und `AE` verwenden denselben offenen e-Laut. Die
Schnitte wurden anhand von Wellenform und Spektrogramm ausgewählt, aber
**nicht durch Abhören oder phonetische Begutachtung bestätigt**. Besonders
bei kurzen Verschlusslauten, Affrikaten, Übergängen und Doppellauten können
Vokalreste oder wichtige Lautanteile fehlen. Die LPC-Codierung verändert
die Laute zusätzlich. Ob diese Version verständlicher ist, ist offen.
Die [Aufnahmeliste](AUFNAHMELISTE.md) bleibt deshalb nützlich.

## Ausprobieren

Die [neue 64-KiB-Cart](out/gl6000sl-tts-human-20261226-091704-995772Z.bin)
ist für OneROM im **27C512-Modus** gedacht. Nach dem Start zeigt sie
`MENSCH LAUTE`. Die Bedienung ist ansonsten wie bei
der [bisherigen TTS-Cart](README.md):

```text
sag "hallo welt"
sag "dieser satz soll heute aus dem kleinen computer gesprochen werden"
```

Diese Cart ist **noch nicht auf dem GL getestet**. Bitte zuerst kurze
Wörter einzeln ausprobieren; `ESC` oder `ENTER` stoppt die Wiedergabe,
`OFF` schaltet ab. Bei Knacken, Displayflackern, Spannungseinbruch oder
Hängen sofort ausschalten und den Versuch nicht wiederholen. Die gemischten
Stimmen, harten Übergänge und näherungsweisen Lautregeln können auch
schlechter klingen als die ursprüngliche Cart – Verständlichkeit und
elektrische Sicherheit sind nicht durch die Tests belegt.

Die WAVs wurden aus den tatsächlich im Z80-Emulator erzeugten
LPC-Streams mit ti_lpc (`tms5220`, Revision `41ea471`) decodiert:

* [Hallo Welt](hoerproben-mensch-erweitert/hallo-welt.wav)
* [Zehn-Wort-Satz](hoerproben-mensch-erweitert/zehn-woerter.wav)
* [Singen gehen – NG](hoerproben-mensch-erweitert/ng-vergleich.wav)

Es sind PC-Hörproben, keine Aufnahme vom GL. Das Zehn-Wort-Beispiel belegt
2.425 Bytes des 2.560-Byte-RAM-Puffers; andere Texte können zu lang sein.
Im Z80-Test wurden Eingabe, Puffergrenzen und die Byteübertragung des
Beispiels durch die Original-Firmware-NMI überprüft.

Die [ältere Vokal-Mischcart](out/gl6000sl-tts-human-20261226-090613-081037Z.bin)
und ihre [früheren Hörproben](hoerproben-mensch/) bleiben für den Vergleich
erhalten. Deren Anzeige lautet `MENSCH VOKALE`.

## Herkunft und Lizenz

Die Originaldateien stehen lokal unter [`wikimedia-vokale/`](wikimedia-vokale/)
und [`wikimedia-laute/`](wikimedia-laute/) und stammen von Wikimedia Commons.
Die Urheber sind auf den verlinkten Dateiseiten genannt. Alle hier
verwendeten Tonaufnahmen stehen unter
[Creative Commons Namensnennung – Weitergabe unter gleichen Bedingungen
3.0 Unported (CC BY-SA 3.0)](https://creativecommons.org/licenses/by-sa/3.0/).
Die abgeleiteten LPC-Tondaten in `tts_units_human.h`, ihre Audio-Hörproben
und die in der Cart enthaltenen menschlichen Tondaten werden ebenfalls
unter CC BY-SA 3.0 bereitgestellt. Der Programmcode verbleibt unter seiner
bestehenden Projektlizenz; die Cart enthält Programmcode und diese
separat gekennzeichneten Tondaten.

### Ursprüngliche Vokale

| Baustein | Lokale Datei | Quelle und Urheber | SHA-1 der Quelldatei |
|---|---|---|---|
| A | `a.ogg` | [Open front unrounded vowel](https://commons.wikimedia.org/wiki/File:Open_front_unrounded_vowel.ogg), Denelson83 | `ee33026172662d8e770c2965cc0958938cbec25e` |
| E, AE | `e.ogg` | [Open-mid front unrounded vowel](https://commons.wikimedia.org/wiki/File:Open-mid_front_unrounded_vowel.ogg), Denelson83, Version vom 20.07.2005 ([Archivkopie](https://upload.wikimedia.org/wikipedia/commons/archive/7/71/20110514201025%21Open-mid_front_unrounded_vowel.ogg)) | `2072ac51e95391966ef83de9f5c579d774e30df9` |
| I | `i.ogg` | [Close front unrounded vowel](https://commons.wikimedia.org/wiki/File:Close_front_unrounded_vowel.ogg), Denelson83 | `b474c0a364f4d3f7830df7cab1887ef3b9205d6e` |
| O | `o.ogg` | [Close-mid back rounded vowel](https://commons.wikimedia.org/wiki/File:Close-mid_back_rounded_vowel.ogg), Denelson83 | `6e648d7e4aaa94eb9332d5b92e2e9f802213c494` |
| U | `u.ogg` | [Close back rounded vowel](https://commons.wikimedia.org/wiki/File:Close_back_rounded_vowel.ogg), Denelson83 | `ec885fb9088c69e0ceed6c41cec7deb86dce4275` |
| OE | `oe.ogg` | [Open-mid front rounded vowel](https://commons.wikimedia.org/wiki/File:Open-mid_front_rounded_vowel.ogg), JøMa | `2ec2bb7ad1e0d1f7ef41cc383ae0c346f1e84de3` |
| UE | `ue.ogg` | [Close front rounded vowel](https://commons.wikimedia.org/wiki/File:Close_front_rounded_vowel.ogg), Denelson83 | `1be48b361894a9e7a5524c8d25102dc26468ff3e` |
| SCHWA | `schwa.ogg` | [Mid-central vowel](https://commons.wikimedia.org/wiki/File:Mid-central_vowel.ogg), Denelson83 | `b46666835bad941e68d73fbf59a6134f9bf1a244` |

Die E-Datei ist bewusst anhand ihres Hashes als ältere Version identifiziert:
Beim Abruf lieferte der Medienserver diese Version, während die Commons-API
eine spätere Version als aktuell meldete. Die aktuelle Dateiseite beschreibt
einen anderen Sprecher; maßgeblich für unsere Datei ist die verlinkte
Historienversion.

### Weitere Laute

Lokale Dateien heißen wie der Baustein, zum Beispiel `wikimedia-laute/F.ogg`;
`TS.ogg` enthält die unverändert übernommene `.oga`-Quelldatei. Alle
Prüfsummen wurden mit den zum Abruf aktuellen Commons-Dateiversionen
verglichen. Die Werte in Millisekunden sind die festen, anhand der
Wellenform/Spektren ausgewählten Ausschnittsgrenzen. `EI`, `AU` und `EU`
stammen aus den deutschen Wörtern „eins“, „Haus“ und „heute“; die übrigen
Quellen sind IPA-Beispiele, teilweise mit umgebendem `a`.

| Baustein | Original auf Commons | Urheber | Ausschnitt (ms) | SHA-1 |
|---|---|---|---|---|
| EI | [De-eins.ogg](https://commons.wikimedia.org/wiki/File:De-eins.ogg) | joni | 20–200 | `5c728d3b837c39d08e4add9ed050667f8e751a47` |
| AU | [De-Haus.ogg](https://commons.wikimedia.org/wiki/File:De-Haus.ogg) | Kampy | 215–410 | `8053f6ae13cc499a70e93a36e3a293f3b9673e2c` |
| EU | [De-heute.ogg](https://commons.wikimedia.org/wiki/File:De-heute.ogg) | Kampy | 55–245 | `abd9c64489f3948b44c5f0b8aabe259374c5b1f3` |
| F | [Voiceless labiodental fricative](https://commons.wikimedia.org/wiki/File:Voiceless_labiodental_fricative.ogg) | Peter Isotalo | 190–450 | `ee060dc62b68ac348f87ab6afb511460855226b3` |
| H | [Voiceless glottal fricative](https://commons.wikimedia.org/wiki/File:Voiceless_glottal_fricative.ogg) | Peter Isotalo | 220–430 | `82a56b02f8411629dcee4a61b5b2fb88cf41dc75` |
| J | [Palatal approximant](https://commons.wikimedia.org/wiki/File:Palatal_approximant.ogg) | Peter Isotalo | 240–430 | `f9a1154118babeb39f1bd63785b5259a11431b0b` |
| L | [Alveolar lateral approximant](https://commons.wikimedia.org/wiki/File:Alveolar_lateral_approximant.ogg) | Peter Isotalo | 240–480 | `c72c45678fbca0aca52b98fed9b1977b648de3b9` |
| M | [Bilabial nasal](https://commons.wikimedia.org/wiki/File:Bilabial_nasal.ogg) | Peter Isotalo | 220–390 | `9aa284e454f590dd1cce25dbd4da61faef2f1af7` |
| N | [Alveolar nasal](https://commons.wikimedia.org/wiki/File:Alveolar_nasal.ogg) | Peter Isotalo | 250–480 | `086d166308ec025f1c92de3021f54bc2d80562fc` |
| R | [Voiced uvular fricative](https://commons.wikimedia.org/wiki/File:Voiced_uvular_fricative.ogg) | Peter Isotalo | 260–430 | `31d014e861e78c2c7b95352c15ef6b877d49dfda` |
| S | [Voiceless alveolar sibilant](https://commons.wikimedia.org/wiki/File:Voiceless_alveolar_sibilant.ogg) | Peter Isotalo | 240–440 | `92d215b4003a0184eded8b5ce8b96083a546386d` |
| SH | [Voiceless palato-alveolar sibilant](https://commons.wikimedia.org/wiki/File:Voiceless_palato-alveolar_sibilant.ogg) | Peter Isotalo | 200–450 | `5c23db9bb769b91ba24fb952bbbb01bc338ac206` |
| V | [Voiced labiodental fricative](https://commons.wikimedia.org/wiki/File:Voiced_labiodental_fricative.ogg) | Peter Isotalo | 260–460 | `317301036b1d806633252ca25045dcb201409c98` |
| Z | [Voiced alveolar sibilant](https://commons.wikimedia.org/wiki/File:Voiced_alveolar_sibilant.ogg) | Peter Isotalo | 230–430 | `aa501c317e153a943b6bba1c41e3e7fd92edc956` |
| TS | [Voiceless alveolar sibilant affricate](https://commons.wikimedia.org/wiki/File:Voiceless_alveolar_sibilant_affricate.oga) | Peter Isotalo | 340–480 | `a68c6f601d29c736f010acb187643e23758b2eb2` |
| TSH | [Voiceless palato-alveolar affricate](https://commons.wikimedia.org/wiki/File:Voiceless_palato-alveolar_affricate.ogg) | Peter Isotalo | 200–340 | `d6d7ff4b51d6de90994dd1fe0e50c6af7c7e7c54` |
| CH | [Voiceless palatal fricative](https://commons.wikimedia.org/wiki/File:Voiceless_palatal_fricative.ogg) | Peter Isotalo | 320–600 | `a02ccfcd373caf0f5e41595e8d7c2c73cae84e26` |
| ACH | [Voiceless velar fricative](https://commons.wikimedia.org/wiki/File:Voiceless_velar_fricative.ogg) | Peter Isotalo | 45–265 | `b03bd6116613b536f386fb53d51491a72d38db28` |
| NG | [Velar nasal](https://commons.wikimedia.org/wiki/File:Velar_nasal.ogg) | Peter Isotalo | 220–380 | `2a61afbbfddff3ee4c9caf9827bd0829dd7b44de` |

## Verarbeitung und Build

[generate_human_units.py](tools/generate_human_units.py) wandelt jede
Quelle mit FFmpeg 6.1.1 zu 8-kHz-/16-Bit-Mono-PCM. Bei den ursprünglichen
Vokalen wählt er automatisiert das energiereichste 200-ms-Fenster (Schwa:
150 ms), mit maximal dreifacher Verstärkung. Bei den weiteren Lauten verwendet
er die oben angegebenen festen Zeitfenster und skaliert auf 16.000
Spitzenwert; leise Aufnahmen werden entsprechend stärker verstärkt.
Alle Ausschnitte werden 10 ms ein- und ausgeblendet. Um
Encoder-Randbedingungen zu reduzieren, kommen je 100 ms digitale Stille
vor und nach dem Ausschnitt hinzu. Python Wizard, Revision
`add73ebf3c8fed306225dffd2e0229aee1a38e8f`, codiert mit
`-T tms5220 -S -f hex`. Führende und abschließende Null-Energieframes sowie
der Stop-Frame werden für die Zusammensetzung entfernt. Ein vollständiger
Anfangs-Koeffizientenframe wird überprüft. Die Ausschnitte sind klanglich
nicht am Gerät bestätigt.

Der Encoder meldet bei Stille `invalid value encountered in scalar divide`;
die Warnung wird angezeigt. Ein syntaktisch gültiger LPC-Strom garantiert
weder Klang noch Sicherheit. Die menschlichen Quellen wurden zugeschnitten,
im Pegel verändert, überblendet, neu codiert und mit synthetischen
Bausteinen kombiniert.

```sh
make -C examples/tts_gl6000sl generate-human-units \
  PYTHON=/pfad/zur/venv/bin/python \
  WIZARD=/pfad/zu/python_wizard/python_wizard
make -C examples/tts_gl6000sl check-human
```

Der normale Cart-Build benötigt nur den generierten Header, SDCC/SDAS und
Python 3; die Generierung benötigt außerdem FFmpeg, NumPy, SciPy und den
angegebenen Python-Wizard-Checkout. Der optionale
`GL6000SL_ROM=/pfad/zu/gl6000sl.zip`-Test ist in der
[Hauptanleitung](README.md#bauen-und-prüfen) beschrieben.
