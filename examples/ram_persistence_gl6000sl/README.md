# GL6000SL: RAM-Erhaltung untersuchen

Eigenständige, **destruktive** Test-Cartridge für ein 27C512-kompatibles
64-KiB-OneROM und ESP8266 zur Speicherung und Auswertung. Sie untersucht
die Bankauswahlen `0–3` im CPU-Fenster `C000–DFFF`, jeweils 8 KiB. Ob
diese Auswahlen physisch unabhängige RAM-Bänke darstellen, ist ungeklärt.
Andere RAM-Bereiche werden nicht vollständig erfasst.

**Status:** Experimentell. Erste Dumps von einem echten GL6000SL liegen vor;
weitere Muster und der vollständige Ablauf sind noch nicht ausgewertet. Die
Software liefert nur **Kandidaten**; eine sichere freie Speicherregion oder
Batteriepufferung ist nicht bewiesen.

## Fertige Images

| Datei | Größe | SHA-256 |
|---|---:|---|
| [`ram-persistence-64k-20261217-144412-041319Z.bin`](out/ram-persistence-64k-20261217-144412-041319Z.bin) | 65.536 B | `e3dd86d31a110a207c49f1b4f5df88101411c54e42ff10a3f3f7665eb0cca948` |
| [`ram-persistence-esp8266-20261217-145730-842371Z.bin`](out/ram-persistence-esp8266-20261217-145730-842371Z.bin) | 381.072 B | `38b5a8d3a0cda304a3eba41aad2e8d0f81f0729807242d717d8df27ac299b70d` |

OneROM auf **27C512** einstellen und die gesamte Datei als Cartridge-Inhalt
flashen. Die BIN ist keine OneROM-Firmware. Beim Einschalten ohne Cartridge
startet die interne Firmware; das garantiert kein Wiederherstellen von RAM.
Auch der ESP benötigt die zu diesem Projekt gehörige Firmware. Sie ersetzt
die laufende MegaCart-ESP-Anwendung und stellt deren eBASIC-Funktionen nicht
bereit; LittleFS-Daten vor einem Firmware- oder Partitionswechsel sichern.
Die ESP-BIN ist für den D1 mini mit 4 MB Flash und 3 MB LittleFS gebaut
und wird an Adresse `0x00000` geflasht. Nicht den gesamten Flash löschen,
wenn vorhandene Daten erhalten bleiben sollen. Bei abweichendem oder noch
nicht initialisiertem LittleFS-Layout ist dessen Inhalt nicht automatisch
verfügbar; die Firmware formatiert bei einem Einbindungsfehler nicht selbst.

## Sicherheit und Grenzen

* Das Schreiben überschreibt alle vier ausgewählten RAM-Bereiche vollständig:
  auch Dateien, Firmware-Arbeitsdaten und eventuell Bildschirmdaten. Die
  interne Firmware kann anschließend eine Neuinitialisierung benötigen oder
  nicht normal starten. Ein Dump ist kein Wiederherstellungsverfahren.
* Das interne Programm liegt im ROM; **es ist nicht nachgewiesen**, dass ein
  Neustart sämtliche benötigten RAM-Strukturen automatisch wiederherstellt.
* Cartridge ausschließlich bei ausgeschaltetem 6000SL einsetzen/entfernen.
  Keine Spannung im laufenden Betrieb umstecken, keine Batterien entfernen.
  Ggf. das Gerät zurücksetzen, wenn die interne Firmware das anbietet.
* Ein ESP-Dump ist nur dann gültig, wenn der ESP den vollständigen Empfang
  mit CRC und Endmarkierung bestätigt. Die Cartridge erhält keine Quittung:
  „Transfer gesendet“ bedeutet nicht, dass die Datei angekommen ist.
* Bereits die Geräte-Firmware vor dem Cartridge-Start sowie Stack,
  LCD-Bildschirm, Variablen und Dump-Puffer verändern möglicherweise RAM.
  Der Dump ist keine ursprüngliche Momentaufnahme beim Einschalten. Die
  aktive Bank wird mitgesendet; unbekannte Spiegelungen und Bildschirmbank
  können weitere Auswahlen beeinflussen.
* Ein passendes Byte übersteht nur die konkret ausgeführten Schritte.
  Ein OFF/ON mit angeschlossener Versorgung beweist keine Pufferung bei
  ausgefallener Hauptversorgung. Ein Testprogramm oder das ROM selbst
  kann später Bereiche anders verwenden. Keine Kandidaten als garantiert
  freien Speicher interpretieren.
* Ein gültiges CRC schützt die Übertragung, nicht gegen einen verfälschten
  RAM-Inhalt. Der Block wird einmal gelesen, nicht unabhängig doppelt.
  NMI-Verhalten, Bankzuordnung, Hardwaretiming und Stromversorgung sind
  nicht ausreichend verifiziert.

## Verdrahtung

Wemos D1 mini und SparkFun BOB-12009, wie bei der MegaCart:

| Verbindung | Pegelwandler | Verbindung |
|---|---|---|
| Wemos USB-5V | HV | High-Referenz |
| Wemos 3V3 | LV | Low-Referenz |
| Wemos GND | GND | 6000SL DB25 GND, Pin 18–25 |
| 6000SL Pin 2, D0 | HV1 → LV1 | Wemos RX/GPIO3 |
| Wemos TX/GPIO1 | LV2 → HV2 | 6000SL Pin 11, BUSY |

Die aktuelle Übertragung benötigt nur 6000SL → ESP; die Gegenrichtung ist
für die vorhandene Verdrahtung mit aufgeführt. Keine 5 V direkt am ESP.
Vor Anschluss Steckerbelegung, Spannungen und gemeinsame Masse prüfen;
Rückspeisung bei ausgeschaltetem 6000SL vermeiden. Vor dem Flashen den
6000SL von TX/RX trennen. Beide Seiten nutzen 9600 Baud.

## Messprinzip

Die drei Muster bilden aus Adresse und Bankauswahl unterschiedliche Bytes:
`Low XOR Bank`, `High XOR Bank XOR 55` und
`High XOR Low XOR Bank XOR AA` (alle Werte hexadezimal). Zusammengenommen
unterscheiden sie alle modellierten Bank-/Adresskombinationen; einzelne
Muster allein tun das nicht. Die
Schreibroutine arbeitet ohne Stackzugriff, während Bank `53` umgeschaltet
ist; anschließend wird die ursprüngliche Auswahl und ein Arbeitsstack
wiederhergestellt. Nach dem Schreiben initialisiert die Cartridge LCD und
Tastatur und sendet automatisch den Referenz-Dump. Bei `R` sendet sie den
aktuellen RAM-Inhalt erneut, ohne das Muster erneut zu schreiben.

Der ESP stellt den WLAN-Zugangspunkt `VGLBASIC-Setup` mit Passwort
`basic1234` bereit; das Webinterface ist unter `http://192.168.4.1/`
erreichbar. Optional kann ein vorhandenes WLAN eingerichtet werden.
Das Interface hat keine Anmeldung und ist nur für ein vertrauenswürdiges
Netz vorgesehen.

Auf der Cartridge wählt `1`, `2` bzw. `3` das Muster. Erst nach Enter auf
der Warnseite wird geschrieben; ESC bricht ab. Der Referenz-Dump wird
sofort anschließend gesendet: **den ESP vorher für genau diesen Lauf
vorbereiten**. Nach dem manuellen Szenario `R` drücken, um den Folgedump
zu senden, und den Empfang auf dem ESP kontrollieren. Für den nächsten
Lauf muss das Muster neu geschrieben werden.

Für jede Kombination aus drei Mustern und drei Szenarien **OFF/ON**,
**internes BASIC**, **Textverarbeitung** werden ein Referenz- und ein
Folgedump benötigt: insgesamt 18 vollständig empfangene Dateien. Die
Szenarien getrennt durchführen. Bei BASIC und Textverarbeitung ist auch
das Wechseln der Cartridge und damit OFF/ON im Ablauf enthalten; die
genaue Ursache einer Änderung lässt sich daraus nicht isolieren.

1. ESP einschalten und mit dessen Webinterface verbinden. **Neues
   Experiment** anklicken. Die Cartridge
   bei ausgeschaltetem 6000SL einsetzen; 6000SL einschalten.
2. In der Zeile für Muster und Szenario **Referenzempfang vorbereiten**
   anklicken und
   warten, bis die Bestätigungsseite vollständig geladen ist. Auf der
   Cartridge die entsprechende Ziffer und Enter drücken. Nach der
   automatischen Übertragung den Erfolg im Webinterface kontrollieren.
3. Für **OFF/ON** mit eingesetzter Cartridge ausschalten und wieder
   einschalten. Für **BASIC** bzw. **Textverarbeitung** ausschalten,
   Cartridge entfernen, 6000SL einschalten, das jeweilige interne Programm
   ausprobieren und Testdaten speichern. Dann ausschalten, Cartridge wieder
   einsetzen und einschalten.
4. Im ESP dieselbe Zeile öffnen und **Danach-Empfang vorbereiten** anklicken.
   `R` auf der Cartridge startet den Folgedump. Den erfolgreichen Empfang
   auf dem ESP kontrollieren, bevor ein weiterer Durchlauf beginnt. Den
   Ablauf für jedes Muster und jedes Szenario wiederholen.
5. Über **Auswertungsbericht als Text herunterladen** den Bericht und die
   Rohdateien sichern. Fehlende oder fehlerhafte
   Transfers nicht als bestanden behandeln. Zusätzliche Wiederholungen und
   längere Ausschaltzeiten erhöhen die Aussagekraft.

Bei einem fehlgeschlagenen Transfer dieselbe Phase am ESP erneut vorbereiten
und mit `R` erneut senden, ohne das Muster neu zu schreiben. Zusätzliche
Neustarts oder Leseversuche können das Ergebnis beeinflussen und sollten
notiert werden. Wurde nach einer bereits gespeicherten Referenz doch erneut
ein Muster geschrieben, nicht mit dieser Referenz fortfahren: Für einen
vollständigen Bericht muss ein neues Experiment mit allen neun Paaren
angelegt werden. Eine Löschfunktion gibt es nicht.

Die Rohdumps lassen sich einzeln über das Webinterface herunterladen und
bei Bedarf zur weiteren Analyse bereitstellen. Sie können Firmware-Fragmente
und private Daten enthalten und sollten nicht öffentlich hochgeladen werden.
Die Dumps und das Experiment bleiben auf dem ESP gespeichert; der
Textbericht wird beim Download daraus neu berechnet und nicht als zusätzliche
Datei auf dem ESP abgelegt. Falls die Auswertung auf dem ESP beispielsweise
wegen zu wenig freiem Arbeitsspeicher scheitert, bleiben die Rohdumps für
eine spätere externe Auswertung verfügbar.
Der Bericht zeigt zusätzlich den längsten zusammenhängenden Kandidatenbereich
und ob mindestens 32 Bytes am Stück gefunden wurden.

Weitere Einzelheiten, Dateinamen und Fehlerfälle stehen in der
[ESP-Anleitung](esp_ram_persistence/README.md) und unter **Anleitung** im
Webinterface.

Ein Dump überträgt etwa 70 KiB ASCII inklusive Prüfwerten. Bei 9600 Baud
benötigen 18 Dumps bereits theoretisch mindestens 22 Minuten reine
Übertragungszeit; in der Praxis kann es länger dauern. Während einer
Übertragung keine WLAN-Scans oder sonstige parallele Bedienung starten.

## Erste Hardware-Dumps vom 17.12.2026

Für Experiment 3 liegen je ein Referenz- und ein Folgedump für Muster 1
und die Szenarien OFF/ON, internes BASIC und Textverarbeitung vor. Der
Nutzer schrieb das Muster für jedes Szenario neu. Für BASIC und
Textverarbeitung wurde nach dem Ausschalten die Cartridge entfernt, das
interne Programm gestartet und Text eingegeben; anschließend wurde nach
erneutem Ausschalten die Cartridge eingesetzt und der Folgedump erstellt.

Alle sechs Dateien sind 32.768 Bytes groß; die drei Referenzdumps sind
bytegleich. Die Dateigröße allein belegt keine fehlerfreie Übertragung.
Die Dateinamen weisen Bankauswahl 1 als aktive Bank aus. Beim Vergleich
wurden Bytes berücksichtigt, die in allen drei Referenz-/Folgepaaren dem
erwarteten Muster 1 entsprachen; auffällige mögliche Spiegelungen wurden
ausgeschlossen:

| Bankauswahl | Vorläufige Beobachtung |
|---|---|
| 0 | 833 passende Bytes; längste zusammenhängende Bereiche `DC02–DD73` (370 Bytes), `D771–D837` (199 Bytes) und `DDC0–DE72` (179 Bytes). |
| 1 | `C09C–CFD4` entsprach in allen drei Paaren dem Muster. Da die Bank aktiv war, ist sie konservativ nicht als sicherer Kandidat zu behandeln. |
| 2 und 3 | Kein längerer passender Bereich. Nach dem OFF/ON-Szenario enthielten beide Folgedumps ausschließlich Nullbytes; die Ursache ist ungeklärt. |

Im BASIC-Folgedump ist in Bankauswahl 2 ab `C800` ein tokenisiertes
Programm mit den Zeilennummern 10, 20 und 30 sowie den Texten
`"hello world"` und `"test1"` erkennbar. Vermutlich entspricht es
`10 PRINT "hello world"`, `20 PRINT "test1"` und `30 GOTO 10`;
die Tokeninterpretation ist nicht vollständig gesichert. Im
Textverarbeitungs-Folgedump steht in Bankauswahl 3 ab `C008` und `DCA0`
der Text `Textverarbeitung 1`.

Die Daten belegen, dass die Inhalte nach den beschriebenen Schritten
lesbar waren, nicht jedoch, ob oder wie sie dauerhaft gespeichert wurden.
Muster 2 und 3 sowie weitere Wiederholungen stehen aus. Keiner der
gefundenen Bereiche ist damit als frei, unabhängig oder batteriegepuffert
bewiesen. Die Rohdumps werden nicht veröffentlicht.

## Build und Modelltests

Benötigt werden SDCC/`sdasz80`, ein C++-Compiler, Python 3 mit `z80`
sowie für den ESP Arduino CLI mit ESP8266-Core. Die Cartridge verwendet
die im Repository vorhandenen GL6000SL-Bibliotheken und Buildhelfer.

```sh
make -C examples/ram_persistence_gl6000sl check
make -C examples/ram_persistence_gl6000sl cart
make -C examples/ram_persistence_gl6000sl firmware
```

`check` prüft den tatsächlichen Z80-Code unter anderem auf vollständige
Musterschreibvorgänge, Bankspiegelungen im Modell, Abbruch/Bestätigung,
das vollständige RAM-Übertragungsformat, den ESP-Aufnahmeworkflow und die
ESP-Auswertungslogik.
Dabei werden die tatsächlichen Z80-Sendedaten auch mit dem ESP-Empfänger
geprüft. `cart` erzeugt nach diesen Tests eine 64-KiB-BIN; `firmware`
baut den D1-mini-ESP mit 4 MB Flash und 3 MB LittleFS. Beide BIN-Dateien
tragen einen UTC-Buildzeitstempel.
