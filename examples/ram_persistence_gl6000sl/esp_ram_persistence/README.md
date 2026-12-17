# Eigenständiger GL6000SL-RAM-Erhaltungsrekorder

Dieses ESP8266-Projekt empfängt den `GL6RAM1`-Datenstrom des eigenständigen
RAM-Erhaltungs-Cartridges und wertet neun unabhängige Muster-/Szenariopaare
offline auf dem ESP aus.

**Achtung: Die Musterwahl 1, 2 oder 3 überschreibt sämtliche RAM-Bereiche
der Bankauswahlen 0–3, einschließlich möglicher Dateien und Systemdaten.**
Vorher alles sichern und nur Geräte mit entbehrlichen Daten verwenden. Ein
Dump ist keine Wiederherstellung. Hardwareverhalten und Bankzuordnung sind
nicht nachgewiesen. Hauptversorgung und Batterien unverändert lassen und das
Cartridge niemals unter Spannung wechseln.

## Bauen und anschließen

ESP8266-Arduino-Core, D1 mini mit 4 MB Flash und die Einstellung
**4MB (FS:3MB OTA:~512KB)** mit LittleFS verwenden. Beispiel vom
Repository-Hauptverzeichnis aus:

```
arduino-cli compile --fqbn esp8266:esp8266:d1_mini:eesz=4M3M examples/ram_persistence_gl6000sl/esp_ram_persistence
```

Den Sketch ohne Löschen des Dateisystems hochladen. Bei der erstmaligen
Einrichtung kann ein ausdrücklich initialisiertes LittleFS erforderlich
sein; vorhandene Daten vorher sichern. Die Firmware formatiert bei
Einbindungsfehlern nicht automatisch. Eine Änderung der Flash-Aufteilung kann
vorhandene Daten unzugänglich machen oder überschreiben: Vor dem Flashen
sichern und die Aufteilung prüfen.

### Leeres LittleFS bei Bedarf einmalig einrichten

Nur wenn noch kein passendes Dateisystem vorhanden ist und die darin
liegenden Daten ausdrücklich nicht mehr benötigt werden: **Das folgende
Überschreiben löscht die gesamte LittleFS-Partition**, einschließlich
gespeicherter Dumps und WLAN-Einstellungen. Bei einem Einbindungsfehler
mit möglicherweise wichtigen Daten erst sichern bzw. Fehler untersuchen,
nicht vorschnell initialisieren.

Für das obige D1-mini-Layout mit ESP8266-Core 3.1.2 kann ein leeres
Dateisystem mit dessen `mklittlefs` und einem installierten `esptool`
erstellt und ab Flash-Adresse `0x100000` geschrieben werden. Beispiel
unter Linux; Pfad zum `mklittlefs` des installierten ESP8266-Cores und den
seriellen Port anpassen. `empty-littlefs` muss ein neuer, leerer Ordner sein:

```sh
mkdir empty-littlefs
PFAD_ZU_MKLITTLEFS -c empty-littlefs -b 8192 -p 256 -s 3121152 empty-littlefs.bin
esptool --chip esp8266 --port /dev/ttyUSB0 write_flash 0x100000 empty-littlefs.bin
```

Diese Adresse und Größe gelten nur für das angegebene 4M3M-Layout. Danach
den ESP neu starten. Die Firmware-BIN selbst liegt separat bei `0x00000`.

Cartridge-TX mit ESP-RX bei kompatiblen 3,3-V-Pegeln und gemeinsamer Masse
verbinden. Die Übertragung verwendet **9600 Baud**. Keinen seriellen Monitor
oder anderen Sender gleichzeitig mit RX verbinden. Mit dem AP
`VGLBASIC-Setup`, Passwort `basic1234`, verbinden und
`http://192.168.4.1/` öffnen. Optional kann auf der Seite **WLAN** ein
Netzwerk eingerichtet werden; der AP bleibt aktiv. WLAN-Zugangsdaten werden
im Klartext auf LittleFS gespeichert. Die Weboberfläche hat keine zusätzliche
Benutzeranmeldung; nur in vertrauenswürdigen Netzwerken verwenden. Die
Oberfläche bietet weder eine Lösch- noch eine Formatierungsfunktion für
Benutzerdaten.

## Genauer Ablauf

1. Die Web-**Anleitung** lesen, **Neues Experiment** anklicken und das
   Experiment öffnen. Die neun Zellen kombinieren Muster 1, 2 und 3 mit den
   Szenarien Aus/Ein (`off`), BASIC (`basic`) und Textverarbeitung (`editor`).
2. Für eine Zelle **Referenzempfang vorbereiten** anklicken. Im Menü des
   eigenständigen Cartridges die passende Zahl **1, 2 oder 3** wählen und
   **ENTER** drücken. Das Cartridge befüllt den RAM und sendet anschließend
   automatisch die Referenz. Während der Übertragung keine Webseite aufrufen;
   bei 9600 Baud dauert sie ungefähr 73 Sekunden. Danach das Experiment neu
   laden und Erfolgsmeldung sowie Referenz-Downloadlink prüfen.
3. Genau das Szenario der Zelle ausführen:
   * **Aus/Ein (`off`):** Mit eingesetztem Cartridge ausschalten und wieder
     einschalten.
   * **BASIC (`basic`):** Ausschalten, Cartridge entfernen, einschalten und
     das interne BASIC mit entbehrlichen Daten benutzen. Ausschalten und
     Cartridge wieder einsetzen.
   * **Textverarbeitung (`editor`):** Getrennt ausschalten, Cartridge
     entfernen, einschalten und die interne Textverarbeitung mit
     entbehrlichen Daten benutzen. Ausschalten und Cartridge wieder einsetzen.
4. Das Cartridge starten. In derselben Zelle **Danach-Empfang vorbereiten**
   anklicken und am Cartridge **R** drücken. Warten, das Experiment neu laden
   und den gespeicherten Downloadlink prüfen.
5. Schritte 2–4 für alle neun Zellen wiederholen und dabei für jede Zelle
   erneut das passende Muster befüllen. Die 18 Links laden rohe Binärdumps
   mit je 32768 Bytes herunter. Sobald alle Paare vorhanden sind, den
   **Auswertungsbericht als Text herunterladen**. Der ESP erzeugt ihn
   offline aus den gespeicherten Dumps; nach einem Neustart kann er erneut
   erzeugt werden.

### Fehler und Wiederholung

Bei einer fehlgeschlagenen Übertragung wird der Teildump verworfen. Dieselbe
noch freie Phase erneut vorbereiten und am Cartridge **R** drücken, um den
aktuellen RAM erneut zu senden, **ohne das Muster neu zu schreiben**. Das
gilt sowohl für die Referenz als auch für den Danach-Dump. Zusätzliche Starts,
R-Aufrufe und andere Vorgänge protokollieren: Sie können den RAM verändern und
die Aussagekraft beeinflussen. Falls das gewählte Muster noch gar nicht
befüllt wurde (etwa bei Zeitüberschreitung vor der Musterwahl), stattdessen
den Referenzempfang vorbereiten und zuerst die passende Zahl mit ENTER wählen.

**Wenn nach einer gespeicherten Referenz das Muster erneut geschrieben wurde,
darf diese Referenz nicht mit einem späteren Danach-Dump gepaart werden.** Für
einen gültigen vollständigen Bericht ein neues Experiment anlegen und darin
**alle neun Paare neu aufnehmen**; andere Zellen werden nicht übernommen.
Vorhandene Dumps können nicht ersetzt oder gelöscht werden. Nach einem
ESP-Neustart das Experiment aus der Liste öffnen und den Empfang erneut
vorbereiten; die Empfangsauswahl selbst ist flüchtig.

## Dateien und Protokoll

Jeder Referenz-/Danach-Platz ist unveränderlich und eindeutig benannt:
`rp-NNNN-pP-S-ref-aB.bin` beziehungsweise `rp-NNNN-pP-S-after-aB.bin`.
`B` ist die ursprünglich aktive Bank, die für jeden Dump getrennt gemeldet
wird. Dauerhafte Experimentkennungen heißen `rp-NNNN.id`.

Der Empfänger verlangt `GL6ACTn\n` (`n` ist 0–3), unmittelbar gefolgt von
`GL6RAM1\n`, 256 Blöcken in Bank-/Adressreihenfolge, zwei identischen
CRC16-CCITT-Werten (Polynom 0x1021, Initialwert 0xffff) passend zum jeweiligen
128-Byte-Datenblock und `END\n`. Fehler, fehlendes Ende, Zeitüberschreitung
und Neustart veröffentlichen keinen Teildump. Die Wartezeit beträgt eine
Stunde vor Beginn beziehungsweise 30 Sekunden ohne Zeichen nach Beginn.
Den Webstatus und den Dateilink prüfen; die Abschlussmeldung des Senders
allein beweist keinen erfolgreichen Empfang. Vor Firmware-Updates und
externen Dateisystemänderungen alle Daten herunterladen und sichern.

## Auswertung

Der Bericht zählt pro Lauf passende Referenzbytes, passende Danach-Bytes und
in beiden Phasen passende Bytes. Erwartet werden bei Adress-High `hi`,
Adress-Low `lo` und `bank` die Werte `lo XOR bank` (Muster 1),
`hi XOR bank XOR 55` (Muster 2) und `hi XOR lo XOR bank XOR AA` (Muster 3;
Konstanten hexadezimal). Der kombinierte Drei-Byte-Fingerabdruck unterscheidet
Bank und Adresse. Das Cartridge muss genau diese Formeln verwenden; Dumps
nach der früheren Formel mit drei Masken sind nicht kompatibel.

Ein Szenario-Kandidat passt in beiden Phasen aller drei Muster; die
abschließend aufgelisteten Kandidatenbereiche passen in **allen neun Paaren**.
Der Bericht nennt außerdem den längsten zusammenhängenden Kandidatenbereich
pro Bank und insgesamt sowie ausdrücklich, ob mindestens 32 zusammenhängende
Kandidaten-Bytes gefunden wurden. Auch ein solcher Bereich ist kein Nachweis
für eine sichere Nutzung.
Pro Szenario werden alle Banken ausgeschlossen, die in einem seiner sechs
Dumps als aktiv gemeldet wurden; für das Gesamtergebnis gelten alle 18 Dumps.
Gleiche Referenzbytes an derselben Position verschiedener Banken oder ein
Referenzbyte passend zum erwarteten Muster einer anderen Bank markieren beide
Bankauswahlen als **mögliche Spiegelung/unklar** und schließen sie aus allen
Kandidatenmengen aus. Solche Treffer können zufällig sein; der vorsichtige
Test kann Spiegelungen auch übersehen.

Bankzuordnung unabhängig untersuchen. Treffer und Abweichungen beweisen weder
freien, unabhängigen, defekten noch batteriegepufferten RAM. Die Tests
interner Programme umfassen auch Aus/Ein und Cartridge-Starts. Vor einer
Nutzung sind wiederholte unabhängige Hardwaretests erforderlich.

## Hosttests

Im Sketch-Verzeichnis ausführen:

```
g++ -std=c++11 -Wall -Wextra -pedantic tests/core_test.cpp -o tests/core_test
./tests/core_test
g++ -std=c++11 -Wall -Wextra -pedantic -Itests/mocks tests/lifecycle_test.cpp -o tests/lifecycle_test
./tests/lifecycle_test
```

Die Testdateien `tests/core_test` und `tests/lifecycle_test` anschließend
entfernen. Der zweite Test führt den tatsächlichen Sketch mit simuliertem
UART, Dateisystem und Webserver aus. Physischer UART, WLAN/Browser,
Zeitverhalten, das echte LittleFS-Verhalten bei Stromausfall und die
GL6000SL-Hardware müssen am realen Gerät geprüft werden.
