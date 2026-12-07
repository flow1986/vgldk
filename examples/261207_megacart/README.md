# MegaCart GL6000SL – experimenteller Entwicklungsstand

Menü, eBASIC, Diagnose und ESP8266-Firmware für den **GL6000SL**. Die
Software und das kombinierte Vier-Bank-Image wurden im Z80-Modell und mit
Hosttests geprüft, **nicht auf einem echten Gerät**. Vor dem Einsatz
vorhandene Daten sichern. Nicht für andere Genius-Modelle vorgesehen.

**Nicht aktiviert:** `SOUND` und das Dumpen einer *anderen* Cartridge per
Hot-Swap. Die VGLDK-Quellen enthalten einen experimentellen Sprachchip-Treiber,
warnen aber vor hoher Stromaufnahme und möglichen Brownouts; `SOUND` bleibt
deshalb in dieser MegaCart nicht implementiert. Es gibt keinen ESP-Piezo.
Beim Ein-Cartridge-Aufbau würde ein Wechsel im Betrieb zudem die laufende
Firmware entfernen. **Keine Cartridge unter Spannung wechseln.** Ein
Mausmenü gibt es nicht.

## Drei Images

Die Dateinamen enthalten die UTC-Buildzeit `YYYYMMDD-HHMMSSZ`:

| Datei in `out/` | Inhalt und Ziel |
|---|---|
| `megacart-64k-…Z.bin` | 64 KiB, MegaCart für OneROM in **27C512-Modus** |
| `diagnostic-32k-…Z.bin` | 32 KiB, bisherige eigenständige Multi-Test-Cartridge als Rückfallimage für **27C256-Modus**; ohne MegaCart-Menü, eBASIC oder neue Funktionen |
| `megacart-esp8266-…Z.bin` | Firmware für Wemos D1 mini, ESP8266 mit 4 MB Flash und 3 MB LittleFS |

Die beiden Cartridge-Images sind **Alternativen**, nicht zusammen auf einen
Chip schreiben. Das 64-KiB-Image setzt die Cartridge-Banken `20` bis `23`
am Port `52` voraus. Ein früherer Marker-Test erkannte diese vier Werte auf
dem konkreten OneROM, aber nicht das Timing und alle Bankwechsel dieses
Images. Das 32-KiB-Rückfallimage nutzt nur seine erste 16-KiB-Bank. Der
ESP8266-Build nutzt 42.752/80.192 Byte globales RAM (53 %), 27.875/32.768
Byte IRAM-Code (85 %) und 350.624/1.048.576 Byte Code-Flash (33 %). Der
Arduino-Bericht weist 92 % Instruktions-RAM einschließlich 32 KiB
reserviertem Cachebereich aus. Diese Werte garantieren keinen Betrieb unter
jeder WLAN-Last.

Finale UTC-Builds vom 7. Dezember 2026:

| Datei | Größe | SHA-256 |
|---|---:|---|
| `megacart-64k-20261207-090557Z.bin` | 65.536 B | `13d89b9f7b44a21a6964992b23eb367a0b72cdca8678b53d096dcc05a1140a51` |
| `diagnostic-32k-20261207-090557Z.bin` | 32.768 B | `80b137be3484f9a18a7d77e247ea05c120fbf92bd87d005dac4a7339bf525467` |
| `megacart-esp8266-20261207-090604Z.bin` | 397.728 B | `f4b9c734289b6705eb837a1782a8ed5361109ace70eb21dd97ec9d2d8956feb0` |

Die MegaCart startet im Hauptmenü:

* **1:** eBASIC, 6×8-Schrift (40×12 Zeichen), mit `QUIT` zurück.
* **2:** Diagnose; in den Eingabemenüs **M** zurück, **OFF** schaltet aus.

Beim Wechsel gehen nicht gespeicherte BASIC-Daten verloren. Start und Tests
benutzen bereits RAM; ein RAM-Snapshot ist daher nicht der ursprüngliche
Gerätezustand vor dem Start der Cartridge.

## eBASIC und ESP-Speicher

### Kurzanleitung

Das vorhandene eBASIC6000 wurde integriert. Die wichtigsten Befehle:

```basic
NEW
10 PRINT "HALLO"
20 PRINT 2+3
RUN
LIST
SAVE "0"
LOAD "0"
```

Mit `QUIT` geht es aus dem Interpreter zurück ins MegaCart-Menü. Vollständige
Befehls-, Grafik- und Sprite-Hinweise stehen in der
[eBASIC6000-Anleitung](../../ebasic6000/README.md).

### Beispielprogramme und Speicher

Beim ersten Start nach diesem Firmware-Update werden **nur leere** eBASIC-
Slots 7–9 einmalig befüllt. Vorhandene Programme werden nicht überschrieben.
Die Programme sind kompiliert und passen in die normalen binären eBASIC-Slots:

| Slot | Programm | Verwendung |
|---|---|---|
| 7 | Shooter aus dem integrierten eBASIC-Demo | `LOAD "7"`; `RUN` |
| 8 | Maustest mit Cursor und rohen X/Y-/Link/Rechts-Bits | `LOAD "8"`; `RUN` |
| 9 | Dodge-Spiel mit Spieler und sieben Hindernissen | `LOAD "9"`; `RUN` |

Der Maustest zeigt die unverarbeiteten Button-Bits; deren tatsächliche
Polarität und Mausauflösung sind am Gerät noch zu prüfen. Das Dodge-Spiel
aktualisiert alle acht Hardware-Sprites in einem `SPRFRAME`. Die BASIC-
Quelltexte liegen im Unterordner `programs/`. **ESC** bricht ein laufendes
Programm ab; **OFF** schaltet das Gerät aus. Gelöschte Beispielspeicherplätze
werden nicht bei jedem Start erneut befüllt.

Für eigene Programme `SAVE "0"` bis `SAVE "9"` verwenden; der gewählte Slot
wird ersetzt. Die ESP-Seite **eBASIC** listet und lädt Programme herunter.
Die Slots sind binäre eBASIC-Programme und **getrennt** von den Textslots des
älteren VGL BASIC. Für `SAVE` und `LOAD` muss am ESP **9600 Baud** gewählt
und der Webkonsolenmodus ausgeschaltet sein.

Protokollblöcke sind mit CRC und Quittungen versehen; beim Laden wird erst
nach Größen-, CRC- und Programmstrukturprüfung das bestehende Programm
ersetzt. Das Laden benutzt vorübergehend den Bildschirm-RAM und löscht
anschließend die Anzeige. Nach einem Übertragungsfehler Status im Web
prüfen: Bei einer verlorenen letzten Quittung kann der ESP bereits
gespeichert haben. Während Transfers keine Webseiten oder WLAN-Scans
aufrufen. Baudrate und Empfangsweg sind hardwareungeprüft. `SOUND` wird
derzeit ausdrücklich als nicht implementiert gemeldet.

`MOUSE X%,Y%,B%` liefert rohe Werte der Ports `04`, `05` und die zwei
Tastenbits von Port `21`. Wertebereich jeweils 0–255 für die Zähler und
0–3 für die Tastenbits; Richtung, Skalierung und Polarität sind noch nicht
am Gerät verifiziert.
Weitere eBASIC-Befehle und Einschränkungen stehen in der
[eBASIC6000-Anleitung](../../ebasic6000/README.md); dort beschriebene
Bildschirmmaße und `QUIT`-Einschränkung gelten für dieses Image nicht.

## Diagnose

| Taste | Funktion |
|---|---|
| Enter | Marker in allen vier RAM-Bankauswahlen schreiben, nach Warnung/Bestätigung |
| F | Volltest erkannter RAM-Banken, nach Bestätigung **destruktiv** |
| R | RAM-Snapshot der Bankauswahlen 0–3, je `C000–DFFF` |
| D | Sichtbares internes ROM-Fenster `0000–3FFF`, 16 KiB |
| I | Experimenteller interner ROM-Dump der Bankauswahlen 0–63, je 16 KiB |
| X | Eigene MegaCart über Bankauswahlen `20–23` dumpen, 64 KiB |
| W | RAM-Monitor: Bank, Adresse und neues Byte hexadezimal eingeben |
| K | Tastaturmatrix anzeigen |
| B / T | Dump-Baudrate umschalten / 128-Byte-Verbindungstest senden |
| S | Serielle Konsole auf dem 6000er |
| M / OFF | Hauptmenü / ausschalten |

Die Marker und der Volltest **überschreiben Daten**. Für Vorher/Nachher:
zuerst R, danach Test ausführen, anschließend auf der Ergebnisseite erneut
R. Auch die laufende Cartridge belegt Speicher. Der Volltest verändert ganze
Banken und testet nur die durch Marker erkannten Auswahlen.

Im Monitor zeigt W zuerst einen Warnhinweis. Nach Enter eine Bank `0`–`3`
und eine Adresse `C000`–`DFFF` als vier Hexziffern eingeben; der alte Wert
wird angezeigt. ESC bricht ab. Für einen anderen Bankwert zwei Hexziffern
eingeben und das Schreiben mit Enter bestätigen. Danach erfolgt ein
Rücklesen. Die aktuell ausgewählte Arbeitsbank ist **nur lesbar**.
Bankauswahlen können jedoch auf denselben physischen RAM zeigen: selbst
eine andere Nummer kann Arbeits- oder Bildschirmdaten zerstören. Eine
erfolgreiche Rücklesung beweist keine unabhängigen RAM-Banken.

Bei I stammen die 64 Bankplätze aus dem MAME-Modell; das dort verwendete
GL6000SL-ROM-Abbild ist 512 KiB groß und entspricht 32 Banken. Die oberen
Auswahlen sind auf echter Hardware ungeprüft und können spiegeln oder
ungültige Daten liefern. R und I umfassen nur die jeweils modellierten
Fenster, nicht garantiert jeden physischen Speicherbereich. X liest **nur die
eingesteckte MegaCart**, nicht eine fremde Cartridge.

Mit B stehen 9600, 14400, 19200 und experimentell 23040 Baud zur Wahl;
die ESP-Einstellung muss passen. Nach Start sind 19200 Baud voreingestellt.
T überträgt ein bekanntes Testmuster mit CRC; Erfolg oder Fehler stehen im
ESP-Webinterface. Nach einem Volltest bleibt R/I/B/T/W/X/S verfügbar.

## ESP-Webinterface und Konsole

Der ESP startet den Setup-AP `VGLBASIC-Setup` mit Standardpasswort
`basic1234` unter `http://192.168.4.1/` und kann zusätzlich ein gespeichertes
WLAN verwenden. Dumpdateien werden erst nach vollständiger Prüfung
veröffentlicht. Unter **Vergleichen** zwei gleichartige Dumps wählen:
Hex-/Textseite mit Sprüngen zum ersten, vorherigen, nächsten und letzten
Unterschied; pro Seite werden höchstens 16 Unterschiede aufgelistet, weitere
im Hexbild markiert. Große Dateien werden bei jedem Seitenaufruf erneut
vollständig durchsucht.

Für die serielle Konsole am 6000er **S** in der Diagnose wählen; am ESP
zuerst 9600 Baud einstellen, danach unter **Konsole** einschalten. 6000er
und Webinterface senden druckbares ASCII; die Webanzeige hält die letzten
1024 Zeichen und wird durch Neuladen aktualisiert. Für Nachrichten an den
6000er **„An MegaCart (Quittung)“** verwenden: höchstens 128 Zeichen plus
LF, Anzeige auf dem 6000er nach der vollständigen Zeile. Quittungen belegen
den Empfang eines Zeichens, nicht dessen korrekten Inhalt; es gibt keine
CRC-Prüfung. Bei Timeout oder ungültiger Eingabe kann eine Teilnachricht
angekommen sein. Eine unvollständige Empfangszeile wird nach einer
Wartezeit verworfen; bis dahin reagiert die Konsole nicht auf ESC oder OFF.
„Roh senden“ hat keine Quittung und kann Zeichen verlieren.
Auf dem 6000er ESC zurück zur Diagnose; danach im Web die Konsole explizit
ausschalten. Im Konsolenmodus sind Dump-Empfang und BASIC-Speicherung
deaktiviert. Empfang und Senden nicht gleichzeitig beginnen.

Das Webinterface hat **keine Anmeldung**, die WLAN-Daten liegen auf dem ESP;
nur in vertrauenswürdigen Netzen verwenden und nicht ins Internet freigeben.

## Verdrahtung und Flashen

Alle Geräte vor dem Verdrahten ausschalten. SparkFun
[BOB-12009](https://www.sparkfun.com/sparkfun-logic-level-converter-bi-directional.html),
[Schaltplan/Projekt](https://github.com/sparkfun/Logic_Level_Bidirectional):

| Quelle | Pegelwandler | Ziel |
|---|---|---|
| Wemos USB-5V | HV | High-Referenz |
| Wemos 3V3 | LV | Low-Referenz |
| Wemos GND | GND | GL6000SL DB25 Pin 18–25, GND |
| GL6000SL DB25 Pin 2, D0 | HV1 → LV1 | Wemos RX/GPIO3 |
| Wemos TX/GPIO1 | LV2 → HV2 | GL6000SL DB25 Pin 11, BUSY |

Keine 5 V direkt am ESP-Eingang. Keine zusätzliche 1-kΩ-Last an BUSY.
Steckerzählung, Pegel und gemeinsame Masse prüfen; Rückspeisung bei
ausgeschaltetem 6000SL vermeiden. Vor dem Flashen den GL von TX/RX trennen.
Das D1-mini-Image wird bei Adresse `0x00000` geflasht. Nicht den gesamten
Flash löschen, wenn bestehende Dumps und Einstellungen erhalten bleiben
sollen. Von einem anderen LittleFS-Layout erfolgt keine automatische
Migration; vorhandene Daten können verloren gehen.

## Bauen und prüfen

Benötigt: SDCC mit `sdasz80`/`sdldz80`, Python 3 mit `z80`, C++-Compiler,
Arduino CLI und ESP8266-Core. Der Build verwendet außerdem Quellen und
Prüfwerkzeuge aus `ebasic6000`, `examples/ram_test_gl6000sl` und
`rom_dumper_gl6000` desselben Repositories.

```sh
make -C examples/261207_megacart check
make -C examples/261207_megacart cart
make -C examples/261207_megacart firmware ARDUINO_CLI=/pfad/zu/arduino-cli
```

`cart` prüft Linker-Layouts, Bankwechsel, eBASIC, seriellen Empfänger,
RAM-Monitor, kompletten Eigen-Dump und das 32-KiB-Rückfallimage im
Z80-Modell, bevor es beide Cartridge-Dateien veröffentlicht. `check`
testet zusätzlich die ESP-Logik auf dem Host. Hardware- und Langzeittests
ersetzen diese Tests nicht. Gleichnamige Zeitstempel werden nicht
überschrieben.
