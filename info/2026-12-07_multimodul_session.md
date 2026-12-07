# Sitzung 2026-12-07: Multimodul und Cartridge-Port untersuchen

## Ziel und Stand

Besprochen wurde ein Multimodul für den **GL6000SL** mit ROM für Menü,
BASIC und Diagnose, direkt zugänglichem nichtflüchtigem Speicher und
optional WLAN für Dateien, Dumps und Weboberfläche. Dies ist eine
**Konzept- und Messnotiz**, kein fertiger Schaltplan. In dieser Diskussion
wurden keine neuen Hardwaremessungen durchgeführt.

Die vorhergehende [ROM-Analysesitzung](2026-12-07_rom_analyse_session.md)
und der [Modellvergleich](gl6000sl_rom_analyse/aeltere_modelle.md) enthalten
die Firmware- und Fotoauswertungen zu GL2000, GL4000, GL4004, Genio 2000,
GL6000SL und Prestige. Deren unterschiedliche Port- und Bankbelegungen
dürfen nicht ungeprüft gleichgesetzt werden.

## Bekannte Ausgangspunkte

* Das [MegaCart-Projekt](../examples/261207_megacart/README.md) kombiniert
  ein 64-KiB-OneROM-Image im 27C512-Modus mit einem separaten ESP8266 am
  Druckerport. Ein früherer Marker-Test erkannte auf dem konkreten OneROM
  vier Bankwerte; vollständiges Timing und Betrieb dieses Images sind
  laut Anleitung nicht am realen Gerät nachgewiesen.
* Der Nutzer hat seinen originalen Super-Speicher am 6000SL mit BASIC und
  Textverarbeitung zum Speichern und Laden benutzt. **Lesen und Schreiben
  dieser Kombination sind damit praktisch belegt**. Das bedeutet noch
  nicht, dass die genaue Steckerbelegung, alle Bankregister oder
  gleichzeitiger Betrieb mit eigenem ROM bekannt sind.
* Auf dem Foto des Super-Speichers steht `KM62256BLG-10`, ein 32K × 8
  SRAM. Die Platine und unbestätigte Leiterbahnkandidaten sind in der
  [früheren Sitzung](2026-11-30_gl6000sl_basic_cartridge_portierung.md)
  dokumentiert. Das Modul ist ein wichtiges Vergleichsstück.

## Kandidat: OneROM und F-RAM

Eine mögliche spätere Architektur:

```text
GL6000SL-Cartridgebus ─┬─ OneROM: Programmcode
                       └─ nichtflüchtiges RAM: Daten
                               ↑
                   Auswahl- und Schreiblogik
GL6000SL-Druckerport ↔ Pegelwandler ↔ ESP8266: WLAN und Dateien
```

ROM und RAM teilen sich prinzipiell Adress- und Datenleitungen. Die
Auswahllogik muss dafür sorgen, dass sie den Bus niemals gleichzeitig
treiben. Das RAM muss sowohl lesbar als auch schreibbar sein; eine bloße
Zuordnung „Lesen = ROM, Schreiben = RAM“ reicht nicht. Denkbar ist eine
Bankzuordnung anhand höherer Cartridge-Adressleitungen; dazu müssen
Adressleitungen, Bankabbildung und Steuersignale erst am 6000SL geklärt
werden. Ein `74HC139` wurde als mögliches Beispiel für einen Decoder
genannt, nicht als validierte oder vollständige Schaltung. Zusätzlich sind
unter anderem Chipfreigabe, Schreib-/Lesesteuerung, Timing und Schutz beim
Ein- und Ausschalten zu entwerfen und zu prüfen.

Ein batteriegepuffertes SRAM wäre möglich, benötigt aber eine geeignete
Puffer- und Schreibschutzschaltung. Als Alternative wurde das
[FM1808B-SG](https://www.infineon.com/part/FM1808B-SG) betrachtet:
32K × 8 paralleles nichtflüchtiges F-RAM, 4,5–5,5 V, laut Hersteller
SRAM-kompatible Pinbelegung, 70 ns Zugriffszeit und 130 ns Zykluszeit.
Es ist SOIC-28 und benötigt für einen DIP-Sockel einen passenden Adapter.
**Kein getesteter Ersatz** für das originale Modul: konkretes Pinout,
Versorgung, Buszyklen, Signalfreigaben und Datenblätter müssen vor einem
Einsatz verglichen werden. Ohne Batterie bleibt der Speicherinhalt
erhalten; Schutz vor ungültigen Schreibsignalen beim Ein-/Ausschalten
bleibt trotzdem relevant.

Der ESP-Speicher ist über ein Protokoll erreichbar und nicht automatisch
direkt als Z80-RAM eingeblendet. Ein WLAN-fähiges RP2350-Board könnte
alternativ Speicheremulation und WLAN übernehmen; das erfordert geeignete
Pegelwandler, ausreichend GPIOs und besonders eine Echtzeit-/Timingprüfung.
Ein RP2350 besitzt nicht allein durch seinen Chip WLAN. Der bestehende
OneROM-/ESP-Aufbau erschien als erster Schritt einfacher.

## Genio-Kontakte: Hinweise, keine 6000SL-Belegung

Die [36-Kontakt-Tabelle von kresp0](https://github.com/kresp0/vtech-genio2000-rom-dumper/blob/99db5f49ed798b205073a70fba7ac2e80bc40e89/hardware/PINOUT_36.md)
leitet sich überwiegend aus einer älteren Netzliste ab. Sie nennt:

| Kontakt | Kandidat | Beleg und Grenze |
|---|---|---|
| 12 | A16 | Verbindung am untersuchten Genio-Modul über J2 gemessen; dynamisches Verhalten und Übertragbarkeit nicht vollständig belegt |
| 5 | `/WR` | Netzlistenangabe, nicht einer der sieben dort gemessenen Kontakte |
| 33 | `/RD` | Netzlistenangabe; Diodenzuordnung laut Quelle abgeleitet |
| 35 | möglicherweise `/RST` | Beschriftung und Funktion laut Quelle unsicher |

Eine eindeutige für dieses Konzept geeignete Cartridge-Chipfreigabe ist
damit noch nicht geklärt. Orientierung, Versorgung, Masse, Daten- und
Adressleitungen sowie `/WR`, `/RD`, mögliche Freigaben und tatsächliche
Bankwechsel müssen für den **eigenen 6000SL** einzeln überprüft werden.
Keine Verdrahtung allein anhand dieser Tabelle vornehmen.

## Messidee: Arduino Mega und durchgeschleifter Adapter

Der Nutzer schlug vor, mit einem Mikrocontroller viele Kontakte automatisch
zu erfassen und zuvor Testcode vom OneROM ins interne RAM zu laden. Ein
Modulwechsel unter Spannung kann aber zu Hängern, Reset oder elektrischen
Schäden führen und ist nicht als sicher nachgewiesen. Bevorzugte Idee:

```text
6000SL ── durchgeschleifter Messadapter ── OneROM-Testcartridge
                       │
                       └── Arduino Mega: Signale passiv erfassen
```

Ein Testprogramm könnte gezielt Speicherlese- und -schreibzugriffe sowie
Bankwechsel auslösen; die Messseite ermittelt dazu passende Veränderungen.
Wiederholte Muster und Gegenproben sind nötig: Korrelation allein beweist
keine Signalzuordnung. Ein Schreibzugriff darf insbesondere nicht ohne
passenden Testaufbau oder auf unbekannten Geräten erfolgen.

Der Mega 2560 arbeitet mit 5-V-Logik und bietet viele Eingänge, aber
**unbekannte Kontakte sind nicht automatisch sicher**. Zuerst Orientierung,
Masse und tatsächliche Spannungen bestimmen; mögliche Überschwinger,
Stromversorgung, Rückspeisung, Eingangspegel und Belastung berücksichtigen.
Messpins zunächst nur als hochohmige Eingänge ohne Pull-ups verwenden,
keine unbekannten Kontakte aktiv treiben. Versorgungskontakte gehören nicht
ungeprüft an GPIOs. Bei spannungsfreier Durchgangsmessung auch die
Backup-Batterie und eventuelle Restspannung berücksichtigen.

Der Mega kann kurze Z80-Busimpulse beim Abfragen verpassen; ein negatives
Ergebnis beweist daher kein fehlendes Signal. Für schnelle Pulse wären
zusätzliche geeignete Latches/Trigger oder ein ausreichend schneller,
pegelgeeigneter Logikanalysator zu prüfen. Ein konkretes Adapterdesign,
ein Testprogramm und verlässliche Signalzeiten sind noch nicht vorhanden.

## Nächste Schritte

1. Daten und Pinorientierung anhand des originalen Super-Speichers sichern
   und die bekannten Kandidaten stromlos und ohne aktive Batterie prüfen.
2. Sicheren, elektrisch passenden passiven Messadapter planen und
   6000SL-Versorgung, Kontaktzuordnung und verfügbare Stromreserve messen.
3. Ein kontrolliertes Testprogramm mit eindeutig erkennbaren Zugriffen und
   wiederholbaren Gegenproben planen; kurze Impulse mit geeigneter
   Messtechnik erfassen.
4. Erst danach F-RAM, ROM-Auswahl, Bankzuordnung und ESP-Versorgung als
   Schaltung ausarbeiten und am Gerät validieren.
