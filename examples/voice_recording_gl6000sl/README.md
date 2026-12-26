# GL6000SL: Testcartridge mit eigener Sprachaufnahme

Diese separate 64-KiB-Cartridge spielt **vorgefertigte Aufnahmen** ab; sie
enthält keine Texteingabe und kein TTS. Sie prüft, wie eine eigene menschliche
Stimme nach der LPC-Codierung auf dem GL klingt und ob die ausgewählten
Schnitte passen.

[Cartridge-BIN](out/gl6000sl-eigene-stimme-20261226-122355-634259Z.bin)
für OneROM im **27C512-Modus**. Vor dem Flashen den bisherigen Inhalt sichern;
Cart nur bei ausgeschaltetem GL einsetzen.

## Bedienung

* Im Hauptmenü **1**: die ganze Aufnahme samt Pausen und Wiederholungen.
* Im Hauptmenü **2**: das Schnittmenü öffnen und dort die Nummer wählen:

| Taste | Abschnitt | Zeit im Original | PC-Hörprobe |
|---|---|---|---|
| 1 | Hallo Welt | 0,00–4,12 s | [hallo_welt.wav](hoerproben/hallo_welt.wav) |
| 2 | Ja / Nein | 4,12–8,00 s | [ja_nein.wav](hoerproben/ja_nein.wav) |
| 3 | Zehn Wörter | 8,00–12,40 s | [zehn_woerter.wav](hoerproben/zehn_woerter.wav) |
| 4 | Stromnetz | 12,40–15,70 s | [stromnetz.wav](hoerproben/stromnetz.wav) |
| 5 | Wasser | 15,70–18,20 s | [wasser.wav](hoerproben/wasser.wav) |
| 6 | Geburtstag | 18,20–21,54 s | [geburtstag.wav](hoerproben/geburtstag.wav) |

Die Abschnitte enthalten jeweils beide Wiederholungen. Die Schnittgrenzen
liegen in Sprechpausen. Die Bezeichnungen wurden zusätzlich mit lokaler
Spracherkennung abgeschätzt, nicht durch eigenes Abhören bestätigt. Nach deren
Ergebnis enthält die Aufnahme die genannten Stichwörter, nicht die langen
ausgeschriebenen Beispielsätze. Bitte beim Hören prüfen, ob die Zuordnung
stimmt und kein Anfang oder Ende abgeschnitten ist.

**ENTER** oder **ESC** stoppt die Wiedergabe; im Schnittmenü führt die Taste
zurück. **OFF** schaltet aus. Die Wiedergabe soll nach dem Ende automatisch
ins jeweilige Menü zurückkehren.

## Hardware-Rückmeldung und nächste Schritte

**Test am 26.12.2026:** Laut Nutzerrückmeldung war alles verständlich;
besonders am Anfang und Ende gab es jedoch leichtes Knacksen sowie ein
Geräusch, das sich nach Obertönen anhörte. Eine genaue Zuordnung zu einzelnen
Schnitten oder zur Gesamtaufnahme liegt nicht vor. Die Ursache ist offen:
Aufnahme, LPC-Codierung, Übergänge, Wiedergabeablauf und Sprachhardware sind
mögliche Einflussfaktoren. Die Rückmeldung belegt keine elektrische Sicherheit.

Die Originalaufnahme hat einen gemessenen Spitzenpegel von **−0,5 dBFS**
(FFmpeg `volumedetect`) und liegt damit nahe an der Aussteuerungsgrenze; das
beweist weder Übersteuerung noch einen Zusammenhang mit dem Knacksen.
Der nächste geplante Vergleich verwendet zunächst einige **etwas leiser und
einzeln aufgenommene Proben**, mit Stille davor und danach. Einzeldateien
erleichtern das Schneiden, garantieren aber keine störungsfreie Wiedergabe.
Auch eine KI-Stimme garantiert weder weniger Artefakte noch natürlich
ausgesprochene Einzellaute.

Wegen des beobachteten Knacksens **vorerst nicht erneut am Gerät testen**,
bis die Ursache genauer untersucht wurde. Bei ungewöhnlichem Knacken,
Displayflackern, Spannungseinbruch oder Hängen sofort ausschalten und den
Versuch nicht wiederholen. Emulator und PC-Hörprobe belegen weder
Klangqualität noch elektrische Sicherheit.

## Aufnahme, Lizenz und Hörvergleich

Die unveränderte hochgeladene Datei wurde als
[saetze_eigene_stimme_original.wav](saetze_eigene_stimme_original.wav)
gespeichert: 21,54 Sekunden, Mono, 48 kHz, 16 Bit PCM. SHA-256:
`da67a5297410048a7c25f9530c1dcdc51f39cb6aeba4f49796fe88f4cbd93b0c`.

Der Sprecher hat die freie Weitergabe seiner Sprachsamples ohne
Namensnennung erlaubt. Die Originalaufnahme und daraus hier erzeugte
Audioaufnahmen und LPC-Tondaten stehen unter
[CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/); der Programmcode
behält die Projektlizenz. Die Cartridge enthält Programmcode und Tondaten.

[PC-Hörprobe der gesamten Cart-Aufnahme](hoerproben/gesamt.wav): aus den
Cart-LPC-Daten ohne die zwei GL-Präfixbytes mit ti_lpc Revision `41ea471`
als TMS5220 decodiert, 8 kHz, 16 Bit, Mono. Die sechs weiteren Hörproben
entstehen auf dieselbe Weise. Sie sind **keine Aufnahmen des GL**.

## Verarbeitung und Tests

1. FFmpeg 6.1.1 konvertiert die ganze Quelldatei ohne Normalisierung zu
   8 kHz, Mono, 16 Bit PCM. Die sechs Schnitte werden anschließend an den
   oben angegebenen Zeitpunkten gebildet; die Gesamtaufnahme bleibt ganz.
2. Python Wizard Revision `add73ebf3c8fed306225dffd2e0229aee1a38e8f`
   codiert jede Aufnahme mit `-T tms5220 -S -f hex` (NumPy 2.5.5,
   SciPy 1.18.1). Die Encoderausgabe wird bis zum ersten Stop-Frame
   geprüft; unmittelbar davor werden 32 Stille-Frames ergänzt und zwei
   GL-Präfixbytes vorangestellt.
3. Die Cart nutzt den vorhandenen Speech-NMI und Ports `10/11`. Sie lehnt
   einen belegten Speech-NMI ab und stellt die verwendeten NMI-Variablen
   nach dem Ende wieder her. Ein nicht bereiter Port wird angezeigt.

```sh
make -C examples/voice_recording_gl6000sl generate \
  PYTHON=/pfad/zur/venv/bin/python \
  WIZARD=/pfad/zu/python_wizard/python_wizard
GL6000SL_ROM=/pfad/zu/gl6000sl.zip make -C examples/voice_recording_gl6000sl check
```

Zur Erzeugung sind FFmpeg, NumPy, SciPy und Python Wizard nötig; der
gewöhnliche Cart-Build verwendet den generierten Header und benötigt SDCC,
SDAS sowie Python 3. Die Tests benötigen außerdem das Python-Modul `z80`.
Ohne `GL6000SL_ROM` entfällt der optionale Original-Firmware-NMI-Test. Die
Tests prüfen alle sieben Menüpfade, LPC-Frames, Stopp/OFF, NMI-Belegung und
die bytegenaue Übertragung der Gesamtaufnahme durch die Original-Firmware.
