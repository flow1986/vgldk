# TTS-Vergleich mit menschlich gesprochenen Vokalen

Wikimedia Commons bietet tatsächlich menschlich eingesprochene IPA-Laute
zum Download an. Diese **experimentelle Mischversion** ersetzt neun der
33 TTS-Bausteine durch Aufnahmen von Menschen: `A`, `E`, `I`, `O`, `U`,
`AE`, `OE`, `UE` und `SCHWA`. Die anderen 24 Bausteine einschließlich
Konsonanten und Doppellaute stammen unverändert aus eSpeak-NG/Python Wizard.
Es ist **keine vollständig menschliche Stimme**.

Die Commons-Aufnahmen sind allgemeine IPA-Beispiele, keine durchgehend von
einer Person eingesprochene deutsche TTS-Bibliothek. `E` und `AE` verwenden
denselben offenen e-Laut. Manche Commons-Konsonanten enthalten umgebende
Vokale, etwa „afa“ oder „aça“: sie wurden nicht ungeprüft als einzelne
Konsonanten übernommen. Für einen vollständigen menschlichen Satz sind
passende Aufnahmen und Schnittpunkte noch offen. Die ursprüngliche
[Aufnahmeliste](AUFNAHMELISTE.md) bleibt daher nützlich.

## Ausprobieren

Die separate 64-KiB-Cart ist für OneROM im **27C512-Modus** gedacht. Nach
dem Start zeigt sie `MENSCH VOKALE`. Die Bedienung ist ansonsten wie bei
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

Die zwei WAVs wurden aus den tatsächlich im Z80-Emulator erzeugten
LPC-Streams mit ti_lpc (`tms5220`, Revision `41ea471`) decodiert:

* [Hallo Welt](hoerproben-mensch/hallo-welt.wav)
* [Zehn-Wort-Satz](hoerproben-mensch/zehn-woerter.wav)

Es sind PC-Hörproben, keine Aufnahme vom GL. Das Zehn-Wort-Beispiel belegt
1.606 Bytes des 2.560-Byte-RAM-Puffers; andere Texte können zu lang sein.
Im Z80-Test wurden Eingabe, Puffergrenzen und die Byteübertragung des
Beispiels durch die Original-Firmware-NMI überprüft.

## Herkunft und Lizenz

Die folgenden Originaldateien stehen lokal unter
[`wikimedia-vokale/`](wikimedia-vokale/) und stammen von Wikimedia Commons.
Die Urheber sind auf den verlinkten Dateiseiten genannt. Alle hier
verwendeten Tonaufnahmen stehen unter
[Creative Commons Namensnennung – Weitergabe unter gleichen Bedingungen
3.0 Unported (CC BY-SA 3.0)](https://creativecommons.org/licenses/by-sa/3.0/).
Die abgeleiteten LPC-Tondaten in `tts_units_human.h`, ihre Audio-Hörproben
und die in der Cart enthaltenen menschlichen Tondaten werden ebenfalls
unter CC BY-SA 3.0 bereitgestellt. Der Programmcode verbleibt unter seiner
bestehenden Projektlizenz; die Cart enthält Programmcode und diese
separat gekennzeichneten Tondaten.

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

## Verarbeitung und Build

[generate_human_units.py](tools/generate_human_units.py) wandelt jede
Quelle mit FFmpeg 6.1.1 zu 8-kHz-/16-Bit-Mono-PCM, wählt automatisiert
das energiereichste 200-ms-Fenster (Schwa: 150 ms), begrenzt den Pegel
und blendet die ersten und letzten 10 ms ein beziehungsweise aus. Um
Encoder-Randbedingungen zu reduzieren, kommen je 100 ms digitale Stille
vor und nach dem Ausschnitt hinzu. Python Wizard, Revision
`add73ebf3c8fed306225dffd2e0229aee1a38e8f`, codiert mit
`-T tms5220 -S -f hex`. Führende und abschließende Null-Energieframes sowie
der Stop-Frame werden für die Zusammensetzung entfernt. Ein vollständiger
Anfangs-Koeffizientenframe wird überprüft. Die Auswahl der Ausschnitte ist
automatisch und klanglich nicht am Gerät bestätigt.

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
