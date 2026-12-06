# GL6000SL Multi-Test-Cartridge (RAM, Tastatur und ROM/RAM-Dumps)

**Datenverlust möglich!** Der Nutzer meldet eine funktionierende serielle
Übertragung zum ESP; nicht alle Diagnosen und Baudraten sind hardwaregeprüft.
Das Beispiel bündelt RAM-Banktests, eine Tastaturmatrixanzeige, einen Dump
des sichtbaren ROM-Fensters, einen experimentellen internen ROM-Bankdump
und einen Snapshot der vier modellierten RAM-Bänke. Die Banking-Angaben
folgen dem lokalen MAME-Modell; sie bestätigen nicht die tatsächliche
Speicherbelegung jedes GL6000SL.

## Sicherheit und Vorbereitung

- **Interne Dateien, BASIC-Programme und Einstellungen vorher sichern.**
  Bereits der Cartridge-Start benutzt RAM, Stack und Bildschirm und kann
  Daten verändern – auch vor der Warnung.
- Der Markierungstest überschreibt je 16 Bytes pro angewählter Bank.
  Der optionale **Volltest überschreibt sämtliche 8 KiB jeder zum Test
  ausgewählten Bank**, einschließlich eventuell benutzten Arbeitsspeichers
  oder Bildschirm-RAM. Die alten Inhalte werden nicht wiederhergestellt.
  Unbekanntes Banking oder Stromausfall kann weitere Daten beschädigen.
- OneROM-Inhalt und Einstellungen sichern. Die 32-KiB-BIN ist Cartridge-ROM,
  keine OneROM-Firmware. Cartridge nur bei ausgeschaltetem Gerät einsetzen
  oder entfernen.
- Nach OFF Stromversorgung und Batterien zunächst unverändert lassen.
  **Keine Batterie entfernen**: OFF/ON beweist keinen Erhalt ohne
  Hauptbatterien oder über längere Zeit.

## Bedienung

Nach der Startwarnung zeigt das Menü diese Aktionen:

| Taste | Aktion | Datenwirkung |
|---|---|---|
| ENTER | RAM-Bankmarkierungen lesen; danach optional 16-Byte-Marker schreiben | Schreiben nur nach zweiter Bestätigung |
| F | Volltest der erkannten RAM-Bänke | Zerstört den gesamten getesteten 8-KiB-Bankinhalt |
| K | Tastaturmatrix anzeigen | Nur lesen |
| D | Sichtbares ROM-Fenster `0000–3FFF` an den ESP übertragen | Nur lesen |
| I | Interne ROM-Bänke 0–63 an den ESP übertragen | Bankregister `0x50` wird umgeschaltet; Modellannahme |
| R | RAM-Snapshot der Bänke 0–3 an den ESP übertragen | Nur lesen; laufender Programm-RAM ist enthalten |
| B | Dump-Baudrate weiterschalten: 9600 → 14400 → 19200 → 23040 | Muss zur ESP-Einstellung passen |
| T | Kurzen seriellen Übertragungstest senden | ESP zeigt Erfolg nur bei korrekten 128 Testbytes und CRC |
| ESC | RAM-Markierungen neu lesen | Nur lesen |
| OFF | Gerät ausschalten | — |

Die Dump-Baudrate startet nach jedem Cartridge-Neustart und nach dem
destruktiven Volltest bei 19200 Baud. Mit `B` zyklisch auf 23040, 9600,
14400 und zurück auf 19200 wechseln; die angezeigte Rate gilt
für die nachfolgenden ROM-/RAM-Dumps und den Test. Im ESP-Webinterface
unter **Seriell** dieselbe Rate einstellen. `T` sendet ein kurzes
Prüfmuster; bei erfolgreichem Empfang meldet die ESP-Startseite
„Serielltest erfolgreich“ samt Baudrate. Der Test erzeugt keine Dump-Datei.
Für 23040 nach dem Neustart einmal `B` drücken, im ESP ebenfalls 23040
auswählen, `T` drücken und die ESP-Startseite anschließend neu laden.
Vor jedem weiteren Versuch die Baudrate im ESP erneut speichern, damit
eine alte Erfolgsmeldung nicht mit dem neuen Testergebnis verwechselt wird.
Der ESP startet ohne gespeicherte Einstellung ebenfalls mit 19200; eine
zuvor gespeicherte andere Rate bleibt erhalten und muss gegebenenfalls
im Webinterface umgestellt werden.

Der Nutzer meldet eine funktionierende Übertragung vom 6000SL zum ESP.
Die neue Stufe 23040 ist jedoch noch nicht auf Hardware geprüft. Sie ist
die schnellste mit dem bestehenden Sender erreichbare Baudrate: Die
Verzögerungsschleife läuft bereits nur einmal. Das Z80-Modell prüft die
Bitzeiten und das Abtasten der Dump-Zeichen, ausgehend von der bisherigen
9600-Baud-Kalibrierung; elektrische Pegel und Hardware-Takt sind damit
nicht verifiziert. Bei Fehlern eine niedrigere Rate auf beiden Geräten
wählen und den Test wiederholen. Für eine sichere Beurteilung anschließend
auch einen vollständigen Dump übertragen und seine CRC-Prüfung beachten.

`D` liest die zur Laufzeit sichtbaren Adressen `0000–3FFF` (16 KiB).
`I` liest 64 Seiten zu je 16 KiB über Port `0x50`, insgesamt 1 MiB. Das
64-Bank-Modell stammt aus MAME. Die Cartridge fragt den bisherigen Wert ab,
verwendet nur Werte `0–63` und stellt den ursprünglichen Wert nach dem Dump
wieder her; trotzdem ist dieser Modus auf echter Hardware **nicht
verifiziert** und kann bei abweichender Bankbelegung hängen bleiben. Vor
dem Start erscheint eine zusätzliche Warnung. Bei etwa 9600 Baud dauert
der Transfer ungefähr 40 Minuten. Ein externer Cartridge-Dump oder
Cartridge-Hot-Swapping ist nicht implementiert.

`R` liest vier 8-KiB-Bänke aus dem modellierten Fenster `C000–DFFF` (32 KiB
gesamt), ohne den RAM-Test zu starten oder RAM-Muster zu schreiben. Der
Snapshot ist kein atomarer Hardware-Schnappschuss: In der gerade aktiven
Programm-Bank liegen Stack, globale Variablen und der Dump-Arbeitspuffer;
diese Bytes zeigen den laufenden Diagnosecode und können sich während des
Lesens ändern. Jeder RAM-Block wird einmal gelesen und mit CRC-16
übertragen; eine zweite Messung entfällt, damit sich veränderliche
Programmdaten oder gespiegelte Bänke nicht als Transportfehler ausgeben.
`R` eignet sich deshalb für einen Vorher/Nachher-Vergleich, nicht für eine
bitgenaue Sicherung des gerade laufenden Programms. Der sichtbare
E000-Bildschirm-Bereich wird nicht als zusätzlicher unabhängiger RAM
angenommen.

Der ESP prüft Blockfolge, Adresse und CRC-16, verwirft unvollständige
Transfers und speichert nur vollständig empfangene Dateien. Unter
„Dumps“ lassen sie sich herunterladen oder löschen; unter „Vergleichen“
können zwei Dumps gleichen Typs und gleicher Größe byteweise verglichen
werden. Angezeigt werden Gleichheit oder Anzahl und erste Adresse der
Abweichungen; eine seitenweise Hex-/ASCII-Ansicht zeigt beide Inhalte mit
Bank, Adresse und markierten Unterschieden. ASCII ist keine Dekodierung
von BASIC-Tokens oder proprietären Textformaten. Die Cartridge kann keinen Test am 6000SL aus der Ferne
starten; alle Tests werden am Gerät gewählt.

## Vorlagen und GL6000SL-spezifische Grenzen

Das Projekt
[kresp0/vtech-genio2000-rom-dumper](https://github.com/kresp0/vtech-genio2000-rom-dumper)
liest auf einem spanischen Genio 2000 interne ROM-Banken, externe ROMs und
Super-Memoria-SRAM. Es verwendet dafür Genio-spezifische Bankregister,
ROM/RAM-Laufzeitverlagerung und ein eigenes serielles Framing. Diese
Register und Verfahren sind **nicht** ungeprüft auf den GL6000SL übertragbar;
insbesondere Cartridge-Hot-Swapping ist hier nicht implementiert.

Die GL6000SL-Tastatur-, Power-off- und Softserial-Treiber folgen
[hotkeymuc/vgldk](https://github.com/hotkeymuc/vgldk) und den darauf
aufbauenden lokalen Tests. Das ESP-Protokoll verwendet den vorhandenen
Parallelport-Datenkanal statt eines direkten Zugriffs auf Speicherleitungen.
Der SparkFun BOB-12009 ist ein bidirektionaler Pegelwandler mit
HV/LV-Referenzen; seine konkreten Signalpegel und das UART-Timing am
6000SL müssen noch am echten Aufbau geprüft werden.

## 1. Bank-Markierungen schreiben und vergleichen

1. Neueste `out/multi-test-<UTC-Zeitstempel>.bin` als ROM-Inhalt in OneROM
   laden; die bereits für eBASIC funktionierende Konfiguration verwenden.
2. Gerät starten und bei der Warnung ENTER drücken. Die vier Auswahlen
   werden auf vorhandene Markierungen geprüft; dabei werden noch keine
   neuen Markierungen geschrieben. `OFF` schaltet aus.
3. ENTER wählen und bei der zweiten Warnung nur nach Datensicherung erneut
   ENTER drücken; ESC bricht das Schreiben ab. Der Test schreibt und liest
   je 16 Bytes bei `DF00–DF0F`.
4. **Das Ergebnis fotografieren**: Pro Zeile stehen die angewählte Bank,
   die erkannte Markierungsnummer und die zweistellige Laufnummer. Die Zahl
   verschiedener Markierungen ist ein Hinweis auf unterscheidbare Banken.

Gleiche Markierungen bei unterschiedlichen Auswahlen können auf Spiegelung
hindeuten. `KEINE/GESTOERT` bedeutet: kein vollständiges bekanntes Muster.
Die Markierungen belegen nur diese Teststellen, nicht alle 8 KiB.

## 2. Optional: Volltest

Nach Schritt 1 ohne Neustart `F` drücken und die weitere Warnung mit ENTER
bestätigen; ESC bricht ab. Der Test wählt jede **im aktuellen Lauf anhand
einer Markierung erkannte unterschiedliche Bank** einmal aus. Nicht
erkannte oder gespiegelte Auswahlen werden nicht erneut getestet.

Für jede ausgewählte Bank schreibt und prüft der Test **jedes der 8192
Bytes** mit `00`, `FF`, `AA`, `55`, dem niedrigen und dem hohen
Adressbyte. `8192 BYTES OK` bedeutet, dass diese Muster in diesem
Durchlauf für die betreffende Auswahl übereinstimmten. `FEHLER` bedeutet,
dass mindestens ein Vergleich scheiterte; `NICHT GETESTET` bedeutet,
dass diese Auswahl nicht zum Test ausgewählt war. Das Ergebnis
fotografieren und mit OFF ausschalten.

Der Volltest zerstört auch die Markierungen für den OFF/ON-Test. Er
überschreibt den laufenden Stack und läuft deshalb ohne Stackzugriffe
aus dem Cartridge-ROM; danach initialisiert er Stack und Anzeige neu.
Während der Prüfung ist OFF nicht abfragbar: **nicht unterbrechen**, bis
das Ergebnis erscheint. Ungewöhnliches Hardwareverhalten, unerwartete
Interrupts oder ein Ausfall können trotzdem zum Absturz führen.

Die Summe `OK: n X 8 KIB` zählt bestandene Banktests; sie ist **keine
garantiert nutzbare oder persistente Kapazität**. Jede Bank wird einzeln
geprüft, nicht alle Banken werden gleichzeitig mit eindeutigen Mustern
gefüllt. Teilweise Spiegelung zwischen Banken, nicht geprüfte Auswahlen,
Timingfehler und Speicherbereiche für Firmware, Bildschirm oder Stack
können die tatsächlich nutzbare Größe verringern. Die Mustertests sind
kein vollständiger Nachweis gegen jeden möglichen RAM-Fehler.

## 3. OFF/ON-Erhaltung testen

Falls zuvor der Volltest lief, Gerät mit OFF ausschalten und wieder
einschalten. Abschnitt 1 erneut ausführen, um frische Markierungen zu
schreiben. **Unmittelbares Ergebnis fotografieren**, dann OFF drücken.
Mit unveränderter Stromversorgung wieder einschalten und ENTER bei der
Warnung drücken, um die Markierungen nur zu lesen. Vor erneutem Schreiben
mit dem Foto vergleichen.

Gleiche Markierung und Laufnummer belegen nur, dass die jeweils
**16 geprüften Bytes** den gesamten Ablauf samt Firmware- und
Cartridge-Neustart überstanden haben. Ein verlorenes Muster kann auch beim
Start überschrieben worden sein. Das ist kein Nachweis einer Batterie oder
der persistenten Größe der gesamten Bank. Neue Schreibaktionen wählen eine
Laufnummer, die von zuvor erkannten Markierungen abweicht.

## 4. RAM-Snapshots vor und nach einem Test

1. Nach der Startwarnung `R` wählen, bevor ENTER die Testmarkierungen
   schreibt. Das erzeugt einen `ram-...bin`-Snapshot mit vier 8-KiB-Bänken.
2. Danach die Markierungen oder den destruktiven Volltest ausführen. Nach
   dem Markierungstest `R` im Menü wählen; nach dem Volltest `R` auf der
   Ergebnisanzeige.
3. Im ESP-Webinterface die beiden `ram-...bin`-Dateien unter
   **Vergleichen** auswählen. Das Ergebnis nennt die Anzahl der geänderten
   Bytes und die erste Bank/Adresse.

Der Vergleich enthält erwartbare Änderungen der laufenden Cartridge,
einschließlich Stack und Diagnosedaten; er beweist allein keinen
Hardwarefehler. Ein Volltest überschreibt die getesteten Bänke und ist
destruktiv. Der Snapshot ist keine Sicherung, aus der das Programm oder
gespeicherte Daten wiederhergestellt werden können.

## 5. Internes BASIC: Dump-Befund und nächster Versuch

Am 6. Dezember 2026 wurden vier jeweils 32.768 Bytes große RAM-Dumps eines
echten GL6000SL verglichen. Die Reihenfolge wurde aus ihren Zeitstempeln
abgeleitet: (1) nach dem Schreiben von RAM-Markierungen, (2) nach Neustart,
(3) nach Start ins normale Menü ohne Cartridge und anschließendem Dump
mit Cartridge, (4) entsprechend (3), aber nach Eingabe und Speichern von
`10 PRINT "hello"` im eingebauten BASIC.

| Vergleich | Unterschiedliche Bytes gesamt | Bank 0 | Bank 1 | Bank 2 | Bank 3 |
|---|---:|---:|---:|---:|---:|
| 1 → 2 | 15 | 0 | 15 | 0 | 0 |
| 2 → 3 | 3.294 | 3.246 | 48 | 0 | 0 |
| 3 → 4 | 4.389 | 3.289 | 40 | 1.060 | 0 |

Die Markierungen bei `DF00` in Bank 0, 2 und 3 überstanden den ersten
Neustart; in Bank 1 war an dieser Stelle keine Markierung sichtbar.
Nach dem normalen Menü war der Marker in Bank 0 verändert. Bank 3 war in
allen vier Dumps bytegleich. Diese Beobachtungen allein belegen weder
unabhängige physische Bänke noch eine bestimmte nutzbare RAM-Kapazität.

In Dump 4, Bank 2, stehen ab `C809` die Bytes `0A 00 B2`, gefolgt von
einem Leerzeichen und dem eingegebenen Text in Anführungszeichen. `0A 00`
passt zu Zeilennummer 10 als 16-Bit-Little-Endian-Wert. In
[kresp0s Genio-2000-Tokentabelle](https://github.com/kresp0/vtech-genio2000/blob/12516c27af713c46a26823e3719ee0313334cd29/docs/firmware/BASIC_TOKENS.md)
steht `B2` für `PRINT`; das stützt die Interpretation als tokenisierte
BASIC-Zeile. Die Tabelle betrifft jedoch den **Genio 2000**, nicht den
6000SL; vollständige Token- oder Formatkompatibilität ist nicht bewiesen.
Laut [Genio-BASIC-Analyse](https://github.com/kresp0/vtech-genio2000/blob/12516c27af713c46a26823e3719ee0313334cd29/docs/firmware/BASIC_INTERNALS.md)
ist dort das genaue Zeilenformat noch offen.

In Dump 4 steht außerdem bei Bank 2 `D5E8` lesbar `PRINT "hello"` und bei
`D534` die Zeichenfolge `10`. Das könnte ein Editor-/Anzeigepuffer oder
eine weitere Kopie sein. Der Bereich bei `C800` ist ein interessanter
Kandidat für Programmdaten, aber **dauerhafter Speicherort und Bedeutung
der Zeiger sind noch nicht nachgewiesen**. Der Snapshot bildet auch
Cartridge- und Firmware-Arbeitsdaten ab. Die Dateien trugen die Endung
`.crdownload`; ihre korrekte Länge allein belegt nicht rückwirkend eine
erfolgreiche CRC-Prüfung.

### Weiterer Test

Vorher wichtige interne Dateien und BASIC-Programme sichern; bei jedem
Cartridge-Start besteht ein Risiko für RAM-Inhalte. **Keine Marker
schreiben, keinen Volltest und kein FORMAT ausführen.** Nur `R` zum
Snapshot verwenden; Cartridge nur bei ausgeschaltetem 6000SL einsetzen
oder entfernen und die Stromversorgung unverändert lassen.

1. Ohne Cartridge ins eingebaute BASIC starten. Prüfen und notieren, ob
   das bisherige Programm per `LIST` noch angezeigt wird. Keine Änderungen
   vornehmen; ausschalten, Diagnose-Cartridge einsetzen und mit `R` einen
   Dump aufnehmen. Auf der ESP-Startseite den erfolgreichen Empfang prüfen
   und den Dump eindeutig als **Kontrolle A** notieren.
2. Noch einmal denselben Ablauf ohne BASIC-Änderung durchführen und
   **Kontrolle B** aufnehmen. A und B vergleichen: Diese Unterschiede zeigen
   einen Teil des normalen Start- und Dump-Rauschens.
3. Ohne Cartridge im eingebauten BASIC ein kleines Testprogramm mit einer
   **anderen, eindeutigen Zeichenfolge** und einer zweiten Zeile anlegen
   und unter einem neuen Namen speichern, ohne vorhandene Dateien zu
   überschreiben. Gewählten Namen, exakten Inhalt und Speicherschritte
   notieren. Ausschalten, Cartridge einsetzen und **Dump C** mit `R`
   aufnehmen.
4. C mit B vergleichen. In der Hex-/Textansicht Bank 2 bei `C800`
   (Dateioffset dezimal `18432`) und `D5E8` (`21992`) untersuchen. Prüfen,
   ob beide Zeilennummern, die neue Zeichenfolge und weitere passende
   Token auftauchen. Daten abweichender Stellen nicht automatisch als
   permanente Datei interpretieren.
5. Ohne Cartridge erneut normal starten; im eingebauten BASIC das
   Testprogramm über den verwendeten Speicherweg laden und mit `LIST`
   kontrollieren. Ohne Änderungen ausschalten, Cartridge einsetzen und
   **Dump D** aufnehmen. C und D vergleichen: Wiedererkennbare Daten
   stützen den Befund, unterscheiden aber Arbeitskopie und dauerhafte
   Ablage noch nicht sicher.
6. Für die Textverarbeitung denselben Vorher/Nachher-Ablauf mit einem
   neuen, eindeutig benannten Testdokument wiederholen. Keine bestehenden
   Dateien ersetzen. Unterschiede und genaue Schritte notieren.

Die Dumps können Firmware-Fragmente und private Inhalte enthalten. Sie
werden deshalb nicht veröffentlicht oder mit Git eingecheckt; dokumentiert
werden nur die benötigten Ergebnisse.

## Grenzen und Bauen

Falls `PORT 53 NICHT 0..3` erscheint, bricht die Cartridge ab, ohne Port
`53` umzuschalten. RAM-Snapshots lesen dieselben modellierten Werte `0–3`
kurzzeitig über eine stacklose Bank-Proberoutine; der normale Programmstack
bleibt in seiner ursprünglichen Bank. Der interne ROM-Dump nutzt Port `50`
mit den im MAME-Treiber beschriebenen Werten `0–63` und stellt den
ursprünglichen Bankwert nach Abschluss oder OFF wieder her. Diese
Bankzuordnungen und das elektrische Verhalten sind auf realer Hardware
nicht bestätigt. Port `54` und `55` werden nicht geschrieben. Interrupts
sind beim Cartridge-Start deaktiviert; NMI-Verhalten ist nicht geprüft. Bei
fehlender Anzeige oder Absturz ausschalten und den früheren OneROM-Inhalt
wiederherstellen.

RAM-Snapshots haben die Reihenfolge Bank 0–3, je `C000–DFFF`. Der aktuell
aktive Bankbereich enthält die laufende Anwendung einschließlich Stack,
globaler Variablen und Dump-Arbeitspuffer; diese Bereiche sind keine
unveränderte Momentaufnahme. RAM-Blöcke werden einmal gelesen; der ESP
prüft ihren CRC-16 gegen die übertragenen Daten. Eine zweite Lesung wird
wegen des laufenden Programms und möglicher Bankspiegelungen nicht als
Zuverlässigkeitsnachweis verwendet. Der Bereich `E000–FFFF` wird nicht als
eigenständiger zusätzlicher Speicher ausgegeben.

```sh
make -C examples/ram_test_gl6000sl cart
make -C examples/ram_test_gl6000sl check
```

Benötigt werden SDCC, `sdasz80`, Make und Python 3; für die Modelltests
zusätzlich `z80==1.2.0`. Der Build erzeugt eine zeitgestempelte 32-KiB-BIN
und behält höchstens drei davon. Modelltests decken RAM-Marker vor/nach
dem Schreiben, RAM- und ROM-Transferformat/CRCs, interne ROM-Bankumschaltung,
Wiederherstellung bei OFF, Spiegelung, Fehler während des Volltests,
Abbruch und simulierten Neustart ab. Sie belegen keine Eigenschaften
realer Hardware.

## ESP8266 und SparkFun-Pegelwandler

Die Firmware im Verzeichnis
[`examples/basic/esp_basic_store/`](../basic/esp_basic_store/) übernimmt
weiterhin die BASIC-Speicherfunktion und empfängt ROM- und RAM-Dumps über
den parallelen Druckerport. Der ESP greift **nicht** direkt auf den
Cartridge-Bus oder den RAM-Bus zu. Im Webinterface können gespeicherte
Dumps desselben Typs und derselben Größe byteweise verglichen werden.

Für den
[SparkFun Logic Level Converter BOB-12009](https://github.com/sparkfun/Logic_Level_Bidirectional)
beide Geräte ausschalten und nach Beschriftung der Platine verbinden. Bei
einem Wemos D1 mini:

| Verbindung | Richtung |
|---|---|
| Wemos `5V` (USB) | Pegelwandler `HV` |
| Wemos `3V3` | Pegelwandler `LV` |
| Wemos `GND` | Pegelwandler `GND` und GL6000SL DB25 Pin 18–25 |
| GL6000SL DB25 Pin 2 (`D0`) | `HV1` → `LV1` → Wemos `RX/GPIO3` |
| Wemos `TX/GPIO1` | `LV2` → `HV2` → GL6000SL DB25 Pin 11 (`BUSY`) |

`HV`/`LV` sind Referenzversorgungen des Wandlers; Datenpins niemals mit
Versorgungspins verwechseln. Keine 5-V-Leitung direkt an einen ESP-Eingang
anschließen. Den Wemos separat über USB versorgen. Den 1-kΩ-Pulldown aus
älteren FTDI-Anleitungen **nicht zusätzlich** an BUSY anschließen: Er kann
den Pull-up des SparkFun-Wandlers zu stark belasten. Steckeransicht,
Pinzählung, Spannungen und die konkrete Pegelwandler-Bestückung vor dem
Anschluss prüfen. Bei Übertragung nicht im Webinterface surfen; bei
Problemen zuerst beide Geräte ausschalten. Wandler/ESP nicht mit einem
ausgeschalteten 6000SL verbunden lassen, solange Rückspeisung über die
Signalleitungen nicht ausgeschlossen ist.

Der ESP startet einen Setup-Access-Point und versucht gleichzeitig, sich
mit dem gespeicherten WLAN zu verbinden. Verbinde dich mit
`VGLBASIC-Setup` (Standardpasswort `basic1234`) und öffne
`http://192.168.4.1/`. Zugang und WLAN-Passwort sind nicht gegen
unbefugten Zugriff geschützt. Zugangsdaten vor dem Einsatz im Sketch ändern
und das Gerät nicht ungeschützt ins Internet stellen.
