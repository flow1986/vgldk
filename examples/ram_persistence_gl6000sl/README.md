# GL6000SL: RAM-Erhaltung untersuchen

Eigenständige, **destruktive** Test-Cartridge für ein 27C512-kompatibles
64-KiB-OneROM und ESP8266 zur Speicherung und Auswertung. Sie untersucht
die Bankauswahlen `0–3` im CPU-Fenster `C000–DFFF`, jeweils 8 KiB. Ob
diese Auswahlen physisch unabhängige RAM-Bänke darstellen, ist ungeklärt.
Andere RAM-Bereiche werden nicht vollständig erfasst.

**Status:** Experimentell. Alle neun Muster-/Szenariopaare eines echten
GL6000SL wurden ausgewertet. Der gezielte Editor-Schreibversuch `T` und alle
sechs Längen der Editor-Textprobe `I` funktionierten laut Nutzerrückmeldung
auf echter Hardware. Von den BASIC-Injektionsproben `B` laufen die Stufen 1
bis 3 laut Nutzerrückmeldung; Stufen 4 und 5 lassen sich listen, enden bei
`RUN` aber mit `BASIC OUT OF MEMORY`. Die Software liefert nur
**Kandidaten**; eine sichere freie Speicherregion oder Batteriepufferung ist
nicht bewiesen. Die neue Tokenprobe `V` injiziert jeweils einen einzelnen
Tokenwert von `0x80` bis `0xFF` in einer eigenen BASIC-Zeile. Die
Vollscan-Version wurde auf Hardware mit `LIST` geprüft: bekannte Befehle
werden angezeigt, unbekannte Tokenwerte bleiben leer. Gegenüber der
Genio-Tabelle sind an einzelnen Stellen zusätzliche Wörter sichtbar;
`0xFB` und `0xFD–0xFF` zeigen auffällige Zeichenfolgen. Im vorherigen
Drei-Token-Test endeten alle drei Versuche mit `SYNTAX ERROR`; `LIST`
zeigte danach jeweils nur Zeilennummer 10, ohne Token-/Befehlstext.

## Fertige Images

| Datei | Größe | SHA-256 |
|---|---:|---|
| **Aktuell:** [`ram-persistence-64k-20261221-223906-509613Z.bin`](out/ram-persistence-64k-20261221-223906-509613Z.bin) | 65.536 B | `f3e85ff4545ec2ea65195d185704e6afb633c9911040f94994dc47825a8d1dbd` |
| Vorherige Version: [`ram-persistence-64k-20261221-222646-512298Z.bin`](out/ram-persistence-64k-20261221-222646-512298Z.bin) | 65.536 B | `bd4f453fb2b53edd1869ca9c931fa1c0ef62d1854106742778c042b03e4c53c1` |
| Ältere Version: [`ram-persistence-64k-20261221-215644-817751Z.bin`](out/ram-persistence-64k-20261221-215644-817751Z.bin) | 65.536 B | `86e2f93b02774a5daf9277d2d64f716b6bbdc45c610952216151c14b52b1ad8f` |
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

* Das Musterschreiben `1–3` überschreibt alle vier ausgewählten RAM-Bereiche vollständig:
  auch Dateien, Firmware-Arbeitsdaten und eventuell Bildschirmdaten. Die
  interne Firmware kann anschließend eine Neuinitialisierung benötigen oder
  nicht normal starten. Ein Dump ist kein Wiederherstellungsverfahren.
* Das interne Programm liegt im ROM; **es ist nicht nachgewiesen**, dass ein
  Neustart sämtliche benötigten RAM-Strukturen automatisch wiederherstellt.
* Die Editor-Textprobe `I` schreibt bei bestätigtem `WANG`-Header und leerem
  Zeigerbereich bis zu 7.168 Bytes in Bankauswahl 3 ab `C008`. Alle sechs
  eingebauten Längen wurden laut Nutzer im Editor lesbar bestätigt; die
  Persistenz wurde gemeldet, solange das Dokument nicht gelöscht wird. Nur
  ein entbehrliches, leeres Dokument verwenden. Sie setzt den Endzeiger und
  überschreibt den vorhandenen Hauptpuffer; es gibt keine Rücksicherung.
  Ihre punktuelle Alias-Prüfung beweist keine Unabhängigkeit der gesamten
  Bank und kann Teilspiegelungen übersehen.
* Die BASIC-Probe `B` ersetzt das aktuelle BASIC-Programm in Bankauswahl 2
  mit einer von fünf fest eingebauten Größen. Sie verlangt die `JOHN`-
  Signatur, eine andere aktive Bank und eine punktuelle Aliasprüfung, aber
  prüft nicht die alten Zeiger und verlangt kein leeres Programm. Die
  bestehende BASIC-Datei muss vorher anderweitig gesichert werden;
  fehlgeschlagene oder unterbrochene Schreibvorgänge können Daten teilweise
  überschreiben. Hardwaretests bestätigen bisher die Ausführung der Stufen
  1 und 2; bei 4 und 5 erscheint `BASIC OUT OF MEMORY`.
* Die BASIC-Tokenprobe `V` überschreibt das aktuelle Programm mit 128
  unbekannten Tokenbytes. Die Probe ist zum Anzeigen mit `LIST` gedacht;
  **nicht `RUN` ausführen**. Ein Token könnte einen unerwarteten Befehl
  auslösen, abstürzen oder RAM/Dateien verändern. Nur an einem entbehrlichen
  Gerät und mit gesicherten BASIC- und Dateidaten testen.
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

## Gezielter Editor-Test: 3 zu 4

**Achtung: experimenteller Schreibzugriff, Datenverlust möglich!** Das ist
kein allgemeiner Textimport. Er ist ausschließlich für den bestätigten
Testinhalt `Textverarbeitung 3` ausgelegt. Wichtige BASIC- und Editordaten
vorher anderweitig sichern; ein RAM-Dump lässt sich mit dieser Cartridge
nicht wiederherstellen. Der Start der Cartridge und ihre Arbeitsdaten können
bereits RAM verändern, auch wenn der Test abbricht. Die Funktion wurde im
Z80-Modell und für den konkreten Fall auch am echten Gerät geprüft.

**Hardware-Ergebnis vom 20.12.2026:** Der Nutzer bestätigt den Erfolg:
Die Änderung von `Textverarbeitung 3` zu `Textverarbeitung 4` wurde von
der internen Textverarbeitung übernommen. Beide im Dump gefundenen Kopien
wurden für diesen Versuch geändert; welche Kopie tatsächlich verwendet
wird, bleibt offen. Der Erfolg beweist weder ein vollständiges Verständnis
des Editorformats noch, dass sich beliebige oder längere Texte oder
BASIC-Programme auf dieselbe Weise schreiben lassen.

1. In der internen Textverarbeitung kontrollieren, dass der Testtext exakt
   `Textverarbeitung 3` lautet. Das entspricht dem bestätigten Inhalt des
   bisherigen Dumps. Gerät ausschalten.
2. Die **aktuelle** 64-KiB-BIN oben auf das OneROM flashen, OneROM als
   27C512 einstellen und bei ausgeschaltetem 6000SL einsetzen. Einschalten.
   Den ESP muss man für diesen Test weder anschließen noch neu flashen.
3. Im Cartridge-Menü **`T`** drücken und die Warnung mit **ENTER** bestätigen
   oder mit **ESC** abbrechen. **Niemals `1`, `2` oder `3` drücken:** Diese
   starten die großflächigen destruktiven Mustertests.
4. Bei `BEIDE BYTES GELESEN: 4` mit **OFF** ausschalten, Cartridge bei
   ausgeschaltetem Gerät entfernen und intern die Textverarbeitung öffnen.
   Prüfen, ob dort `Textverarbeitung 4` steht und BASIC weiterhin intakt ist.
   Bitte auch melden, wenn der Text unverändert bleibt oder etwas anderes
   erscheint. Die Erfolgsmeldung bestätigt nur das unmittelbare Rücklesen,
   nicht die spätere Übernahme durch die interne Textverarbeitung.

Im letzten Dump stand die vollständige Zeichenfolge inklusive abschließendem
Carriage Return zweimal in Bankauswahl 3, ab `C008` und `DCA0`. Der Test
prüft beide vollständigen Kopien und ändert jeweils nur die Ziffer an `C019`
und `DCB1` von `3` auf `4`; beide werden einzeln zurückgelesen. Deshalb
zeigt ein Erfolg nicht, welche Kopie die Textverarbeitung verwendet.
Bei abweichendem Text, aktiver oder unbekannter Bank 3 oder einem möglichen
Alias wird kein gezielter Schreibversuch ausgeführt. Die Alias-Prüfung ist
konservativ, aber nur punktuell: teilweise Spiegelungen oder sonstige
Hardwarebesonderheiten kann sie nicht ausschließen.

Bei `SCHREIBFEHLER / TEILAENDERUNG MOEGLICH` kann bereits eine Kopie
geändert sein. Kein automatisches Zurückschreiben erfolgt. Auch
`KEIN ZIELSCHREIBEN` bedeutet nicht, dass die Cartridge keinerlei sonstige
RAM-Arbeitsdaten verändert hat. Optional lassen sich vor und nach dem Test
mit `R` Dumps an den ESP senden, jeweils nach Vorbereitung eines passenden
freien Empfangsplatzes; das ist für den Schreibtest nicht erforderlich.
Ein solcher Dump ohne Musterschreiben ist kein gültiger Muster-Testbericht.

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

## Hardware-Dumps: Experiment 3

Für jedes der drei Muster liegen Referenz- und Folgedumps für OFF/ON,
internes BASIC und Textverarbeitung vor: **neun Paare, 18 Dateien**. Laut
Nutzer wurde vor jedem Szenario das jeweilige Muster neu geschrieben.
Für BASIC und Textverarbeitung wurde die Cartridge nach dem Ausschalten
entfernt, das interne Programm gestartet und Text eingegeben; nach erneutem
Ausschalten wurde die Cartridge eingesetzt und der Folgedump erstellt.

Alle Dumps sind 32.768 Bytes groß; die Referenzen desselben Musters sind
jeweils bytegleich. Die Dateigröße allein belegt keine fehlerfreie
Übertragung. Eine unabhängige Auswertung der Rohdumps reproduzierte die
Summen des ESP-Berichts. Die Dateinamen weisen in allen Dumps Bankauswahl 1
als aktiv aus; sie wurde daher konservativ ausgeschlossen. Ebenso wurden
186 Auswahl-/Adresspositionen als möglicherweise gespiegelt oder sonst
unklar markiert. Das beweist weder eine Spiegelung noch deren Abwesenheit.

| Auswertung | Kandidaten nach Ausschlüssen |
|---|---:|
| OFF/ON, alle drei Muster | 4.211 Bytes |
| BASIC, alle drei Muster | 806 Bytes |
| Textverarbeitung, alle drei Muster | 863 Bytes |
| **Alle neun Paare gemeinsam** | **787 Bytes** |

Alle 787 gemeinsamen Kandidaten liegen in Bankauswahl 0, verteilt auf
mehrere Bereiche. Die größten zusammenhängenden Bereiche:

| Bank | Bereich | Größe |
|---|---|---:|
| 0 | `DC02–DD73` | 370 Bytes |
| 0 | `D771–D837` | 199 Bytes |
| 0 | `DDC0–DE5F` | 160 Bytes |

In Bank 1 passte auch der lange Bereich `C09C–CFD4` in allen neun Paaren
zum Muster; die aktive Bank ist jedoch kein sicherer Kandidat. In Bank 2
und 3 passte **kein Byte in allen neun Paaren**. Die beiden Folgedumps des
reinen OFF/ON-Szenarios enthielten dort jeweils nur Nullbytes; ob das
Initialisierung oder eine andere Ursache ist, bleibt offen.

Im BASIC-Folgedump finden sich in Bankauswahl 2 ab `C800` unter anderem
Zeilennummern und Text eines vermutlich tokenisierten Programms. Für den
ersten Lauf wurde es als `10 PRINT "hello world"`, `20 PRINT "test1"`
und `30 GOTO 10` interpretiert; die Tokeninterpretation ist nicht
vollständig gesichert. Im Textverarbeitungs-Folgedump ist in Bankauswahl 3
ab `C008` und `DCA0` der Text `Textverarbeitung 1` sichtbar. Das beweist
weder vollständige Kenntnis des Formats noch, ob die Daten später ohne
erneutes Laden verwendet werden.
Die Rohdumps und der ESP-Bericht bleiben lokal und werden nicht
veröffentlicht.

**Bewertung:** `DC02–DD73` ist der beste bisherige zusammenhängende
Testkandidat, kein garantiert freier oder unabhängiger Speicher.
Ausschalten bei unveränderter Versorgung beweist keine Batteriepufferung;
Firmware-, Bildschirm- und Cartridge-Zugriffe können RAM verändern.
Wiederholungen, längere Ausschaltzeiten und ein gezielter Spielstandstest
stehen noch aus.

### Was wäre für Variablen möglich?

Derzeit sind **0 Bytes als frei und dauerhaft bestätigt**. Falls sich der
370-Byte-Kandidat bewährt, könnte ein eigenes Spiel beispielsweise
8 Bytes für Kennung, Version und Prüfdaten, 8 Bytes für vier 16-Bit-Zähler,
24 Bytes für 24 Inventarplätze und 8 Bytes für 64 Ja/Nein-Ereignisse
verwenden. Das wären 48 Bytes; rechnerisch blieben 322 Bytes. Das ist ein
Beispiel für ein selbst definiertes Format, nicht der Speicherbedarf von
Variablen im internen BASIC. Die 787 Bytes liegen nicht zusammenhängend
und dürfen nicht ungeprüft als ein Block genutzt werden.

### Vergleich mit dem Super-Speicher-Dateisystem

Kresp0 dokumentiert für den **Genio 2000** das
[Dateisystem der Original-Firmware auf der Super Memoria](https://github.com/kresp0/vtech-genio2000/blob/03c39dd1f4d21cd1545df3ea340c399f32ca3028/docs/firmware/SUPER_MEMORIA.md):
Es verwendet unter anderem Dateinamen, Dateitypen, Längen und 256-Byte-Blöcke.
Ein Textdokument enthält dort laut Firmwareanalyse und Emulation Zeichen in
LCD-Codierung; Zeilen enden mit `0D`. Das separate
[SMFS](https://github.com/kresp0/vtech-genio2000/blob/03c39dd1f4d21cd1545df3ea340c399f32ca3028/docs/SMFS.md)
ist dagegen ein eigenes Format für Cartridge-Programme und **nicht** das
Dateisystem der Original-Firmware.

Eine getrennte [Zusammenfassung zu Botzungs YENO-Compusavant-Untersuchung](../../info/yeno_compusavant/README.md)
beschreibt dessen abweichendes Banking und Cartridge-Verhalten; die Angaben
sind nicht als 6000SL-Pinbelegung bestätigt.

Im internen 6000SL-Dump aus Experiment 4 steht `Textverarbeitung 3` in
Bankauswahl 3 zweimal, jeweils gefolgt von `0D`. Das passt zum beschriebenen
Zeilenende, beweist aber weder dieselbe Zeichencodierung für alle Zeichen noch
ein gleiches Dateisystem. Die Genio-Kennung `55 AA EE` findet sich in keiner
der vier aufgenommenen 8-KiB-Auswahlen dieses Dumps. Das schließt ein
Dateisystem oder Verwaltungsdaten anderswo nicht aus: Der Dump erfasst nicht
den gesamten RAM, und der interne Editor-Arbeitsbereich muss kein
Dateisystem sein.

Die folgenden langen Testtexte und Zwischenstände sollen insbesondere
Zeilenenden, Sonderzeichen, Textkopien und mögliche Längenfelder vergleichbar
machen. Erst danach lässt sich untersuchen, ob und wie ein eigener Spielstand
dort sicher abgelegt werden kann. Kresp0 berichtet zudem, dass die
**Genio-Firmware** ein nicht erkanntes beschreibbares Modul ohne Rückfrage
formatieren kann; daraus folgt keine bestätigte Aussage über den 6000SL.
Wichtige Super-Speicher-Daten vor Experimenten anderweitig sichern.

## Langer Editor-Text: Format und Kapazität untersuchen

Der Editor und BASIC zeigen auf dem getesteten 6000SL keinen freien Speicher
an. Deshalb erfassen wir stattdessen den tatsächlich eingegebenen Text und
vergleichen mehrere RAM-Dumps. **Nur entbehrliche Daten verwenden:** Ein
neues oder geleertes Dokument kann bisherigen Editor-Text überschreiben.
Ein Dump ist keine Rücksicherung. Das Gerät zum Wechseln der Cartridge immer
ausschalten; Batterien und Versorgung nicht entfernen.

### Text eingeben

Ein leeres Dokument öffnen oder den vorhandenen Testtext entfernen. Zunächst
folgende 16 Zeilen exakt eingeben, jeweils mit ENTER am Ende. Die zweistellige
Zeilennummer gehört zum Text; die übrigen 20 Zeichen sind immer dieselben:

```text
0001234567890123456789
0101234567890123456789
0201234567890123456789
0301234567890123456789
0401234567890123456789
0501234567890123456789
0601234567890123456789
0701234567890123456789
0801234567890123456789
0901234567890123456789
1001234567890123456789
1101234567890123456789
1201234567890123456789
1301234567890123456789
1401234567890123456789
1501234567890123456789
```

Das sind **352 sichtbare Zeichen**, zuzüglich 16 eingegebener Zeilenumbrüche.
Sie helfen, Kopien und ihre Grenzen im Dump zu finden; Bildschirmumbrüche
müssen nicht dieselbe Darstellung im RAM haben wie ENTER.

Danach diese zusätzlichen Zeilen eingeben. Zwischen `LEER` und `A` stehen
**zwei**, vor `B` **drei** Leerzeichen; zwischen den beiden `LEER`-Zeilen
und `ENDE` eine vollständig leere Zeile lassen:

```text
ABC abc 123
PUNKT . , : ; ! ?
ZEICHEN + - * / = ( )
LEER  A
LEER   B

ENDE
```

Nur tatsächlich erreichbare Zeichen eingeben. Falls ein Zeichen nicht
verfügbar ist oder die Tastatur etwas anderes erzeugt, weglassen bzw. den
tatsächlich angezeigten Text notieren; keine unbekannte Tastenkombination
erzwingen. Groß-/Kleinschreibung und Leerzeilen möglichst genau notieren.

Für einen längeren Test unter `ENDE` genauso mit `16` bis `31` und bei
Bedarf weiter fortfahren, also beispielsweise `1601234567890123456789`.
Pro weiteren 16 vollständigen Zeilen kommen **352 sichtbare Zeichen** hinzu.
In Etappen vorgehen, solange Eingabe und Kontrolle praktikabel bleiben; bis
zur tatsächlichen Eingabegrenze fortzufahren ist optional. Bei einer
Fehlermeldung nicht weiter experimentieren, sondern Meldung, letzte
vollständige Zeile und sichtbares Verhalten notieren. Das ist dann eine
beobachtete Eingabegrenze, nicht automatisch der freie Speicher in Bytes.

### Dumps aufnehmen

Das vorhandene ESP-Programm und die aktuelle Testcartridge reichen; nichts
neu flashen. Auf dem ESP ein **neues Experiment** anlegen. Die folgenden
Plätze sind lediglich eindeutige Speicherplätze: Ihre Muster- und
Szenarionamen beschreiben hier **keinen** ausgeführten Mustertest.

| Zustand | ESP-Platz | Inhalt / Änderung |
|---|---|---|
| A0 | Muster 1, Aus/Ein, Referenz | leeres Dokument |
| A1 | Muster 1, Aus/Ein, Danach | nochmals leer, ohne Bearbeitung |
| B | Muster 1, Editor, Referenz | Zeilen `00`–`15` |
| C | Muster 1, Editor, Danach | zusätzlich Sonderzeichen und Leerzeile |
| D | Muster 2, Editor, Referenz | zusätzlich Zeilen `16`–`31` |
| E | Muster 2, Editor, Danach | wie D, nur erste `7` in Zeile `07` durch `8` ersetzen (`07` wird zu `08`) |
| F | Muster 3, Editor, Referenz | wie E, nochmals ohne Bearbeitung |
| G, optional | Muster 3, Editor, Danach | weiterer langer Text bzw. letzter erreichter Stand |

Für **jeden** Zustand: Inhalt im Editor kontrollieren und den Cursor möglichst
an dieselbe Stelle setzen, beispielsweise ans Dokumentende. Ausschalten,
Cartridge einsetzen und starten. Im Webinterface den **genannten freien
Referenz- bzw. Danach-Empfang vorbereiten**, dann an der Cartridge **`R`**
drücken. Warten und im Webinterface den erfolgreichen Empfang samt
Downloadlink prüfen. Dann ausschalten, Cartridge entfernen und den Editor
für den nächsten Zustand öffnen. Bei A1 und F nichts bearbeiten. Ein
Danach-Platz ist erst nach der zugehörigen Referenz auswählbar.

**Keine Tasten `1`, `2`, `3` oder `T` auf der Cartridge drücken.** Die
Ziffern überschreiben RAM großflächig, `T` ist ein anderer Schreibversuch.
Ein fehlgeschlagener Empfang kann auf demselben freien Platz mit `R`
wiederholt werden; zusätzliche Versuche notieren. Die Rohdateien und die
Zuordnung A0–G herunterladen und bereitstellen, nicht den Musterbericht:
Ohne Musterschreiben ist dessen Auswertung hier nicht aussagekräftig.
Die Dumps können persönliche Daten enthalten und sollten nicht öffentlich
hochgeladen werden.

Der Vergleich A0/A1 und E/F zeigt Änderungen durch den wiederholten Ablauf;
B/C/D zeigen Textwachstum, E eine gleich lange Einzelzeichenänderung.
Zusätzliche Änderungen durch Cursor, Bildschirm, Neustart und Cartridge
bleiben möglich. Aus Textkopien und Änderungen lassen sich Kandidaten für
Format, Länge und Verwaltungsdaten ableiten, aber noch kein sicherer
Spielstandsspeicher. Bevor ein Spiel so etwas benutzt, müssen Schreibzugriff,
Format, freie Kapazität, Überschneidungen und Erhalt über relevante
Anwendungswechsel und Ausschaltzyklen gesondert geprüft werden.

### Erster Dump des langen Editor-Texts

Der Nutzer hat den Testtext eingegeben und einen 32.768-Byte-Dump der vier
Bankauswahlen bereitgestellt. Beobachtungen in **Bankauswahl 3**:

* Der zusammenhängende Text liegt ab `C008` bis einschließlich `C1C2`:
  **443 Bytes**, darunter 23 Zeilenenden `0D`. Groß- und Kleinbuchstaben,
  die eingegebenen Sonderzeichen, mehrere Leerzeichen und die Leerzeile
  sind im Dump sichtbar.
* Bei `C004–C005` steht der Little-Endian-Wert `C008`, bei `C006–C007`
  der Wert `C1C3`, also die Adresse unmittelbar nach dem letzten `0D`.
  Im früheren kurzen Dump waren es `C008` und `C01B`, ebenfalls passend
  zu Anfang und Ende des Texts. **Mögliche Textzeiger**, noch nicht
  unabhängig als solche bestätigt.
* Ab `DCA0` stimmen 167 Bytes mit dem Textende ab `C11C` überein, bis
  einschließlich des letzten Zeilenendes. Zweck und Aktualisierung dieser
  Teilkopie sind noch unbekannt; sie ist keine vollständige zweite Kopie.
* Auf Zeile `13` folgen `15` und `16`. Der Nutzer bestätigte, die `14`
  beim Eingeben vergessen zu haben; daraus folgt kein Editorfehler.

### Weitere Editor-Dumps: Zeile 14, Sonderzeichen und leeres Dokument

Vier weitere 32.768-Byte-Dumps wurden am 21.12.2026 verglichen. Die
Dateinamen `p1-editor-ref/after` und `p2-off-ref/after` bezeichnen die
bereitgestellten Aufnahmen; die Muster-/Szenarionamen sind keine Aussage
über einen Musterschreibtest.

* In `p1-editor-ref` enthält der Text `ENDF`, aber Zeile `14` fehlt. In
  `p1-editor-after` ist Zeile `14` eingefügt und `ENDF` unverändert. Der
  Textbereich wächst von `C008–C1C2` (443 Bytes, 23 `0D`) auf
  `C008–C1D9` (466 Bytes, 24 `0D`); der Endzeiger ändert sich passend von
  `C1C3` auf `C1DA`. Der Vergleich umfasst 289 geänderte Bytes insgesamt,
  davon 198 in Bankauswahl 3. Die zusätzlichen Änderungen außerhalb des
  zusammenhängenden Texts können auch Laufzeit- und Cartridge-Arbeitsdaten
  enthalten.
* In `p2-off-ref` reicht der Textbereich von `C008` bis `C220` (536 Bytes)
  und enthält Sonderzeichen, Leerzeile und Umlaute. Die Bytes
  `84 94 81 8E 99 9A` entsprechen `ä ö ü Ä Ö Ü` in einer
  Ein-Byte-Kodierung (CP437-kompatibel); der Text ist nicht UTF-8. Die
  letzte Zeichenfolge `ende2` endet vor dem Endzeiger ohne abschließendes
  `0D`.
* In `p2-off-after` sind Anfangs- und Endzeiger beide `C008`, passend zu
  einem leeren Dokument. Der frühere Haupttext ab `C008` ist im Dump
  trotzdem bytegleich noch vorhanden. Ein weiterer Bereich ab `DCA0`
  ändert sich; seine Funktion ist weiterhin ungeklärt. Das leere Dokument
  scheint daher zumindest in diesem Versuch durch Verwaltungsdaten bzw.
  Zeiger markiert zu werden und nicht durch vollständiges Löschen des
  Hauptpuffers.
* In allen vier neuen Dumps steht `WANG` bei `C000`; bei `C004–C007`
  stehen die als Anfangs- und Endzeiger interpretierbaren Little-Endian-
  Adressen. Zusammen mit den früheren kurzen Textdumps ist das ein
  wiederholtes Formatindiz, aber noch keine bestätigte Spezifikation.
  Der Vergleich `p2-off-ref → p2-off-after` umfasst 790 geänderte Bytes,
  davon 90 in Bankauswahl 3 und 699 in Bankauswahl 0; nicht alle Änderungen
  lassen sich dem Editor zuordnen.

### Editor-Textprobe `I`: variable Testlängen

Die aktuelle Cartridge enthält im Hauptmenü **`I: TEXT-LAENGE TEST`**.
Die Texte sind fest in der Cartridge hinterlegt bzw. werden dort erzeugt;
für diese Versuche ist **kein ESP-Rückkanal** nötig. `T` bleibt der
separate, hardwarebestätigte Test `Textverarbeitung 3` → `4`.

Die `I`-Probe verlangt ein leeres, entbehrliches Dokument und prüft vor dem
Schreiben in Bankauswahl 3 den Marker `WANG`, Anfangs- und Endzeiger
`C008`, dass Bank 3 nicht die aktive Bank ist sowie eine punktuelle
16-Byte-Aliasprobe. Bei Abweichung wird der gezielte Textschreibvorgang
abgebrochen. Danach schreibt sie ab `C008` und aktualisiert den Endzeiger
bei `C006–C007`; der Anfangszeiger bleibt `C008`. Der Bereich um `DCA0`
wird nicht beschrieben, weil dort eine weitere, noch ungeklärte Kopie oder
Editorstruktur beobachtet wurde. Jeder Byte-Schreibvorgang wird direkt
zurückgelesen. Die Modelltests decken Abbruch, falschen Header, nichtleeres
Dokument, aktive/aliasverdächtige Bank sowie alle sechs Längen ab.

**Hardware-Ergebnis laut Nutzerrückmeldung:** Alle sechs Größen wurden im
internen Editor lesbar bestätigt. Der geschriebene Text blieb dort erhalten,
solange das Dokument nicht gelöscht wurde. Damit ist für diesen Ablauf
belegt, dass der Editor den ab `C008` geschriebenen Text mit dem Endzeiger
bei `C006–C007` übernimmt. Es ist kein Beweis für einen allgemeinen
Dateiimport, UTF-8-Kodierung, beliebige Zeichen oder einen sicheren
Speicherbereich außerhalb dieser Probe. Als zusätzliche, nicht kontrollierte
Beobachtung blieb der 7-KiB-Text laut Nutzerrückmeldung auch nach mehreren
Neustarts und BASIC-RAM-Injektionstests erhalten; danach wurde die interne
Textverarbeitung geöffnet. Das stärkt den Hinweis auf Persistenz über diese
Abläufe, ersetzt aber keinen gezielten Aus-/Einschalttest mit dokumentierten
Bedingungen.

| Taste | Textlänge | Inhalt |
|---|---:|---|
| `1` | 64 Bytes | 4 Zeilen |
| `2` | 256 Bytes | 16 Zeilen |
| `3` | 1.024 Bytes | 64 Zeilen |
| `4` | 4.096 Bytes | 256 Zeilen |
| `5` | 6.144 Bytes | 384 Zeilen |
| `6` | 7.168 Bytes | 448 Zeilen |

Jede Zeile ist 15 ASCII-Zeichen (`VGLDK LINE 0000` fortlaufend) plus
Carriage Return `0D`, also 16 Bytes. Vor **jeder** Größe ein neues leeres
Dokument anlegen, Cartridge ausgeschaltet einsetzen und `I` sowie die
gewünschte Taste wählen. Nach der Bestätigungsseite mit ENTER schreiben;
danach OFF, Cartridge ausgeschaltet entfernen und die Textverarbeitung
prüfen. Die Größen aufsteigend testen und bei Fehlverhalten abbrechen. Für
den nächsten Größenversuch erneut ein leeres Dokument anlegen. Ein erfolgreich
angezeigter Text beweist nur, dass diese Länge in diesem Ablauf übernommen
wurde; die Cartridge misst nicht automatisch die Editor-Maximallänge. Laut
Nutzerrückmeldung sind genau diese sechs Versuche auf dem echten Gerät
erfolgreich gewesen.

Der Abstand von `C008` bis zum beobachteten Bereich `DCA0` beträgt 7.320
Bytes. Die größte eingebaute Probe endet bei `DC08` und lässt 152 Bytes
Abstand zu `DCA0`. Vom Start `C008` bis zum Ende des 8-KiB-Fensters `E000`
liegen rechnerisch 8.184 Bytes; das ist **keine** Aussage über freie oder
nutzbare Editor-Kapazität. Selbst ein Erfolg bei 7.168 Bytes belegt daher
nicht die Maximallänge. Die getestete Grenze der Textverarbeitung bleibt
unbekannt. Teilspiegelungen und unbekannte Verwaltungsdaten bleiben ein
Risiko; die Aliasprobe vergleicht nur einen kleinen Ausschnitt. Die Rohdumps
gehören nicht ins öffentliche Repository.

## BASIC-Testinjektion `B`

**Destruktiver, teilweise hardwareerprobter Test:** `B` ersetzt das aktuelle
BASIC-Programm im RAM der Bankauswahl 2. Die Stufen 1–3 wurden auf Hardware
ausgeführt; 4 und 5 lassen sich listen, scheitern bei `RUN` jedoch mit
`BASIC OUT OF MEMORY`. Die genaue BASIC-Speicherverwaltung ist weiterhin
nicht vollständig verstanden. Vor dem Versuch wichtige Programme
anderweitig sichern und nur ein entbehrliches Gerät/Testprogramm verwenden.
Es gibt keinen Rollback; ein Abbruch oder Schreibfehler kann das bisherige
Programm teilweise überschreiben. Die Probe schreibt nicht in eine
Super-Speicher-Datei.

### Abgeleitetes Format und Grenzen

Ein echter Mehrzeilen-Dump deutet auf folgende Struktur in Bank 2 hin; sie
ist **noch keine bestätigte 6000SL-Spezifikation**:

* `C800–C803`: ASCII-Kennung `JOHN`; `C804–C805`: Little-Endian-Endadresse;
  `C806`: `00`; `C807–C808`: Little-Endian-Zeiger des ersten Links.
* Der erste Zeilenrecord beginnt bei `C809`. Er enthält eine
  Little-Endian-Zeilennummer, Token-/Textbytes und `00` als Record-Ende.
  Darauf folgt ein 16-Bit-Link, der auf das Ende des nächsten Zeilenrecords
  zeigt; der letzte Link ist `0000`. Die Endadresse zeigt unmittelbar hinter
  diesen letzten zwei Nullbytes.
* `B2` für `PRINT` und `8D` für `GOTO` stimmen mit der herangezogenen
  [Genio-2000-Tokentabelle](https://github.com/kresp0/vtech-genio2000/blob/12516c27af713c46a26823e3719ee0313334cd29/docs/firmware/BASIC_TOKENS.md)
  überein. Das ist ein Hinweis, keine Garantie der Tokenkompatibilität mit
  dem 6000SL. Die ursprünglichen Befunde stehen in
  [`ram_test_gl6000sl/README.md`](../ram_test_gl6000sl/README.md).
* `D534` und `D5E8` sind in den Dumps als mögliche Arbeits-/Anzeigebereiche
  aufgefallen; ihre Funktion ist ungeklärt. Die Probe hält den Programmschluss
  konservativ vor `D534`. 128 Zeilen belegen 3.081 Bytes einschließlich
  9-Byte-Header und enden bei `D409` (299 Bytes vor `D534`). 140 Zeilen
  belegen 3.369 Bytes und enden bei `D529` (11 Bytes vor `D534`). Das ist
  eine vorsichtige obere Teststufe, **keine gemessene BASIC-Maximallänge**.

### Eingebaute Programme

Im Hauptmenü `B` wählen. Vor dem Schreiben prüft die Cartridge nur die
`JOHN`-Signatur, dass Bank 2 nicht aktiv ist, und einen punktuellen
16-Byte-Aliasvergleich. Sie prüft **nicht** die alten BASIC-Zeiger und
verlangt nicht, dass das Programm leer ist: Ein bestehendes Programm wird
überschrieben. Bei fehlgeschlagener Signatur-/Bank-/Aliasprüfung wird kein
gezielter Zielschreibvorgang gestartet. Die Prüfungen können Teilspiegelungen
nicht ausschließen. Die Auswahl verlangt zwei ENTER-Bestätigungen.

| Taste | Programm | RAM-Bedarf inkl. Header |
|---|---|---:|
| `1` | `10 PRINT "hello world"` / `20 PRINT "test"` / `30 GOTO 10` | 51 B |
| `2` | 16 Zeilen `PRINT "BASIC TEST 0000"` bis `... 0015` | 393 B |
| `3` | 64 Zeilen, fortlaufende vierstellige Kennung | 1.545 B |
| `4` | 128 Zeilen, fortlaufende vierstellige Kennung | 3.081 B |
| `5` | 140 Zeilen, fortlaufende vierstellige Kennung | 3.369 B |

**Hardware-Ergebnis laut Nutzerrückmeldung:** Stufen `1` und `2` werden
sowohl mit `LIST` angezeigt als auch mit `RUN` ausgeführt. Stufe `3`
(64 Zeilen, 1.545 B) läuft ebenfalls ohne Fehler. Stufen `4` und `5`
(128/140 Zeilen) werden mit `LIST` angezeigt, aber `RUN` meldet
`BASIC OUT OF MEMORY`. Damit ist bei diesen Testprogrammen 64 Zeilen/
1.545 B ausführbar, während 128 Zeilen/3.081 B bereits zu groß für `RUN`
sind. Die genaue Speicheraufteilung bzw. Ursache der Grenze ist ungeklärt;
`LIST`-Lesbarkeit allein garantiert keine Ausführbarkeit.

Die drei kurzen Zeilen sind das angefragte Beispiel. **Achtung:** `GOTO 10`
läuft unbegrenzt; `RUN` für Stufe `1` daher nur ausführen, wenn das Gerät
anschließend ausgeschaltet werden darf. Stufe `2` läuft nach 16 PRINT-Zeilen
aus; Stufe `3` läuft nach 64 PRINT-Zeilen aus. Stufen `4` und `5` nicht
erneut mit `RUN` testen; laut bisherigem Hardwaretest endet das mit
`BASIC OUT OF MEMORY`.

Vorher das vorhandene Programm sichern. Gerät ausschalten, Cartridge
einsetzen und starten. Im Cartridge-Menü `B` sowie eine Stufe wählen, den
Warnhinweis zweimal mit ENTER bestätigen und auf `BASIC-PROGRAMM OK` warten.
Bei einer Abweisung nicht versuchen, die Guards zu umgehen. Danach
ausschalten, Cartridge entfernen und internes BASIC starten. Zuerst mit
`LIST` prüfen, ob Zeilen, Nummern und Texte stimmen. Auch ein lesbares
Listing beweist weder Ausführbarkeit noch Pufferung nach Neustart oder
Speicherung. Ergebnisse und eventuelle Fehlermeldungen dokumentieren. Die
Rohdumps nicht ins Repository übernehmen.

## BASIC-Tokenprobe `V`

Die Cartridge injiziert alle 128 Bytewerte `0x80–0xFF`, jeweils allein als
Token in einer eigenen BASIC-Zeile. Das ergibt Zeile `10` mit Token `0x80`,
Zeile `20` mit `0x81`, bis Zeile `1280` mit `0xFF`. Werte unter `0x80` sind
in diesem Format normale ASCII-/Steuerbytes und keine Ein-Byte-Token aus
dem untersuchten Bereich. Das Programm belegt 777 Bytes inklusive Header
und Linkwörtern und endet bei `CB09`.

Die aktuelle Cartridge-Version schreibt den Scan im Hauptmenü über `V`,
danach Auswahl `1` und zwei ENTER-Bestätigungen. Wie bei `B` prüft sie
`JOHN`-Signatur, aktive Bank und einen punktuellen Aliasvergleich. Sie
überschreibt das bestehende BASIC-Programm in Bankauswahl 2; vorher sichern.
Nach `TOKENSCAN OK` ausschalten, Cartridge bei ausgeschaltetem Gerät
entfernen und das interne BASIC starten. **Nur `LIST` verwenden, nicht
`RUN`.** Das Listing soll zeigen, ob zu einzelnen Tokenbytes ein Text
erscheint oder nur die Zeilennummer sichtbar ist. Die Cartridge selbst
prüft nur, ob die geschriebenen RAM-Bytes zurückgelesen werden konnten.

Die Probe dient der Anzeige, nicht der Ausführung unbekannter Befehle.
Sollte `LIST` hängen oder abstürzen, abbrechen und das Ergebnis notieren.
Jeder Token steht in einer eigenen Zeile, damit ein problematischer Eintrag
die übrigen nicht schon durch `RUN` ausführt; ungewöhnliches Verhalten im
`LIST` ist trotzdem möglich. Die Probe stellt das vorherige BASIC-Programm
nicht wieder her.

**Ergebnis der vorherigen Drei-Token-Version:** `0x85`, `0xA2` und `0xA3`
wurden jeweils als `TOKEN(10)` injiziert. Laut Nutzerrückmeldung ergaben
alle drei beim `RUN` einen Syntaxfehler; `LIST` zeigte danach nur Zeile
`10`, ohne Token-/Befehlstext. Diese Werte stammen aus leeren bzw. RAM-Stub-
Einträgen der verwandten
[Genio-2000-Tokentabelle](https://github.com/kresp0/vtech-genio2000/blob/12516c27af713c46a26823e3719ee0313334cd29/docs/firmware/BASIC_TOKENS.md).
Der 6000SL-Test hat damit keinen dieser drei als ausführbaren Befehl
bestätigt. Er beweist weder, dass die gesamte Tokenliste inkompatibel ist,
noch liefert er eine `VOICE`-Token-ID; `VOICE(10)` wurde bei direkter
Eingabe mit einem Fehler abgewiesen.

**Hardware-Ergebnis des Vollscans laut Nutzerrückmeldung:** Mit `LIST`
wurden die bekannten Befehle normal angezeigt; bei unbekannten Tokens
erschien nur die Zeilennummer mit leerer Befehlszeile. Die ausgedruckten
Seiten sind [Seite 1](../../info/gl6000sl_rom_analyse/gl6000sl-basic-tokenliste-llist-seite-1.jpg)
und [Seite 2](../../info/gl6000sl_rom_analyse/gl6000sl-basic-tokenliste-llist-seite-2.jpg).
Aus der Nummerierung ergibt sich `Token = 0x80 + Zeilennummer / 10 - 1`.
Besonders auffällige Einträge:

| BASIC-Zeile | Tokenbyte | `LIST`-Ausgabe |
|---:|---:|---|
| `220` | `0x95` | `LSE` (so auf dem Ausdruck erkennbar; möglicherweise fehlt/verschwindet das erste `E` von `ELSE`) |
| `460` | `0xAD` | `PSET` |
| `470` | `0xAE` | `PRESET` |
| `1020` | `0xE5` | `PGET` |
| `1240` | `0xFB` | `JID$` (Ausdruck auf dem Foto; Bedeutung nicht identifiziert) |
| `1260` | `0xFD` | `.]LB` |
| `1270` | `0xFE` | `!\5A` |
| `1280` | `0xFF` | `IAs` |

Der Vergleich mit kresp0s
[Genio-2000-Tokentabelle](https://github.com/kresp0/vtech-genio2000/blob/12516c27af713c46a26823e3719ee0313334cd29/docs/firmware/BASIC_TOKENS.md)
zeigt eine starke gemeinsame Struktur: Die sichtbaren Standardbefehle und
Operatoren stimmen größtenteils überein, einschließlich der Marker bei
`0x80–0xBB`, der Operatoren und der Funktionen bis `0xFA` (`MID$`). Die
Genio-Tabelle markiert `0xAD`, `0xAE` und `0xE5` jedoch als leere Einträge;
der 6000SL-Ausdruck zeigt dort `PSET`, `PRESET` und `PGET`. Das ist ein
konkreter Hinweis auf Modell-/ROM-Varianten und macht kresp0s Tabelle für
den 6000SL nützlich, aber nicht vollständig übertragbar.

Die Zeichenfolgen `JID$` bei `0xFB` und `.]LB`, `!\5A`, `IAs` bei `0xFD–0xFF`
liegen außerhalb des von kresp0 dokumentierten Textbereichs, der bei
`0xFA` endet. Sie könnten aus einer Tabellenüberschreitung oder
Fehlinterpretation stammen; die genaue Ursache ist nicht bestätigt. Auch
`LSE` bei `0x95` sollte am Ausdruck/Originalgerät geprüft werden, bevor es
als abweichender Tokenname gilt. `LIST` belegt hier nur die angezeigte
Token-Dekodierung; für `PSET`, `PRESET` oder `PGET` ist damit noch keine
Ausführbarkeit bestätigt und es ergibt sich weiterhin kein `VOICE`-Token.
Vom 128-Zeilen-Scan wurde kein `RUN`-Ergebnis erhoben; ihn nicht mit `RUN`
testen.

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
die BASIC-Testprogramme einschließlich aller 128 Tokenzeilen, das
vollständige RAM-Übertragungsformat, den ESP-Aufnahmeworkflow und die
ESP-Auswertungslogik.
Dabei werden die tatsächlichen Z80-Sendedaten auch mit dem ESP-Empfänger
geprüft. `cart` erzeugt nach diesen Tests eine 64-KiB-BIN; `firmware`
baut den D1-mini-ESP mit 4 MB Flash und 3 MB LittleFS. Beide BIN-Dateien
tragen einen UTC-Buildzeitstempel.
