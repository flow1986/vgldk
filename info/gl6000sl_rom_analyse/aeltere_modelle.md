# GL2000, GL4000, GL4004 und Genio 2000: Firmwarevergleich

Diese Untersuchung ergänzt die [6000SL-/Prestige-Analyse](README.md).
Sie betrifft nur die identifizierten Dumps. ROM-ZIPs und Firmwarebytes werden
nicht veröffentlicht. Hexadezimalzahlen haben das Präfix `0x`; Banknummern
sind nullbasiert. **ROM-Befund** bezeichnet untersuchten Code oder Dumpinhalt,
**MAME** eine Emulatorbeobachtung, **Hardware** eine vom jeweiligen Autor am
genannten Gerät gemachte Messung. Diese Kategorien sind nicht austauschbar.

## Identifikation und Verwandtschaft

| Modell | ZIP-Mitglied | Größe | CRC32 | SHA-1 |
|---|---|---:|---|---|
| GL2000 | `lh532hez_9416_d.bin` | 262144 | `532f219e` | `4044f0cf098087af4cc9d1b2a80c3c9ec06f154e` |
| GL4000 | `27-5480-00` | 262144 | `8de047d3` | `bb1d869954773bb7b8b51caa54531015d6b751ec` |
| GL4004 | `27-5762-00.u2` | 524288 | `fb242f0f` | `aae1beeb94873e29920726ad35475641d9f1e94e` |
| Genio 2000 Spanien | `27-5575-00` im inneren `genio2000.zip` | 131072 | `7a9d7b8a` | `76e41bc3b19f3f0c0ae4605257ba4ee9d812659f` |

Die drei deutschen ZIPs bestanden den Integritätstest; Größen und Prüfsummen stimmen
mit den MAME-Definitionen überein. Alle 16-KiB-Seiten innerhalb jedes Dumps
sind unterschiedlich: 16, 16 und 32. Beim Bytevergleich **ganzer** Seiten
sind die Seiten 8–13 in allen drei Dumps identisch; beim GL4000 und GL4004
zusätzlich 2–4 sowie GL4000-Seite 1 und GL4004-Seite 16. Kein identischer
vollständiger 16-KiB-Block wurde zwischen diesen drei und dem untersuchten
GL6000SL gefunden. Das zeigt gemeinsame Inhalte, keine identische Hardware.

MAME 0.264 startet alle drei headless; seine Audits melden „best available“.
Die separate LCD-Zeichensatzdatei `hd44780_a00.bin` ist dort `BAD_DUMP` /
`NEEDS REDUMP`, nicht die jeweilige Hauptfirmware. Außerdem sind diese
Gerätemodelle als `MACHINE_NOT_WORKING` gekennzeichnet: Ein kurzer Start ist
kein Nachweis funktionierender Geräte.

## Cartridge-Erkennung: direkt im ROM und in MAME geprüft

Bei allen vier Dumps befindet sich die untersuchte Routine in der ersten
16-KiB-Seite; daher ist ihre CPU-Adresse hier gleich dem Datei-Offset:

| Modell | Cartridge auf Port `0x03` | Prüfbeginn `0x8000` | Sprung |
|---|---:|---:|---:|
| GL2000 | `0x156A` | `0x156F` | `0x158A` |
| GL4000 | `0x0F40` | `0x0F45` | `0x0F60` |
| GL4004 | `0x0F40` | `0x0F45` | `0x0F60` |
| Genio 2000 | `0x1010` | `0x1015` | `0x1030` |

Der Code sichert den vorherigen Portwert aus RAM `0xDFF3`, schreibt
`0x80` an Port `0x03` und prüft bei `0x8000` die vier Bytes
`55 AA 59 45`. Bei Übereinstimmung springt er nach `0x8004`. Andernfalls
stellt er den gesicherten Portwert wieder her und bootet weiter.
Das ist ein *beobachteter Startpfad*, keine vollständige Spezifikation
sämtlicher Cartridge-Typen.

Ein selbst erzeugtes 16-KiB-Testmodul schreibt `0x5A` nach RAM `0xC123`
und hält dann in einer Schleife. Mit gültiger Signatur erreichten alle drei
MAME-Modelle `PC=0x8009` und `marker=0x5A`; mit verändertem letztem
Signaturbyte blieb `marker=0x00`, und Port `0x03` wurde auf `0x00`
zurückgestellt. Die MAME-Taps zeigten den PC **nach** dem I/O-Befehl, also
z. B. `0x0F42` für das `OUT` bei `0x0F40`. Der Test bestätigt weder
elektrisches Verhalten noch die Funktionsfähigkeit eines realen Moduls.
Die Genio-Ergebnisse mit demselben Test und einem GL4000-Ersatzmodell
stehen im Abschnitt „Genio-Dump“; dieses ist kein offizielles Genio-Modell.

Der GL6000SL nutzt andere Register (`0x50`–`0x55`) und andere Startadressen;
seine ähnlich aussehende Signatur macht das Bankingschema nicht kompatibel.

## Speicher und Banking

Das [offizielle MAME-Modell][mame] verwendet für diese drei Geräte:

| Fenster / Port | Modell |
|---|---|
| `0x0000–0x3FFF` / `0x00` | 16-KiB-interne ROM-Bank |
| `0x4000–0x7FFF` / `0x01` | weitere interne ROM-Bank |
| `0x8000–0xBFFF` / `0x03` | ROM oder bei Bit 7 Cartridge |
| `0xC000–0xDFFF` | direkt modelliertes 8-KiB-RAM |

Für Port `0x03` maskiert MAME interne Selektoren mit `0x1F` und Cartridge-
Selektoren mit `0x8F`. Diese Modellierung beweist keine tatsächliche
Cartridge-Kapazität, RAM-Größe oder Spiegelung. Die GL4000-MAME-ROMregion
ist größer als der geladene 256-KiB-Dump; unbefüllte Slots sind kein
Nachweis physischer ROM-Inhalte.

**ROM-Befund:** Alle drei initialisieren den Stack mit `0xDFF0`. GL2000 und
GL4000 schreiben beim Start `0x00` auf Bankport `0x01`; GL4004 schreibt
stattdessen an `0x0F1A` zunächst `0x05` und speichert diesen Wert bei
`0xDFF1`. Spätere temporäre Bankwechsel sind separat zu betrachten; Code,
Stack und ROM-Dateioffset dürfen nicht mit einer beliebig angewählten Bank
verwechselt werden. Der Marker-Test beschreibt ein einzelnes Byte im
MAME-RAM und ist **kein RAM-Größen- oder Stresstest**.

## Tastatur, Drucker und Sound

Ohne Cartridge zeigte der MAME-Boot wiederholt auf `0x10` die Werte
`0x80`, `0x40` usw., dazwischen Lesezugriffe auf `0x11` und `0x10`.
Das MAME-Modell ordnet beide Ports der Tastaturmatrix zu. Der vorhandene
[GL4000-Druckercode](../../include/arch/gl4000/printer.h) bezeichnet eine
entsprechende Routine bei `0x01A6` als mögliche Eingabe und ist ausdrücklich
**ungetestet**. Der Trace allein beweist weder einen Druckervorgang noch
die vollständige reale Mehrfachbelegung.

Hotkeymucs Druckeransatz nennt DB25-Pin 1 STROBE, Pins 2–9 Daten, Pin 11
BUSY und Pins 18–25 Masse. Er invertiert Daten auf Port `0x10`, schreibt
`0xFF` auf `0x11` und pulst `0x12` mit Maske `0x04`. Die Kommentare nennen
dabei teilweise eine falsche Bitnummer; `0x04` ist **Bit 2**. Das ist
historischer, ungetesteter GL4000-Code, keine durch diese Untersuchung
bestätigte Steckerbelegung für alle Modelle.

Kresp0s [Genio-Protokoll][protocol] nutzt DATA0/DB25-Pin 2 mit invertierter
Logik und einen STROBE-Puls über `0x12`/`0x04`. Die
[Hardwareergebnisse][hardware] und [Cartridge-Tests][cart-evidence] beziehen
sich ausdrücklich auf seinen **spanischen Genio 2000**, nicht auf unsere
GL-Dumps. Dort waren 76800 Baud bei Cartridge-Übertragung und 9600 Baud in
einem späteren Super-Memoria-Test erfolgreich; Timing ist geräte- und
softwareabhängig.

Ohne Cartridge wechselte der Starttrace bei allen drei Modellen `0x12`
wiederholt zwischen `0x08` und `0x00`. MAME modelliert Bit 3 als Beeper;
der [GL4000-Soundcode](../../include/arch/gl4000/sound.h) tut das ebenfalls.
Die Werte sind ein beobachteter Firmware-I/O-Pfad, **keine gemessene reale
Audioausgabe**. Der vorhandene Tone-Code überschreibt andere Bits des
Registers: Das kann mit weiteren Funktionen kollidieren. Beim 6000SL sind
`0x10`/`0x11` dagegen Gegenstand der experimentellen Sounduntersuchung;
diese älteren Adressen nicht blind übertragen.

## Genio-Abgleich und physische Kontakte

Kresp0 ermittelte auf seinem spanischen Genio über Port `0x01` acht
unterschiedliche interne 16-KiB-Inhalte; Selektoren 8–31 spiegelten diese
acht in seinen Messungen. Das sind 128 KiB **sichtbare Inhalte**, kein Beweis
für die interne Chipkapazität und kein Maß für die deutschen Modelle.

Eine getestete kommerzielle Genio-Cartridge benutzte zusätzlich das Fenster
`0x4000` über Port `0x01`. Das offizielle MAME-Modell oben bildet diesen
Cartridge-Pfad nicht ab; kresp0 validierte eine
[angepasste MAME-Version][mame-fork] zusammen mit seinem Genio-ROM. Ein
Fehlschlag dort ohne Anpassung beweist daher keinen defekten Originaldump.
Das inzwischen vorhandene spanische ROM wird unten direkt verglichen.

Die [36-Kontakt-Tabelle][pinout] stammt größtenteils aus Hotkeymucs
Cartridge-Netzliste und wurde für Genio abgeleitet. Sieben Zuordnungen
wurden am Genio-Modul durchgemessen, einschließlich Masse und +5 V;
die übrigen sind nicht dadurch gemessen. Kontakte 1–4 und 36 sind unbekannt,
Kontakt 35 hat eine unsichere Signalbezeichnung. Eine Firmwaredisassemblierung
kann physische Steckerpins oder elektrische Pegel nicht sicher bestimmen.
Vor Verdrahtung am eigenen Gerät sind Orientierung und Signale einzeln zu
prüfen. Kresp0s Cartridgewechsel unter Spannung sind kein Beleg elektrischer
Sicherheit und keine Empfehlung zum Hot-Swap.

## Reproduzieren

MAME 0.264, Python 3 und die lokal vorhandenen, nicht veröffentlichten ZIPs
werden benötigt. Vom Repository-Wurzelverzeichnis aus, z. B. für GL4000:

```sh
python3 info/gl6000sl_rom_analyse/make_older_test_cart.py /tmp/gl-family-test.bin
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy /usr/games/mame gl4000 \
  -rompath examples/zips -cart /tmp/gl-family-test.bin \
  -skip_gameinfo -video none -sound none -nothrottle \
  -autoboot_delay 0 -autoboot_script info/gl6000sl_rom_analyse/probe_older_family.lua \
  -seconds_to_run 3
```

Für den Negativtest die Python-Zeile mit `--invalid` wiederholen, dann den
MAME-Befehl erneut ausführen. Für die anderen Modelle `gl4000` durch
`gl2000` bzw. `gl4004` ersetzen; ohne `-cart` sieht man den gewöhnlichen
Bootpfad. Die Testdatei ist synthetisch und ausschließlich für den Emulator
gedacht. Beim Trace werden nur die ersten vier Zugriffe je Port/Richtung
ausgegeben; die Gesamtzähler laufen bis zum Report bei zwei emulierten
Sekunden. Werte und Zeitstempel sind modell- und versionsabhängig.

## Offene Fragen

Physische Steckerkontakte und Pegel jedes eigenen Modells, tatsächliche
RAM-Größe und Spiegelung, vollständiges Bank- und Drucker-Multiplexing,
Soundausgabe und weitere Cartridge-Typen sind für die deutschen Modelle
nicht durch diese Untersuchung hardwareseitig verifiziert. Sinnvoll wären
später vorsichtige, nichtdestruktive Hardwaretests mit Sicherung vorhandener
Daten.

## Genio-Dump und Fotos: ergänzende Untersuchung

Das später bereitgestellte äußere `genio2000.zip` enthält Fotos, Metadaten,
eine Prüfsummenliste und ein weiteres `genio2000.zip`. Beide Archive bestanden
den ZIP-Integritätstest. Im inneren Archiv:

* System-ROM `27-5575-00`, SHA-256
  `f66f4d51d7152a8264ff9d99cbeb38dbbb5cc2d6f087e3fffb4e067f42e5ea48`:
  CRC und SHA-1 entsprechen dem offenen [MAME-PR][genio-pr] von kresp0.
  Es enthält acht unterschiedliche 16-KiB-Seiten; keine ist vollständig
  identisch mit irgendeiner Seite der fünf zuvor geprüften GL2000-, GL4000-,
  GL4004-, GL6000SL- oder Prestige-Dumps. Das schließt kurze gemeinsame
  Routinen nicht aus.
* `genio2000_cgrom_reconstructed.bin`, 4096 Bytes, SHA-1
  `0ad6de16db67c014f44211dfd1328091be389cc7`: laut Archivbeschreibung
  aus Fotos der LCD-Zeichen **rekonstruiert**, kein direkt aus dem Chip
  ausgelesenes ROM. Nicht als authentischen Hardware-Dump ausgeben.
  Der untersuchte MAME-PR verwendet noch den generischen Zeichensatz;
  diese Datei wurde hier nicht emuliert.

Die im äußeren Archiv beiliegenden SHA-256-Werte für das innere ZIP und alle
neun Originalfotos stimmen. Der ebenfalls im Manifest genannte Eintrag
`photos/README.txt` fehlt im gelieferten Archiv und konnte nicht geprüft
werden. Auch die innere ZIP-Datei und die Fotos bleiben lokal und werden
nicht im Repository veröffentlicht.

### Fotoauswertung

Die Bildnummern beziehen sich auf die Originaldateinamen im äußeren ZIP:

* **01–04:** Die Aufschriften lauten `LH531H7H / 27-5575-00 / 9532 D`
  auf dem VTech-ROM, `GM76C88AL-15 / 9513` auf dem GoldStar-SRAM und
  `Z84C0006PEC / 9523` auf der Zilog-Z80-CPU. Das Foto bestätigt die
  sichtbare ROM-Beschriftung, aber nicht für sich allein dessen Kapazität,
  Pinbelegung oder den Inhalt des Dumps.
* **05–07:** Vorder- und Lötseite zeigen die Platine, eine 25-polige
  D-Sub-Buchse mit Flachbandkabel, eine separate Kontaktplatine, einen
  `DM74LS244N` und einen nicht näher identifizierten Chip auf einem
  quadratischen Träger. Die Verbindungen und Funktionen des Chips oder der
  einzelnen Steckerpins lassen sich aus diesen Fotos nicht sicher bestimmen.
  Die sichtbare runde Komponente im Gehäuse ist für sich allein kein
  Nachweis der Ansteuerung oder Sprachfähigkeit.
* **08–09:** Das Gehäuse ist als Genio 2000 beschriftet. Das Typenschild
  nennt 6 V DC Batteriebetrieb, 0,6 W und einen 9-V-DC-Adapter mit 300 mA.
  Dies sind Angaben zum fotografierten Genio, **nicht** Spannungen an dessen
  Steckerkontakten oder eine Netzteilempfehlung für den GL6000SL.

Die Bilder belegen das fotografierte Exemplar, nicht automatisch jede
Produktionsrevision. Der MAME-PR berichtet separat von **6,13179 MHz**,
einmal am CPU-Takteingang gemessen; die Fotos allein messen keine Frequenz.
Das GL4000-Ersatzmodell in MAME 0.264 verwendet dagegen 4 MHz, wodurch
Zeitverhalten und Baudraten nicht auf das reale Genio übertragbar sind.

### Direkt beobachtete Genio-Firmwarepfade

Alle folgenden Adressen sind CPU-Adressen in der ersten ROM-Seite und damit
hier zugleich Datei-Offsets:

* Reset springt von `0x0003` nach `0x0FAA`; dort wird der Stack auf
  `0xDFF0` gesetzt und unter anderem Port `0x01` mit `0x00` initialisiert.
  Der Cartridge-Startpfad sichert `0xDFF3`, schreibt `0x80` auf `0x03`,
  prüft ab `0x8000` `55 AA 59 45` und springt nach `0x8004`. Bei
  Nichtübereinstimmung wird der gespeicherte Wert bei `0x1034` restauriert.
* Bei `0x01AE`–`0x01D3` gibt die Firmware auf `0x10` nacheinander
  absteigende Bitmasken aus, liest `0x11` und `0x10` und setzt `0x10`
  zurück. Das ähnelt dem zuvor untersuchten Tastatur-/Multiplexpfad; die
  elektrische Funktion aller Bits ist damit nicht vollständig geklärt.
* Ab `0x3383` invertiert eine Routine ein Byte und schreibt es auf `0x10`,
  schreibt `0xFF` auf `0x11` und pulst Bit 2 (`0x04`) auf `0x12`. Das
  entspricht der Struktur des vorhandenen Druckercodes und kresp0s
  Druckerport-Protokolls. Die Firmwarefolge allein bestimmt keine physischen
  Kontakte; kresp0s DB25-DATA0-Verwendung ist ein separater Hardwarebefund.
* Ab `0x1364` schaltet eine Schleife auf `0x12` zwischen `0x08` und
  `0x00`, bzw. `0x28` und `0x20` abhängig von `0xDB05`. Sie hält also
  Bit 5 entsprechend diesem Zustand und toggelt Bit 3. MAME modelliert
  Bit 3 als Beeper. Das ist kein Nachweis für Sprachsynthese oder ein
  fertiger 6000SL-Soundtreiber.

### Begrenzter Emulatorversuch

MAME 0.264 kennt `genio2000` nicht. Für einen **provisorischen** Versuch
wurde das Genio-ROM zweimal wiederholt und im privaten temporären
`gl4000.zip` unter dem von MAME erwarteten GL4000-ROM-Namen geladen.
MAME meldet dabei erwartungsgemäß `WRONG CHECKSUMS`; das ist ein bewusster
Ersatz, kein gültiges GL4000-ROM-Audit. Nur die ersten 16 von 32 modellierten
Bankplätzen enthalten die Wiederholung; die restlichen entsprechen nicht
dem Genio-PR. Getestet wurden lediglich die frühe Startsequenz und ein
16-KiB-Cartridgefenster:

| Test | Beobachtung |
|---|---|
| gültige Test-Cartridge | Port `0x03`: `0x00`, `0x80`; danach `PC=0x8009`, RAM-Marker `0x5A` |
| ungültiges Signaturbyte | Port `0x03`: `0x00`, `0x80`, `0x00`; RAM-Marker `0x00` |
| ohne Cartridge | Tastatur- und LCD-Zugriffe; `0x12` wechselte beim Start zwischen `0x08` und `0x00` |

Der Test lief mit dem GL4000-Modell, falschem CPU-Takt und generischem LCD;
er ist keine Bestätigung der Genio-Eingaben, des Sounds oder höherer
Banknummern. Das rekonstruierte Zeichensatz-ROM war nicht geladen.
Der PR ist derzeit offen und bezeichnet sein Genio-Modell ebenfalls als
`MACHINE_NOT_WORKING`. Für reproduzierbare Prüfschritte benötigt man den
lokalen Dump; keine ROM-Datei wird verteilt:

```sh
# Das äußere ZIP bleibt unverändert. Nur temporäre Testdaten erzeugen.
probe_dir=$(mktemp -d)
python3 - "$probe_dir" <<'PY'
from pathlib import Path
import io, sys, zipfile
with zipfile.ZipFile("examples/zips/genio2000.zip") as outer:
    with zipfile.ZipFile(io.BytesIO(outer.read("genio2000.zip"))) as inner:
        rom = inner.read("27-5575-00")
with zipfile.ZipFile(Path(sys.argv[1]) / "gl4000.zip", "w") as out:
    out.writestr("27-5480-00", rom * 2)
PY
python3 info/gl6000sl_rom_analyse/make_older_test_cart.py "$probe_dir/cart.bin"
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy /usr/games/mame gl4000 \
  -rompath "$probe_dir;examples/zips" -cart "$probe_dir/cart.bin" \
  -skip_gameinfo -video none -sound none -nothrottle -autoboot_delay 0 \
  -autoboot_script info/gl6000sl_rom_analyse/probe_older_family.lua -seconds_to_run 3
```

Für den Negativtest beim Erstellen der Test-Cartridge `--invalid` ergänzen
und den MAME-Aufruf wiederholen. Danach können die beiden selbst erzeugten
Dateien in dem von `mktemp` angelegten Verzeichnis gezielt gelöscht werden.

[mame]: https://github.com/mamedev/mame/blob/b7d5787e682050f5c5ce9fddcc895ed1f2bb1b2d/src/mame/vtech/pc2000.cpp
[hardware]: https://github.com/kresp0/vtech-genio2000-rom-dumper/blob/99db5f49ed798b205073a70fba7ac2e80bc40e89/docs/HARDWARE_EVIDENCE.md
[cart-evidence]: https://github.com/kresp0/vtech-genio2000-rom-dumper/blob/99db5f49ed798b205073a70fba7ac2e80bc40e89/docs/CARTRIDGE_HARDWARE_EVIDENCE.md
[pinout]: https://github.com/kresp0/vtech-genio2000-rom-dumper/blob/99db5f49ed798b205073a70fba7ac2e80bc40e89/hardware/PINOUT_36.md
[protocol]: https://github.com/kresp0/vtech-genio2000-rom-dumper/blob/99db5f49ed798b205073a70fba7ac2e80bc40e89/docs/PROTOCOL.md
[mame-fork]: https://github.com/kresp0/mame/commit/af6cb5ea
[genio-pr]: https://github.com/mamedev/mame/pull/16800
