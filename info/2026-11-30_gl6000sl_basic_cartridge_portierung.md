# GL6000SL: BASIC-Portierung und kombinierte Cartridge

Stand: 30. November 2026. Ziel ist eine eigenständige Cartridge für den
Genius LEADER **6000 SL** mit BASIC, mehr nutzbarem RAM und WLAN, möglichst
ohne Belegung des Parallelports. Dieses Dokument beschreibt eine Untersuchung
und einen Versuchsplan, **keinen fertigen Schaltplan und keine bereits
nachgewiesene Hardwarekompatibilität**.

## Kurzfazit

- Das vorhandene [VGL BASIC](../examples/basic/README.md) läuft als
  Cartridge-Programm und bringt bereits Grafik, Software-Sprites, Tastatur,
  OFF-Taste und ein einfaches Speicherprotokoll mit. eBASIC ist eine
  interessante Alternative bzw. Quelle für einen leistungsfähigeren
  Interpreter, aber kein direkt einsetzbares GL6000SL-Binary.
- Eine Karte aus **ROM + separatem SRAM + ESP + geeigneter Buslogik** ist ein
  sinnvolles Forschungsziel. Ob der GL6000SL RAM und Kommunikation
  gleichzeitig über seinen Cartridge-Anschluss zulässt, muss elektrisch und
  softwareseitig erst nachgewiesen werden. Ein gemeinsamer Stecker allein
  bedeutet noch keinen nutzbaren gemeinsamen Adressraum.
- OneROM als wiederbeschreibbarer ROM-Ersatz, SRAM als Arbeitsspeicher und ein
  ESP als WLAN-/Speicherdienst sollten zunächst als getrennte Funktionen
  betrachtet werden. ESP-Flash und WLAN ersetzen kein unmittelbar am Z80-Bus
  les- und schreibbares SRAM.
- Als risikoärmere Vergleichsbasis gibt es bereits den
  [Wemos BASIC Store](../examples/basic/esp_basic_store/README.md) am
  Parallelport. Verdrahtung und Übertragung sind noch nicht auf dem echten
  Gerät bestätigt. Für die Wunschlösung bleibt der Parallelport frei.

## Was die beiden Genio-Projekte liefern

### Hardware- und Firmwareforschung: vtech-genio2000

Untersucht wurde
[kresp0/vtech-genio2000](https://github.com/kresp0/vtech-genio2000/tree/85d45b3c5fa1c5858021c58f48600e9034e781f1)
auf Stand `85d45b3c`. Der spanische Genio 2000 ist ein Verwandter der
GL4000-Familie, **nicht** der GL6000SL. Die Dokumentation unterscheidet
Hardwaremessung, Firmwareanalyse, Emulation und Hypothese. Gerade diese
Unterscheidung, die Testcartridges, Fotos und Messmethoden sind für die
6000er-Untersuchung wertvoll.

| Thema | Genio 2000 | Bedeutung für den GL6000SL |
| --- | --- | --- |
| Cartridge | 36 Kontakte; nach Board-Netzliste/Messungen u. a. A0–A16, D0–D7, `/RD`, `/WR`; Autostart `55 AA 59 45` auf echter Hardware | Gleiche Signatur findet sich im 6000er-CRT0, **aber die Genio-Pinbelegung und elektrische Kompatibilität sind nicht für den 6000er bewiesen**. |
| RAM-Cartridge | „Super Memoria“: 32 KiB SRAM, batteriegepuffert; Schreibzugriffe und zwei 16-KiB-Seiten auf einem Genio gemessen | Ein konkretes Vorbild für RAM-Tests; Format, Erkennung und Bankselektion sind nicht automatisch übertragbar. |
| Banken | Genio-Fenster `8000–BFFF`, Auswahl über Port `0x03`; beim getesteten EEPROM-Board und beim Super-Memoria-Modul beeinflussen **unterschiedliche Selektorbits** die zweite Seite | Boardverdrahtung und Maschine gemeinsam betrachten. Bankbits nicht aus der Imagegröße oder einem anderen Cartridge-Typ ableiten. |
| Anzeige/Tastatur | 20×4-Zeichen-LCD und andere Matrix-/I/O-Ports | GL6000SL-Grafik- und Tastaturtreiber statt Genio-Treiber verwenden. |

Quellen:
[Cartridge-Interface und Hardwaremessungen](https://github.com/kresp0/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/docs/firmware/CARTRIDGE_INTERFACE.md),
[Super Memoria](https://github.com/kresp0/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/docs/firmware/SUPER_MEMORIA.md),
[Hardwareübersicht](https://github.com/kresp0/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/docs/hardware/HARDWARE.md),
[I/O-Ports](https://github.com/kresp0/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/docs/hardware/IO_PORTS.md)
und [Hardwaretests](https://github.com/kresp0/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/docs/firmware/HW_RESULTS_20261110.md).
Das Projekt enthält außerdem Testprogramme, einen Texteditor und
Dateisystemwerkzeuge. Das dortige SMFS ist **nicht** das Dateiformat der
Genio-Originalfirmware; auch eine Dateiformatkompatibilität zum 6000er ist
nicht belegt.

### „PV-Link“: wahrscheinlich das vorhandene PC-Link

Im Genio-Projekt findet sich kein Projekt namens PV-Link, wohl aber
[pc-link](https://github.com/kresp0/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/examples/pc-link/README.md).
Falls „PV-Link“ dieses meint: Es ist eine **PC↔Genio-Verbindung über den
Druckerport**, kein Zugriff auf den Cartridge-Bus. Eine eigene, hier nicht
identifizierte PV-Link-Hardware wäre gesondert zu prüfen.

PC-Link ist als Diagnosevorbild interessant: Die Genio-Cartridge empfängt
über BUSY, antwortet über DATA0 und testet Leitung, Timing, Pakete, Echo
und Fehlerraten. Das Protokoll nutzt Sequenznummer, CRC-16, Antwort und
Timeout/Retry. Auf **einem Genio** wurden bis 76.800 Baud stabil getestet;
höhere Raten sind experimentell. Das ist **keine Baudraten-Zusage für den
GL6000SL**: Dessen Portbelegung, Polarität, CPU-Timing und Treiber weichen
ab und müssen separat gemessen werden. Das Verfahren kann bei der
Untersuchung von Pegeln, Datenverlust, Timing und Rückspeisung helfen, aber
es offenbart weder automatisch die Cartridge-Pins noch den internen Speicher.
Siehe auch die [Genio-Druckerportmessungen](https://github.com/kresp0/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/docs/hardware/PRINTER_PORT.md).

Für die Wunsch-Cartridge ließen sich Paketformat und Testmethodik sinngemäß
verwenden; der physische Transport über Cart-Register und die GL6000SL-Seite
müssen neu entwickelt werden. Der bestehende Wemos-Store spricht **nicht**
dieses PC-Link-Paketprotokoll.

### eBASIC: leistungsfähiger Kern, andere Hardware

Untersucht wurde
[kresp0/ebasic](https://github.com/kresp0/ebasic/tree/404a5152d1a4744d9a7b96374c2fc10c6a9cc493)
auf Stand `404a5152`. Das Projekt verwendet den Z80-Assembler-Interpreter
[BBCZ80](https://github.com/rtrussell/BBCZ80) von R. T. Russell und ergänzt
eine Genio-spezifische Betriebssystemschicht. Das fertige Image ist ein
32-KiB-Modul mit zwei 16-KiB-Seiten im Fenster `0x8000`; Umschaltung und
RAM-Trampoline sind Genio-spezifisch. Der Standard-Build weist dort 5.501
Bytes für Programme **und Variablen** aus, die experimentelle
Super-Memoria-Variante 4.413 Bytes. Die beiden ROM-Seiten sind insbesondere
in letzterer nahezu voll. Diese Zahlen sind keine Speicherbudget-Zusage
für eine 6000er-Portierung.

| Fähigkeit | eBASIC / Genio | VGL BASIC / GL6000SL |
| --- | --- | --- |
| Sprache | Integer, 40-Bit-Gleitkomma, Strings, Arrays, Prozeduren/Funktionen, `INKEY`, Inline-Z80-Assembler | 26 Integer-Variablen, bewusst kleiner Funktionsumfang, keine String-/Array-Variablen |
| Anzeige | Editor für 20×4 Zeichen; Grafikfenster 20×16 Pixel über LCD-Sonderzeichen | 240×100-Pixel-Framebuffer, Text, Zeichenfunktionen und acht 8×8-Software-Sprites |
| Speicherung | Standardimage ohne Dateisystem; experimentelles SMFS mit separater Super-Memoria-Karte | Zwei flüchtige 2-KiB-Puffer; `CSAVE`/`CLOAD` zum externen Gerät, noch ohne bestätigten Hardwaretest |
| Hardware | Genio-Ports, Genio-Firmware-Interrupt und -RAM-Adressen | Eigene 6000er-Treiber und Banking; `KEY()` und OFF-Abfrage bereits vorhanden |

Eine Portierung sollte den BBCZ80-Kern und seine Betriebssystem-Einstiege
isolieren und dann **LCD/Texteditor, Tastatur, OFF, Sound/Zeit,
Bankwechsel, Dateizugriff und RAM-Layout** ersetzen. Die vorhandenen
VGLDK-Routinen und Sprite-Algorithmen sind Ausgangspunkte, aber C↔Assembler-
Aufrufkonventionen, Speicherbesitz und Interpreter-Erweiterungspunkte müssen
explizit angepasst werden. Sprites sind Softwareblits, keine belegte
6000er-Hardware-Spriteeinheit. eBASIC-Grafik verwendet eine andere
Koordinatenkonvention und ein viel kleineres Fenster; Semantik,
Clipping, Wertebereiche und Zusammenspiel mit Text sind neu festzulegen.
Vor einem Wechsel des Interpreters Kompatibilität von bestehenden
VGL-BASIC-Programmen und deren Sprite-/Tastenbefehlen testen: ähnliche
BASIC-Syntax bedeutet keine Binär- oder Sprachkompatibilität.

Für einen ersten Vergleich: gleicher einfacher Arithmetik-/Schleifentest,
Zeileneditor, `INKEY`/`KEY()`, OFF, Pixel/8×8-Sprite und Save/Load;
jeweils Codegröße pro Bank, Daten-/Stackbedarf und echte Reaktion messen.
Danach entscheiden zwischen **VGL BASIC erweitern**, **BBCZ80 portieren
und VGL-Funktionen ergänzen** oder getrennten Images. Der aktuelle Stand ist
noch kein Grund, eine der Optionen als bereits funktionierend auszugeben.

Die [eBASIC-README](https://github.com/kresp0/ebasic/blob/404a5152d1a4744d9a7b96374c2fc10c6a9cc493/README.md)
enthält widersprüchliche Angaben: Einerseits steht dort, nichts von EBASIC
sei auf echter Hardware gelaufen; andererseits berichtet sie konkrete
Hardwareerfahrungen mit der SM-Variante und häufige Hänger beim Modulwechsel.
Belastbar ist damit: umfangreiche MAME-Tests werden beschrieben, der genaue
Hardware-Teststand muss beim Autor geklärt werden; **kein GL6000SL-Test ist
belegt**. Ein Modulwechsel im eingeschalteten Zustand ist kein empfohlener
Test und laut Quelle nicht als sicher nachgewiesen.

**Lizenzen:** Eigene eBASIC-Dateien stehen laut README unter
[0BSD](https://github.com/kresp0/ebasic/blob/404a5152d1a4744d9a7b96374c2fc10c6a9cc493/LICENSE),
BBCZ80 unter
[zlib](https://github.com/kresp0/ebasic/blob/404a5152d1a4744d9a7b96374c2fc10c6a9cc493/bbcz80/licence.txt);
Herkunft, Lizenzhinweise und Kennzeichnung von Änderungen erhalten. Das
VGLDK-Repository enthält [GPLv3](../LICENSE). Vor Verteilung einer
Kombination alle betroffenen Dateien und Bedingungen prüfen. Der Name
„BBC BASIC“ ist laut eBASIC-Quelle nicht ohne Weiteres auf abgeleitete Werke
übertragbar; ein eigener Projektname ist sinnvoll.

## OneROM: ROM ja, RAM nur mit zusätzlichem Nachweis

[OneROM](https://onerom.org/) emuliert ROM-/EPROM-/EEPROM-Typen. Die aktuelle
[Fire-Familie](https://github.com/piersfinlayson/one-rom#hardware) verwendet
RP2350 und bietet 24-, 28-, 32- und 40-Pin-Varianten. ROM-Daten liegen zur
Ausgabe im internen SRAM und werden per PIO/DMA über den Bus bereitgestellt.
Das ist **internes Arbeits-RAM des OneROM**, nicht automatisch ein vom Z80
beschreibbarer RAM-Chip. Ein ROM-Image lässt sich per USB aktualisieren;
`poke live` verändert den laufenden Inhalt, dessen Änderungen laut
[CLI-Dokumentation](https://github.com/piersfinlayson/one-rom/blob/main/docs/CLI-MANUAL.md)
nicht automatisch einen Neustart überdauern.

**Wichtige Dokumentationsgrenze:** Die OneROM-README nennt auch „some SRAM“,
die [Chip-Tabelle](https://github.com/piersfinlayson/one-rom/blob/main/docs/CHIP-TYPES.md)
listet 6116 als unterstützt und 62256 als nicht unterstützt; gleichzeitig
nennen CLI-Dokumentation und
[Changelog](https://github.com/piersfinlayson/one-rom/blob/main/CHANGELOG.md)
Einschränkungen für die aktuelle Firmware, und ein
[offenes RAM-Mode-Issue](https://github.com/piersfinlayson/one-rom/issues/340)
beschreibt einen deaktivierten älteren Ansatz und noch ausstehende Arbeiten.
Die Quellen sind also nicht eindeutig genug für eine pauschale Aussage über
**alle** Versionen. Für die gewünschte Kombination „ROM plus vom GL
beschreibbares RAM auf einem OneROM“ ist im hier untersuchten aktuellen
Stand **keine einsatzbereite, für GL6000SL belegte Lösung nachgewiesen**.
Empfehlung: OneROM für ROM vorsehen und für nutzbares RAM zunächst einen
separaten SRAM-Baustein mit sauberer Selektion planen. Host-Beschreibbarkeit
einer konkreten späteren OneROM-Version separat nachweisen; ohne
Schreibsignal am Steckplatz hilft auch diese nicht.

Ein möglicher weiterer Forschungsweg ist das
[ROM Bus Control Protocol, RBCP](https://github.com/piersfinlayson/rom-bus-control-protocol):
Das OneROM-Projekt beschreibt bidirektionale Kommunikation über ROM-Buszugriffe
und einen Host-Control-Plugin. Referenz-Hostcode gibt es für 6502 und 68000,
nicht als fertige GL6000SL-/Z80-Lösung. Ob das mit der tatsächlichen
6000er-Kartendekodierung und dem Timing funktioniert und ob sich darüber
ein ESP anbinden lässt, ist offen. RBCP ist **nicht** gleichbedeutend mit
direkt beschreibbarem SRAM; als Alternative zu zusätzlichen Registern ist
es interessant, aber nicht als bewiesen vorauszusetzen.

Für einen Prototyp ist ein zum tatsächlich verwendeten ROM-Chip passender
OneROM-Typ und eine passende Konfiguration für Adressleitungen, Chip-Select,
Polarität und ROM-Banken zu wählen. Ein AT28C256-Image allein beweist
keine passende OneROM-Steckerbelegung. Manche Kombinationen benötigen
Zusatzleitungen oder abweichende Versorgung:
[Kompatibilität](https://github.com/piersfinlayson/one-rom/blob/main/docs/COMPATIBILITY.md),
[Pegel und Einschalten](https://github.com/piersfinlayson/one-rom/blob/main/docs/VOLTAGE-LEVELS.md).
Buslast, Einschaltverhalten und Antwortzeit müssen am 6000er gemessen werden;
ein OneROM-Header oder Plugin ist noch keine fertige ESP-WLAN-Schnittstelle.

## Ausgangsbasis im VGLDK

Das [GL6000SL-CRT0](../include/arch/gl6000sl/cart_crt0.s) legt den Einstieg
bei `0x8000` an und beginnt mit `55 AA 59 45` für den Autostart. Es springt
über `vgldk_init()` nach `main()`. Der
[LCD-Treiber](../include/arch/gl6000sl/lcd.h) verwendet 240 × 100 Pixel,
1 Bit pro Pixel, und standardmäßig einen Framebuffer ab `0xE000`
(3.000 Bytes). Die Tastatur läuft über den
[GL6000SL-Treiber](../include/arch/gl6000sl/keyboard.h). Die OFF-Taste muss
die Anwendung selbst erkennen und dann
[`poweroff()`](../include/arch/gl6000sl/system.h) aufrufen; das Abschalten
wurde an einem echten GL6000SL bestätigt
([Notizen](2026-11-28_gl6000sl_poweroff_session.md)).

[VGL BASIC](../examples/basic/basic.c) speichert Zeilen als Klartext: je
2.048 Bytes für Programm und flüchtiges `SAVE`-Backup. `KEY()` fragt
nichtblockierend ab; acht 8×8-Software-Sprites und Zeichenbefehle nutzen den
Framebuffer. Es gibt 26 vorzeichenbehaftete 16-Bit-Variablen, aber keine
String- oder Array-Variablen. Details und Befehle stehen in der
[BASIC-Anleitung](../examples/basic/README.md). Der
[Makefile](../examples/basic/Makefile) erzeugt ein 32-KiB-Cartridge-Image.
**Die Größe der Image-Datei ist nicht automatisch ein durchgehend nutzbares
32-KiB-CPU-Fenster.** Linker-Map, tatsächlich ausgeführte Adressen und
Bank-Umschaltung müssen zusammen geprüft werden.

Größere Programmpuffer wurden bereits erfolglos ausprobiert; insbesondere
zwei auf 4 KiB vergrößerte Puffer drängten Daten zu nahe an LCD/Stack.
Auch frühere Tokenisierungs- und LIST-Experimente scheiterten auf Hardware
([BASIC-Sitzungsnotizen](2026-09-22_basic_interpreter_session.md)).
Für mehr Speicher daher nicht einfach `PROGRAM_SIZE` erhöhen: erst
Linker-Map, Stack-Höchststand, LCD und Bankbelegung vermessen und anschließend
gezielt zusätzlichen Speicher einbinden.

## Speicher und Banking: Modell statt Schaltplan

Das [VGLDK-Systemheader](../include/arch/gl6000sl/system.h) und der
[MAME-Prestige-Treiber](https://github.com/mamedev/mame/blob/master/src/mame/vtech/prestige.cpp)
beschreiben ein bankgeschaltetes Z80-System. MAME ist ein nützliches Modell,
aber sein Quelltext nennt Banking und Cartridges selbst noch unvollständig.
Ein Prestige-PCB oder ein emulierter Kartentyp beweist weder das Pinout noch
die Betriebsbedingungen des konkreten deutschen GL6000SL.

| CPU-Fenster | MAME-Modell / VGLDK-Notizen |
| --- | --- |
| `0000–3FFF` | 16 KiB, interne ROM-Bank; Bankregister `0x50` |
| `4000–7FFF` | 16 KiB, ROM-/Cartridge-Bank; `0x51` |
| `8000–BFFF` | 16 KiB, ROM-/Cartridge-Bank; `0x52`; hier liegt der Cartridge-Einstieg |
| `C000–DFFF` | 8 KiB RAM-Fenster; `0x53` |
| `E000–FFFF` | 8 KiB RAM-Fenster; `0x54`, darunter der verwendete LCD-Framebuffer |

`0x55` steuert im MAME-Modell u. a. die Kartenauswahl; sein RAM-Modus
behandelt ausgewählte Cartridge-Fenster als schreibbar. Es gibt dort eine
ROM-/RAM-Cartridge-Auswahl und Hinweise auf eine originale 32-KiB-RAM-Karte.
**Das ist ein starkes Indiz für weitere Untersuchungen, kein Beweis**, dass
eine kombinierte ROM-/RAM-Karte gleichzeitig funktioniert oder welche
Schreibsignale tatsächlich am GL6000SL-Stecker anliegen.
Die [Standalone-Initialisierung](../include/arch/gl6000sl/standalone_crt0.s)
enthält ein experimentell ermitteltes Banking-Beispiel; Werte und Ablauf
nicht ungeprüft auf eine neue Karte übertragen.

Besonders wichtig: Ein laufender Interpreter darf sich beim Umschalten nicht
den eigenen Code, Rücksprungadresse oder benötigte Daten ausblenden. Mögliche
Lösungen sind getrennte CPU-Fenster oder kleine Umschaltroutinen in
unabhängigem RAM; beides ist erst zu entwerfen und zu testen. Auch ein großer
physischer SRAM-Chip erzeugt nicht automatisch einen großen, flachen
BASIC-Adressraum. Für Programme über mehrere Banken braucht BASIC explizite
Bankverwaltung bzw. Kopierpuffer; normale 16-Bit-Zeiger bleiben auf das
gerade eingeblendete Fenster beschränkt.

## WLAN: Cartridge-Port bevorzugt, Parallelport als Referenz

### Über den Cartridge-Port: Vorschlag, noch nicht nachgewiesen

```text
GL6000SL-Cartridge-Anschluss
       |
       +-- Adress-/Steuerdekodierung und getrennte Chip-Selects
       |       +-- OneROM / ROM: Start und BASIC-Code
       |       +-- SRAM: schneller, flüchtiger Arbeitsspeicher
       |       +-- Register/FIFO: Status, Daten, Kommandos
       |
       +-- geeignete Bustreiber/Pegelwandlung -- ESP32 oder ESP8266
                                                  |
                                             WLAN + Flash
```

Diese Darstellung ist funktional, **keine Pinbelegung**. Vor dem Schaltplan
müssen insbesondere verfügbare Adressleitungen, Datenbus, Lese- und
Schreibstrobe, Chip-Select, Bankbits, Reset, Versorgung und Timing gemessen
werden. Ein `/WAIT`-Signal und die Möglichkeit, I/O-Adressen zu dekodieren,
sind nicht vorausgesetzt. Nur wenn Schreibzyklen den Stecker erreichen, kann
ein SRAM oder ein schreibbares Datenregister direkt bedient werden.

Ein ESP soll WLAN, Weboberfläche und dauerhafte Dateien bedienen; der Z80
fragt ein **schnelles, gepuffertes und deterministisches** Hardware-Interface
ab. Bus-Lesezyklen dürfen nicht davon abhängen, dass WLAN-Firmware oder ein
ESP-Interrupt innerhalb einer angenommenen Z80-Zykluszeit reagieren. Deshalb
zunächst Register/Latches/FIFO und Statusbits, gegebenenfalls CPLD oder
dedizierter Buscontroller, nach gemessenem Timing dimensionieren. Ohne
nachgewiesenen Wait-Mechanismus müssen Lesedaten rechtzeitig bereitliegen.
Das Protokoll sollte Busy/Ready, Längen, Timeout, Prüfsumme, Fehler und
Wiederholung unterstützen. ESP32 und ESP8266 sind **nicht 5-V-tolerant**;
Pegel, Richtung, Hi-Z bei Reset und ausgeschaltetem Gerät, Stromspitzen und
Rückspeisung sind vor Anschluss zu klären. Der ESP braucht eine passende
3,3-V-Versorgung; die Stromreserve des Cartridge-Anschlusses ist unbekannt.

Die vorhandenen [BusBuddy](../include/driver/busbuddy.h)- und
[Bus-Ficker](../include/driver/busficker.h)-Treiber zeigen ein mögliches
Memory-Mapped-I/O- und Frame-Konzept, berichten aber ausdrücklich von
unzuverlässigen Les-/Schreibsignalen. Der dortige `OUT (3)`-Bankwechsel und
`0xA000` sind **kein nachgewiesenes GL6000SL-Pinout oder -Registerdesign**.
Sie dienen als Ideenquelle, nicht als direkt übernehmbarer Treiber.

### Über den Parallelport: vorhandener Vergleichspfad

Der [Wemos BASIC Store](../examples/basic/esp_basic_store/README.md) bietet
ESP8266-Firmware, Webeditor, WLAN und LittleFS-Slots; BASIC sendet bzw.
empfängt Text mit `CSAVE`/`CLOAD` über Soft-UART. Der ESP32-Pfad ist vorhanden,
aber für diese Wemos-Änderung weder kompiliert noch auf Hardware geprüft.
Das Protokoll hat keine Prüfsumme, kein ACK und keine Wiederholung;
`CLOAD` löscht das aktuelle Programm vor dem Empfang. Die
[Anschluss- und Testhinweise](2026-11-29_wemos_basic_session.md) erläutern
Pegelwandler, getrennte Versorgung, mögliche Rückspeisung und die noch
ausstehenden Tests. Das Webinterface hat keine Anmeldung; nur in einem
vertrauenswürdigen Netz betreiben.

Der Parallelport ist damit ein nützlicher **Test- und Fallbackpfad**, jedoch
keine fertige Lösung für die gewünschte freie parallele Schnittstelle.
Eine Cartridge muss ein eigenes physisches Interface und einen angepassten
BASIC-Treiber erhalten; dieselbe ESP-Firmware funktioniert nicht automatisch
an einem Memory-Mapped-Register.

## Empfohlener Versuchsplan und Entscheidungspunkte

1. **Bestandsaufnahme ohne Modifikation:** exaktes GL6000SL-Modell, vorhandene
   Cartridge(s), Steckermechanik und Stromversorgung dokumentieren. Mit
   Durchgangsprüfer und geeigneten Messmitteln Pinbelegung, Masse, Spannung
   und mögliche Stecker-Kodierung klären; Spiegelung der Steckerseiten
   beachten. Keine Fremdspannung an unbekannte Pins anlegen.
2. **Bekanntes ROM als Referenz:** mit einem bekannten VGLDK-Cartridge-Image
   Boot, Header und Lesesignale bei ausgeschaltetem/eingeschaltetem Gerät
   verfolgen. Bei 16-KiB-Grenzen prüfen, welche physischen Adress- und
   Bankleitungen wirklich wechseln. Anschluss stromlos herstellen.
3. **RAM separat beweisen:** Signale und Zugriffszeiten messen; erst dann
   SRAM mit eindeutigem Chip-Select und definiertem Schreibschutz aufbauen.
   Unterschiedliche Testmuster, Adress-Aliasing, Bankwechsel, Reset und
   Wiederanlauf prüfen. Batteriegepuffertes SRAM wäre eine weitere Option,
   benötigt aber gesondertes Schutz-/Stromkonzept und ist nicht automatisch
   dauerhaft.
4. **ROM und RAM kombinieren:** nachweisen, dass beim Boot der ROM-Header
   sichtbar ist, die CPU Code sicher weiter ausführen kann und RAM-Schreiben
   weder ROM noch andere Fenster beeinflusst. Buskonflikte und Hi-Z bei
   Reset/Power-off testen. Falls das nicht gelingt, ist OneROM + SRAM auf
   derselben Platine zwar mechanisch möglich, aber funktional noch offen.
5. **ESP-Interface ergänzen:** zunächst ohne WLAN deterministisch Register,
   FIFO, Ping, Timeouts und viele wiederholte Übertragungen testen; danach
   WLAN und persistente Dateien hinzufügen. Ggf. separate Versorgung wählen,
   bis das Strombudget des GL vermessen ist.
6. **BASIC-Entscheidung anhand von Messungen:** VGL BASIC und eBASIC mit
   identischen Programmen vergleichen; ROM-/RAM-Bedarf, Datentypen,
   Geschwindigkeit, Editor, Fehler und Lizenzen prüfen. Erst danach
   Interpreter wählen und Grafik, Tastatur, OFF, Speicher und Netzwerk
   portieren. Schließlich echte Programme, Stromzyklen, Fehlübertragungen,
   fehlendes WLAN und Datenverlustfälle auf Hardware testen.

Vor einem PCB-Entwurf bleiben als Mindestfragen: Ist `/WR` verfügbar? Welche
Cart-Bankbits und Chip-Selects liegen tatsächlich an? Gibt es einen sicheren
separaten ROM- und RAM-Bereich? Wie schnell muss das Interface antworten?
Welche Spannungen und wie viel Strom liefert der Steckplatz? Wie wird beim
Reset/Power-off Bus- und Rückspeisekonflikt verhindert? Wie viel Platz bietet
das Gehäuse? Bis zu belastbaren Messungen sind Bauteilauswahl und konkrete
Verdrahtung offen.

## Fortsetzung: vorhandene Hardware und Messvorbereitung

Stand der Unterhaltung vom 30. November 2026:

- Vorhanden sind ein GL6000SL, eine **originale RAM-Cartridge**, eine
  Opfercartridge mit OneROM, auf der bereits eigener Code auf dem 6000SL
  läuft, ein Multimeter und ein USB-Seriell-Adapter. Ein Logic Analyzer ist
  noch nicht vorhanden. Typ und Signalpegel des Seriell-Adapters sind noch
  zu klären.
- Ziel bleibt eine kombinierte Cartridge mit ROM, vom Z80 beschreibbarem RAM
  und WLAN, möglichst ohne dauerhaft belegten Parallelport. Ihre Machbarkeit
  und konkrete Schaltung sind noch nicht nachgewiesen.
- Die originale RAM-Cartridge ist ein besonders gutes Vergleichsstück:
  zunächst Modell/Beschriftung und Fotos der Cartridge, Kontakte und, sofern
  vorsichtig zu öffnen, beider Platinenseiten samt Chip-Beschriftungen
  dokumentieren. Auch OneROM-Cartridge und Parallelport fotografieren. Die
  Kontaktseiten und Blickrichtung eindeutig kennzeichnen. Vor Eingriffen
  vorhandene Daten sichern; eine Stützbatterie könnte sie erhalten.
- Erst stromlos, ohne Netzteil und Gerätebatterien, Durchgangsprüfungen und
  Leiterbahnverfolgung planen. Keine Fremdspannung an unbekannte Kontakte
  legen; Messungen unter Spannung erst nach sicherer Identifikation und
  geeignetem Messaufbau. Keine Cartridge im eingeschalteten Zustand wechseln.
  Ein Durchgang allein identifiziert die logische Funktion noch nicht.
- OneROM-Testprogramm und originale RAM-Cartridge können bei nur einem
  Steckplatz nicht ohne Weiteres gleichzeitig betrieben werden. Die
  RAM-Cartridge kann zunächst separat mit der Originalsoftware und durch
  Messungen untersucht werden. Ein möglicher Zwischenadapter oder gemeinsame
  ROM-/RAM-Hardware erfordert später einen eigenen Entwurf; nichts unter
  Spannung umstecken.

### Logic Analyzer und Parallelport

Für den Cartridge-Bus sind **16 Kanäle** komfortabler als acht, weil Daten-,
Adress- und Steuersignale gleichzeitig beobachtet werden sollen. Auch 16
Kanäle erfassen nicht zwingend alle Leitungen gleichzeitig; gegebenenfalls
mehrere reproduzierbar getriggerte Messungen durchführen. Eine konkrete Option
ist der [DSLogic Plus](https://www.dreamsourcelab.com/product/dslogic-series/):
Der Hersteller nennt 16 Kanäle, bis zu 400 MS/s und Z80-Dekodierung. Die
Höchstwerte gelten nicht automatisch gleichzeitig für alle Kanäle und
Betriebsarten. Vor dem Kauf Datenblatt, Software/PC-Kompatibilität,
Tastköpfe und insbesondere zulässige Eingangsspannungen und Schaltschwellen
für die noch zu messenden GL-Pegel prüfen. 50–100 MS/s bei ausreichend
Kanälen ist ein sinnvolles erstes Ziel, aber keine Garantie für genaue
Timingmessungen. Ein Analyzer misst digital; ein Oszilloskop ist bei
unbekannten Flanken und Signalqualität ergänzend hilfreich. Passende
Messklemmen und ein sicher zugänglicher Messpunkt oder ein späterer
Breakout sind ebenso wichtig wie das Gerät selbst.

Der Parallelport ist für die Untersuchung **optional**, kann aber
Diagnosedaten an einen PC übertragen: OneROM-Testprogramm sendet per
Software-UART, USB-Seriell-Adapter empfängt, PC speichert eine Textdatei,
die anschließend zur Auswertung geteilt wird. Kleine Ergebnisse können
alternativ auf dem Display erscheinen und fotografiert werden. Der
[Softserial-Treiber](../include/arch/gl6000sl/softserial.h) und
[BASIC-Seriellhinweise](../examples/basic/README.md) sind Ausgangspunkte,
aber konkrete Pinbelegung, Timing und Pegel müssen am eigenen Gerät geprüft
werden. Ein gewöhnliches USB-Druckerkabel ersetzt einen TTL-Seriell-Adapter
nicht automatisch. Für die spätere Verdrahtung können ein passender
DB25-Breakout und gegebenenfalls eine geeignete Pegelwandlung nötig sein;
Adaptertyp und elektrische Eigenschaften zuerst klären. Keine unbekannten
oder unverträglichen Pegel direkt verbinden, Versorgung und mögliche
Rückspeisung beachten.

### Lokales VS Code statt Codespace

Mit **lokal installiertem VS Code** und lokal geklontem Repository laufen
Terminalbefehle auf dem eigenen PC. Ein dort angeschlossener und vom
Betriebssystem erkannter USB-Seriell-Adapter kann dann grundsätzlich über
den lokalen Port (z. B. `COM3` oder `/dev/ttyUSB0`) angesprochen werden:
mit passenden Treibern, Berechtigungen und nur einem aktiven Portbenutzer.
Copilot kann geeignete lokale Befehle vorschlagen bzw. mit den verfügbaren
Berechtigungen ausführen; automatischer oder unbegrenzter Hardwarezugriff
ist dadurch nicht garantiert.

Wird dagegen VS Code Desktop **mit einem Codespace verbunden**, laufen die
Workspace-Terminalbefehle weiterhin im entfernten Codespace; der lokale
USB-Port ist dort nicht automatisch sichtbar. Alternativ lokal erfassen und
die Datei in die Sitzung hochladen. Für die nächste Sitzung zuerst Fotos,
Typ des USB-Seriell-Adapters, sein Betriebssystem und möglichst die
Beschriftung des RAM-Moduls zusammentragen; danach Messaufbau und
Testprogramm konkret festlegen.
