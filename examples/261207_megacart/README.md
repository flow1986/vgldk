# MegaCart GL6000SL – experimenteller Entwicklungsstand

Menü, eBASIC, Diagnose und ESP8266-Firmware für den **GL6000SL**. Die
Software und das kombinierte Vier-Bank-Image wurden im Z80-Modell und mit
Hosttests geprüft. Der Nutzer berichtet, dass die 64-KiB-Version auf seinem
GL6000SL startet und eBASIC sowie der RAM-Test geöffnet werden können.
Der Nutzer bestätigte am 7. Dezember 2026 mit der damaligen Firmware auf
seinem Gerät die Konsole in beide Richtungen sowie eBASIC `SAVE` und `LOAD`.
Die neue Tastatur-/Mausdiagnose vom 9. Dezember ist noch nicht auf dem Gerät
getestet. Die RAM-Erhaltungstests vom 12. Dezember und insbesondere der
neue destruktive Mustertest sind ebenfalls noch nicht auf dem Gerät getestet.
Die neue Schrift wurde nicht ausdrücklich bestätigt.
Vor dem Einsatz
vorhandene Daten sichern. Nicht für andere Genius-Modelle vorgesehen.

**Nicht aktiviert:** `SOUND` und das Dumpen einer *anderen* Cartridge per
Hot-Swap. Die VGLDK-Quellen enthalten einen experimentellen Sprachchip-Treiber,
warnen aber vor hoher Stromaufnahme und möglichen Brownouts; `SOUND` bleibt
deshalb in dieser MegaCart nicht implementiert. Es gibt keinen ESP-Piezo.
Beim Ein-Cartridge-Aufbau würde ein Wechsel im Betrieb zudem die laufende
Firmware entfernen. **Keine Cartridge unter Spannung wechseln.** Ein
Mausmenü gibt es nicht.

## Images

Die Dateinamen enthalten die UTC-Buildzeit `YYYYMMDD-HHMMSSZ`:

| Datei in `out/` | Inhalt und Ziel |
|---|---|
| `megacart-64k-…Z.bin` | 64 KiB, MegaCart für OneROM in **27C512-Modus** |
| `megacart-esp8266-…Z.bin` | Firmware für Wemos D1 mini, ESP8266 mit 4 MB Flash und 3 MB LittleFS |

Das 64-KiB-Image setzt die Cartridge-Banken `20` bis `23`
am Port `52` voraus. Ein früherer Marker-Test erkannte diese vier Werte auf
dem konkreten OneROM, aber nicht das Timing und alle Bankwechsel dieses
Images. Ein älteres 32-KiB-Diagnoseimage kann noch im Repository liegen;
es wird nicht mehr neu gebaut und enthält den neuen Test nicht. Der
ESP8266-Build nutzt ungefähr 55 % globales RAM, 85 % IRAM-Code und 34 %
Code-Flash. Der
Arduino-Bericht weist 92 % Instruktions-RAM einschließlich 32 KiB
reserviertem Cachebereich aus. Diese Werte garantieren keinen Betrieb unter
jeder WLAN-Last.

Aktuelle UTC-Builds:

| Datei | Größe | SHA-256 |
|---|---:|---|
| `megacart-64k-20261212-121035Z.bin` | 65.536 B | `57427567d82fe08b5b5cab832e5a7c84bef8926b53f7031e60950481ec20d2e3` |
| `megacart-esp8266-20261212-120816Z.bin` | 410.960 B | `8e940f51626acd32f9c9296f91c64bd5de31ce1ad1812047276021986125f0cf` |

Die MegaCart startet im Hauptmenü:

* **1:** eBASIC, 6×8-Schrift (40×12 Zeichen), mit `QUIT` zurück.
* **2:** Diagnose; in den Eingabemenüs **M** zurück, **OFF** schaltet aus.

Auch Hauptmenü und MegaCart-Diagnose verwenden die größere 6×8-Schrift.
Das separate 32-KiB-Rückfallimage behält seine bisherige Darstellung.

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
Slots 6–9 einmalig befüllt. Vorhandene Programme werden nicht überschrieben.
Bei einem Update von der vorherigen MegaCart-Firmware wird Slot 6 ergänzt,
falls er leer ist; bereits gelöschte Beispiele aus Slots 7–9 werden nicht
wiederhergestellt. Die Programme sind kompilierte binäre eBASIC-Slots:

| Slot | Programm | Verwendung |
|---|---|---|
| 6 | Sicherer RAM-Byte-Test in einem reservierten 16-Byte-Block | `LOAD "6"`; `RUN` |
| 7 | Shooter aus dem integrierten eBASIC-Demo | `LOAD "7"`; `RUN` |
| 8 | Maustest mit Cursor und rohen X/Y-/Link/Rechts-Bits | `LOAD "8"`; `RUN` |
| 9 | Dodge-Spiel mit Spieler und sieben Hindernissen | `LOAD "9"`; `RUN` |

### BASIC- und RAM-Testrezepte

Der Test in Slot 6 schreibt und liest 16 Bytes in einem Bereich, den `DIM`
für das Programm reserviert. Er prüft Schleifen, Rechnen, Bedingungen und
Bytezugriffe, ohne beliebige Systemadressen anzufassen. Die ESP-Seite
**eBASIC** zeigt den Quelltext zum Kopieren und listet das fertige Programm
in Slot 6.

```basic
10 DIM M% 15
20 FOR I%=0 TO 15:M%?I%=I%*13+7:NEXT I%
30 FOR I%=0 TO 15
40 IF M%?I%<>I%*13+7 THEN PRINT "RAM TEST FAILED AT BYTE ";I%:END
50 NEXT I%
60 PRINT "BYTE RAM TEST OK - 16 BYTES"
70 PRINT "ALLOCATED AT ";M%
80 END
```

In diesem eBASIC sind `PEEK()` und `POKE` **nicht** als BASIC-Befehle
implementiert. Der BBC-BASIC-Byteoperator `?` liest oder schreibt ein Byte
relativ zu einem Zeiger: `M%?I%` entspricht dem Byte an `M%+I%`. Das
separate VGL BASIC verwendet `PEEK`/`POKE`; seine Textslots werden von dieser
ESP-Firmware nicht mehr unterstützt. Für eBASIC-Tests nur `DIM`-reservierten
Speicher verwenden. Kein `POKE`-Ersatz auf festen Adressen wie `C000` oder
`D000`: dort können Programm, Stack, Bildschirm oder Systemdaten liegen.

Weitere sichere Prüfungen:

| Test | Vorgehen | Erwartung / Hinweis |
|---|---|---|
| eBASIC-Speicher | `LOAD "6"`, dann `RUN` | `BYTE RAM TEST OK - 16 BYTES`; prüft nur den reservierten Bereich |
| Sprite-/Tastenpfad | Slots 7 und 9 starten; mit **ESC** abbrechen | Shooter bzw. Acht-Sprite-Spiel; Laufzeit und Tasten sind hardwareabhängig |
| Maus | Slot 8 starten und die Maus bewegen/klicken | Rohwerte anzeigen; Skalierung und Polarität sind noch nicht verifiziert |
| Interner RAM | Vorher `R`, danach im Diagnosemenü `F` mit Bestätigung, anschließend nochmals `R`; ESP-Seite **Vergleichen** | `F` ist destruktiv und überschreibt RAM. Erst Dumps vergleichen, wenn beide vollständig angekommen sind |
| Seriellverbindung | Im Diagnosemenü `B` auf die gewünschte Rate und `T` drücken | 128-Byte-Test mit CRC; für Dumpverkehr stehen 9600, 14400, 19200 und experimentell 23040 Baud bereit |
| Sound-Schnittstelle | `SOUND 1,-15,53,4` eingeben | Erwartet wird **„Not implemented“**, kein Ton. Das ist nur ein Stub-Test, kein Hardware-Soundtest |

Der Test `F` beschreibt den derzeit erreichbaren RAM der Cartridge und kann
auch Programm-, Stack- und Bildschirmdaten zerstören. `R` speichert den
Zustand der vier modellierten RAM-Bank-Auswahlen, nicht automatisch ein
unverändertes RAM vor dem Start der Cartridge. Werte und Bankzuordnung sind
auf dem echten Gerät nur teilweise verifiziert.

Der Maustest zeigt die unverarbeiteten Button-Bits; deren tatsächliche
Polarität und Mausauflösung sind am Gerät noch zu prüfen. Das Dodge-Spiel
aktualisiert alle acht Hardware-Sprites in einem `SPRFRAME`. Die BASIC-
Quelltexte liegen im Unterordner `programs/`. **ESC** bricht ein laufendes
Programm ab; **OFF** schaltet das Gerät aus. Gelöschte Beispielspeicherplätze
werden nicht bei jedem Start erneut befüllt.

Für eigene Programme `SAVE "0"` bis `SAVE "9"` verwenden; der gewählte Slot
wird ersetzt. Die ESP-Seite **eBASIC** bietet für jeden Slot **Bearbeiten**,
Download und Löschen. Im Editor nummerierte Zeilen aufsteigend eingeben und
**Speichern** drücken; anschließend auf dem 6000er `LOAD "0"` und `RUN`.
Der Browser wandelt Quelltext ins eBASIC-Tokenformat um und übersetzt
vorhandene Slots zurück in Text. Zeichen außerhalb ASCII und der deutschen
Umlaute werden abgelehnt; nicht unterstützte vorhandene Daten lassen sich
nicht versehentlich als leeres Programm überschreiben. Die Umwandlung wurde
mit den vier Beispielen und dem echten Interpreter im Z80-Modell verglichen,
nicht für jedes mögliche BASIC-Programm.

VGL-BASIC-Webseiten und das alte CSAVE/CLOAD-Protokoll sind aus dieser
ESP-Firmware entfernt; alte `/slot*.bas`-Dateien im LittleFS werden dabei
nicht gelöscht. eBASIC-Slots heißen `/ebasic0.bin` bis `/ebasic9.bin`.
Für `SAVE` und `LOAD` muss am ESP **9600 Baud** gewählt und der
Webkonsolenmodus ausgeschaltet sein.

**Baudrate:** Der ESP und die MegaCart-Diagnose verwenden standardmäßig
9600 Baud; eBASIC `SAVE`/`LOAD` ist fest auf 9600 ausgelegt. Eine bereits
im ESP gespeicherte Baudrate bleibt beim Firmware-Update erhalten und muss
gegebenenfalls im Menü **Seriell** auf 9600 geändert werden. Andere
Diagnoseraten können weiterhin auf beiden Seiten gewählt werden.
Die überarbeitete Übertragung misst ein ESP-Synchronisationszeichen und
passt das Empfangstiming an. Der Nutzer bestätigte `SAVE`, `LOAD` und die
Konsole in beide Richtungen auf seinem Gerät. **Beide neuen
Images (64-KiB-MegaCart und ESP) zusammen flashen:** Das neue
Synchronisationsprotokoll ist nicht mit der vorherigen Version kompatibel.

Protokollblöcke sind mit CRC und Quittungen versehen; beim Laden wird erst
nach Größen-, CRC- und Programmstrukturprüfung das bestehende Programm
ersetzt. Das Laden benutzt vorübergehend den Bildschirm-RAM und löscht
anschließend die Anzeige. Nach einem Übertragungsfehler Status im Web
prüfen: Bei einer verlorenen letzten Quittung kann der ESP bereits
gespeichert haben. Während Transfers keine Webseiten oder WLAN-Scans
aufrufen. Der bestätigte Test betrifft 9600 Baud; andere Raten und
Langzeitbetrieb sind dadurch nicht bestätigt. `SOUND` wird derzeit
ausdrücklich als nicht implementiert gemeldet.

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
| K | Tastaturmatrix und Maus-Rohwerte anzeigen |
| P | RAM-Erhaltung: sechs Stellen einer Bank vergleichen oder nach Warnung beschreiben |
| G | Destruktiver RAM-Mustertest für die ESP-Auswertung |
| B / T | Dump-Baudrate umschalten / 128-Byte-Verbindungstest senden |
| S | Serielle Konsole auf dem 6000er |
| M / OFF | Hauptmenü / ausschalten |

### Experiment: RAM-Muster und ESP-Auswertung

**Achtung: G überschreibt alle vier Bankauswahlen `0–3` im Fenster
`C000–DFFF` vollständig**, einschließlich möglicher Dateien, Systemdaten,
Bildschirm- und Arbeitsbereiche. Alle Daten können verloren gehen; die
interne Firmware kann anschließend Dateien nicht mehr erkennen, eine
Initialisierung verlangen oder abstürzen. Ein ESP-Dump ist keine
Wiederherstellung. Nur auf einem Gerät verwenden, dessen Daten verzichtbar
sind. NMI-Verhalten, Bankauswahl und Spiegelungen sind auf diesem Gerät
nicht ausreichend verifiziert. Bei Fehlverhalten ausschalten; kein Hot-Swap.

G fragt nach Muster `1`, `2` oder `3` und verlangt zwei Bestätigungen.
Die Cartridge beschreibt die vier Auswahlen ohne Stackzugriff und startet
danach ihre Diagnose neu. Ein Wert wird aus Adresse, Bankauswahl und
Muster gebildet: `(Adress-High XOR Adress-Low XOR Bank XOR Maske) & FF`;
die Masken für Muster 1–3 sind `00`, `55`, `AA`. Spiegelnde Auswahlen
überschreiben sich dabei gegenseitig. Nach dem Neustart verändern
Bildschirm, Stack und Programm bereits wieder einen Teil des RAM.

**Pro Durchlauf einen eigenen Referenz-Dump und einen eigenen Folgedump**
erstellen; insgesamt also zwölf vollständige RAM-Dumps. Nach jedem `R`
die erfolgreiche Übertragung auf der ESP-Webseite abwarten und Dateinamen
mit Muster, Durchlauf und Phase notieren. Keine Webseite während einer
Übertragung aufrufen. Bei fehlgeschlagenem Dump den Durchlauf wiederholen.

| Durchlauf | Schreiben | Nach Referenz-Dump |
|---|---|---|
| 1 | Muster 1 | OFF, wieder einschalten |
| 2 | Muster 1 erneut | internes BASIC und Textverarbeitung ausprobieren |
| 3 | Muster 2 | OFF, wieder einschalten |
| 4 | Muster 2 erneut | internes BASIC und Textverarbeitung ausprobieren |
| 5 | Muster 3 | OFF, wieder einschalten |
| 6 | Muster 3 erneut | internes BASIC und Textverarbeitung ausprobieren |

1. MegaCart starten, Diagnose und `G` wählen, die Warnung bestätigen,
   Muster eingeben und das Überschreiben bestätigen. Nach dem automatischen
   Diagnoseneustart die Warnung bestätigen und **sofort `R`** wählen.
   Auf dem ESP den vollständigen Empfang kontrollieren und den Namen als
   Referenz für diesen Durchlauf notieren.
2. Für OFF/ON mit OFF ausschalten und mit eingesetzter Cartridge wieder
   starten. Für den internen Durchlauf ausschalten, Cartridge entfernen,
   einschalten und in BASIC bzw. Textverarbeitung mit verzichtbaren
   Testdaten arbeiten und speichern. Danach ausschalten, Cartridge
   einsetzen und wieder starten. Cartridge niemals unter Spannung wechseln;
   Hauptversorgung und Batterien unverändert lassen.
3. Im Diagnosemenü **`R`, nicht `G`** wählen, auf vollständigen Empfang
   warten und diesen Namen als Folgedump notieren. Für den nächsten
   Durchlauf wieder bei Schritt 1 beginnen.
4. Im ESP-Webinterface **RAM-Erhalt** öffnen und die zwölf unterschiedlichen
   Dateien in der richtigen Reihenfolge auswählen. Der ESP speichert einen
   Textbericht; er bleibt über die Berichtsseite abrufbar. Er enthält pro
   Lauf die Trefferzahlen und die zusammenhängenden Adressbereiche, die
   in **allen sechs Referenz- und Folgedumps** zum jeweiligen Muster passen.
   Der Bericht darf erst nach erfolgreicher Auswertung als Ergebnis gelten.

Das Ergebnis identifiziert nur **Kandidaten unter genau diesen Abläufen**.
Die interne Messung umfasst auch OFF/ON und Cartridge-Starts; sie isoliert
deren jeweilige Auswirkungen nicht. Ein nicht zum Muster passendes Byte
ist nicht notwendigerweise defekt; ein passendes Byte ist nicht automatisch
frei, unabhängig oder batteriegepuffert. Bankspiegelungen und zufällige
Übereinstimmungen sind möglich. Wiederholungen und gezielte Prüfungen der
gewählten Region sind vor einer Nutzung erforderlich. OFF/ON bei unveränderter
Versorgung beweist keine Datenerhaltung nach Ausfall der Hauptversorgung.
Textverarbeitung und BASIC bei Bedarf in zusätzlichen, getrennten
Versuchsreihen prüfen.

### RAM-Erhaltung über OFF/ON und interne Programme

**Destruktiver Versuch:** Beim Schreiben werden sechs Blöcke von je acht
Bytes in der gewählten Bank überschrieben: `C800–C807`, `CD00–CD07`,
`D200–D207`, `D500–D507`, `D900–D907` und `DD00–DD07`. **Keiner dieser
Bereiche ist als frei oder sicher nachgewiesen.** Sie können interne
Dateien, BASIC, Programme oder Systemzustand enthalten. Bisherige Dumps
zeigten BASIC-Daten insbesondere in Bank 2 bei `C800` und `D5E8`. Vorher
alle wichtigen Daten sichern und den Versuch nur mit verzichtbaren
Testdaten durchführen. Auch der Cartridge-Start selbst verändert RAM.

Die aktuelle Arbeitsbank wird beim Schreiben gesperrt. Andere Banknummern
können aber auf denselben physischen Speicher spiegeln und so trotzdem
Arbeits-RAM, Stack oder Daten zerstören und das Gerät zum Absturz bringen.
Der Test schaltet Port `53` kurz um; das verwendete Bankmodell und die
Adressauswahl sind für diesen Versuch hardwareseitig nicht abgesichert.
**Keine Batterie oder Stromversorgung entfernen.** Ein OFF/ON-Erfolg
beweist keine Funktion der Pufferbatterie bei fehlender Hauptversorgung.

1. MegaCart starten, Diagnose wählen und die Startwarnung bestätigen.
   `P` wählen; vor dem Versuch erscheint eine weitere Warnung.
2. Bank `0`–`3` und eine **zweistellige hexadezimale Laufkennung**,
   z. B. `5A`, eingeben und beides notieren. `R` liest nur, `W` schreibt
   nach einer weiteren Enter-Bestätigung; `ESC` bricht ab. Für einen
   frischen Versuch eine andere Kennung wählen.
3. Nach `W` das unmittelbare Ergebnis fotografieren: Je Adresse steht
   die Zahl der zur Bank, Stelle und Kennung passenden Bytes von acht.
   Nur `8/8` ist eine vollständige Übereinstimmung. Für weitere Banken
   `P` wiederholen; bei Spiegelung können spätere Schreibvorgänge
   frühere Marker überschreiben. Anschließend jede beschriebene Bank mit
   `P`, gleicher Bank/Kennung und `R` erneut lesen und fotografieren.
4. Mit **OFF** ausschalten, Stromversorgung unverändert lassen, wieder
   einschalten und die Marker nur mit `P` / `R` lesen. Nicht `W`, den
   Marker-Schreibtest Enter oder den Volltest `F` wählen. Ergebnisse
   fotografieren und mit dem Ausgangszustand vergleichen.
5. Für die eingebaute Textverarbeitung oder das eingebaute BASIC wieder
   ausschalten und die Cartridge **nur ausgeschaltet** entfernen; kein
   Hot-Swap. Erst die interne Anwendung starten, dann nur eigens angelegte,
   verzichtbare Testdaten unter neuem Namen speichern. Ausschalten,
   MegaCart wieder einsetzen, einschalten und `P` / `R` für dieselben
   Banken/Kennungen lesen. Texteditor und BASIC getrennt durchführen und
   nach jedem Schritt fotografieren; optional zusätzlich `R` im
   Diagnose-Hauptmenü für vollständige RAM-Snapshots zum ESP verwenden.

Ein `8/8` belegt nur, dass diese acht Bytes den **gesamten jeweiligen
Ablauf** überstanden haben. Abweichungen können durch OFF, internes
Programm, Bankspiegelung oder den erneuten Cartridge-Start entstehen.
Weder eine freie Speicherregion noch eine batteriegepufferte Kapazität
oder die Erhaltung benachbarter Bytes ist damit bewiesen. Nach dem Versuch
interne Testdateien und Gerätefunktionen kontrollieren.

### Tastatur- und Mausdiagnose

Im Diagnosemenü **K** drücken. Die Anzeige liest wie die eigenständige
Tastaturtest-Cartridge alle acht Matrixzeilen an `41` und `42`. Pro Zeile
stehen die Bits 0 bis 7 von links nach rechts: `X` bedeutet Eingang LOW,
`.` bedeutet HIGH. Der Bildschirm wird nur einmal gelöscht; anschließend
werden geänderte Zeilen aktualisiert. **Enter** oder **ESC** beendet den
Test, **OFF** schaltet aus.

`INT UDLR` zeigt die im MAME-Modell zugeordneten internen Richtungen
(oben, unten, links, rechts); `INT LR` und `EXT LR` zeigen die vermuteten
linken/rechten Tasten der internen bzw. externen Maus. Dies sind
**Modellzuordnungen, keine bestätigte Hardwarebelegung**. `EXT X`, `Y` und
`P21` zeigen die hexadezimalen Rohwerte der Ports `04`, `05` und `21`,
nicht bereits interpretierte Positionen oder Tastenzustände.
Für den Hardwareabgleich jede Taste bzw. Richtung einzeln gedrückt halten
und Veränderungen in beiden Matrixspalten und den Mauswerten notieren;
auch abweichende Zeilen sind wichtig.

Der separate eBASIC-Maustest in Slot 8 und der `MOUSE`-Befehl wurden dabei
nicht geändert; deren interne Maus und Tastenzuordnung sind weiterhin offen.
Für diese reine Cartridge-Änderung ist kein neues ESP-Flashen nötig.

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
die ESP-Einstellung muss passen. Nach Start sind 9600 Baud voreingestellt.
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
angekommen sein. Vor dem Text werden bis zu zehn Synchronisationszeichen
gesendet, bis der 6000er zum Empfang bereit ist; ohne Bestätigung wird kein
Text gesendet. Eine unvollständige Empfangszeile wird nach einer
Wartezeit verworfen; bis dahin reagiert die Konsole nicht auf ESC oder OFF.
„Roh senden (nicht MegaCart)“ ist für andere serielle Gegenstellen gedacht,
hat keine Synchronisation und ist für die MegaCart nicht zuverlässig.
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

Benötigt: SDCC mit `sdasz80`/`sdldz80`, Python 3 mit `z80`, Node.js, C++-Compiler,
Arduino CLI und ESP8266-Core. Der Build verwendet außerdem Quellen und
Prüfwerkzeuge aus `ebasic6000`, `examples/ram_test_gl6000sl` und
`rom_dumper_gl6000` desselben Repositories.

```sh
make -C examples/261207_megacart check
make -C examples/261207_megacart cart
make -C examples/261207_megacart firmware ARDUINO_CLI=/pfad/zu/arduino-cli
```

`cart` prüft Linker-Layouts, Bankwechsel, eBASIC, seriellen Empfänger,
RAM-Monitor, RAM-Erhaltung und kompletten Eigen-Dump im Z80-Modell, bevor
es die 64-KiB-Cartridge-Datei veröffentlicht. `check`
testet zusätzlich die ESP-Logik auf dem Host. Hardware- und Langzeittests
ersetzen diese Tests nicht. Pro Image-Typ wird nur die neueste
zeitgestempelte BIN behalten. Ein vorhandenes älteres 32-KiB-Image bleibt
unverändert; ein neues wird nicht erstellt. Gleichnamige Zeitstempel werden
nicht überschrieben.
