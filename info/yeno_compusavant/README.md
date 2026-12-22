# YENO Compusavant: Zusammenfassung der Untersuchungen von Alexandre Botzung

Diese deutschsprachige Zusammenfassung beschreibt die verlinkten,
archivierten französischen Seiten von Alexandre Botzung. Sie ist keine
vollständige Übersetzung und bezieht sich zunächst nur auf das vom Autor
untersuchte Compusavant-Gerät. Dessen genaue Gleichheit mit dem deutschen
GL6000SL ist nicht belegt; Adressen, Pinbelegung und elektrische Werte
dürfen nicht ungeprüft übertragen werden.

## Gerät und Speicher

Die [Übersichtsseite](https://web.archive.org/web/20180115160704/http://alexandre.botzung.fr/?Index___YENO_Compusavant)
beschreibt einen Z80 mit 8 MHz, einen zusätzlichen 32,768-kHz-Quarz,
32 KiB RAM einschließlich Video-RAM, eine bankgeschaltete ROM und einen
Cartridge-Anschluss. Als weitere Komponenten nennt sie einen UART,
einen Parallelport und einen Sprach-/Soundchip. Die genannten ROM- und
Cartridge-Größen sind keine Größenangabe für den GL6000SL.

Nach der [CPU- und ROM-Seite](https://web.archive.org/web/20180115160755/http://alexandre.botzung.fr/?Index___YENO_Compusavant___CPU_%26amp%3B_ROM)
sind Prozessor und Teile der Logik sowie RAM und ROM auf separaten
Chip-on-Board-Bereichen untergebracht. Der Autor beschreibt eine maximale
ROM-Größe von 1 MiB und einen Cartridge-Adressraum von bis zu 512 KiB.
Für sein Gerät ordnet er den CPU-Adressraum so ein:

| CPU-Adressen | Auf der Seite beschriebene Verwendung |
|---|---|
| `0000–7FFF` | ROM-Anfang mit Startpunkt und Systemroutinen |
| `8000–9FFF` | umschaltbares Speicherfenster |
| `A000–BFFF` | weiteres umschaltbares Fenster, auch für RAM |
| `C000–FFFF` | Arbeits-RAM; darin Video-RAM `C000–C95F` |

Der Autor ordnet die zusätzlichen RAM-Seiten auch gespeicherten
Benutzerdaten wie Texten und Terminen zu. Er beschreibt außerdem einen
gemeinsamen Datenpfad für Drucker und Audio: Bei seinem Gerät lasse sich
deshalb nicht gleichzeitig drucken und eine Melodie abspielen.

## Cartridge-Start und RAM-Hinweis

Auf der [Cartridge-Seite](https://web.archive.org/web/20180115160843/http://alexandre.botzung.fr/?Index___YENO_Compusavant___Ex%C3%A9cution_de_programmes_sur_cartouches)
beschreibt der Autor einen Starttest auf die ersten Cartridge-Bytes
`04 30`, sichtbar ab CPU-Adresse `8000`. Bei passender Kennung springe die
Firmware auf `8100`; laut seiner Analyse sei keine weitere Signatur oder
Prüfsumme für eigene Programme erforderlich.

Für den Einbau von Cartridge-RAM beschreibt er eine zusätzliche Verbindung
von `/WR` zur CPU beziehungsweise zum internen RAM; der Mapper unterscheide
ROM und RAM nicht. Das ist ein Hinweis auf sein Gerät, **kein Nachweis**,
welche Signale der 6000SL-Cartridgeanschluss führt. Insbesondere keine
Verdrahtung anhand dieser Aussage allein vornehmen.

## Ein- und Ausgabe

Die spätere archivierte [I/O-Seite](https://web.archive.org/web/20240915093002/https://alexandre.botzung.fr/fr/projets-random/analyse-du-yeno-compusavant/les-io-du-systeme)
fasst für den Compusavant folgende Ports zusammen. `$`-Angaben der Quelle
sind hier hexadezimal wiedergegeben:

| Ports | Auf der Seite beschriebene Funktion |
|---|---|
| `01–04` | Speicherverwaltung/Bankumschaltung |
| `05`, `06` | Interrupt-Steuerung und Rücksetzen |
| `0A`, `10–12` | parallele 8-Bit-Ports; unter anderem Drucker und Eingaben |
| `0B` | Stromverwaltung/Ausschalten |
| `1A–24` | Bildschirmauffrischung, vom Autor als Pseudo-DMA beschrieben |
| `40–45` | UART |

Die Seite bezeichnet die Aufstellung selbst noch als unvollständig. Die
Werte kollidieren teilweise mit der 6000SL-Zuordnung und sind keine
Anleitung zum Schreiben auf die gleichnamigen Ports des 6000SL.

## Loader und weitere Materialien

Die [Loader- und Materialseite](https://web.archive.org/web/20240915094006/https://alexandre.botzung.fr/fr/projets-random/analyse-du-yeno-compusavant/la-rom-le-loader-et-le-reste)
verweist auf ROM-Dateien für das dort untersuchte Gerät, einen eigenen
Assembler-Loader für `tniasm`, ein Werkzeug zur LPC-Audiowiedergabe, einen
experimentellen Emulator und einen laut Autor unvollständigen Platinenplan.
Sie nennt außerdem `Shift+D` beim Einschalten als Debug-Einstieg für dieses
Gerät. Weder diese Tastenkombination noch die Dateien wurden für den
6000SL verifiziert; die ROM-Dateien sind nicht Bestandteil dieses Projekts.

## Einordnung für den GL6000SL

Unsere funktionierende Test-Cartridge verwendet den Header `55 AA 59 45`
und startet im Fenster ab `8000`, nicht den oben beschriebenen
Compusavant-Header. Der [MAME-Prestige-Treiber](https://github.com/mamedev/mame/blob/774a180df2b6ef9c53e48337792256817c50f768/src/mame/vtech/prestige.cpp)
modelliert für den 6000SL 16-KiB-ROM-Fenster und Bankregister `50–56`;
unsere bisherige Arbeit verwendet unter anderem Port `53` für
8-KiB-RAM-Auswahlen. Das ist eine deutliche Abweichung von der hier
beschriebenen Architektur. MAME ist selbst unvollständig und kein Beweis
für die physische Pinbelegung.

Für eine eigene ROM-/RAM- oder WLAN-Cartridge ist der `/WR`-Hinweis deshalb
vor allem eine **Messfrage**: Am eigenen, stromlos vorbereiteten 6000SL
zuerst Orientierung, Versorgung und Kontakte prüfen und anschließend
Signale und Timing mit geeignetem, möglichst passivem Messaufbau
untersuchen. ROM und RAM dürfen den Datenbus nicht gleichzeitig treiben;
auch Chip-Select, Lese-/Schreibsteuerung und Pegel müssen geklärt sein.
Der vorhandene ESP-/Parallelport-Aufbau ist davon getrennt und bereits für
einen anderen Ablauf erprobt. Weitere Überlegungen stehen in der
[Multimodul-Notiz](../2026-12-07_multimodul_session.md).
