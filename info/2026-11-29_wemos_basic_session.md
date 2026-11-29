# Session 2026-11-29: BASIC, Wemos und GL6000SL

## BASIC-Cartridge und OFF-Taste

Die bestaetigte GL6000SL-`poweroff()`-Routine wird im BASIC-Beispiel bei
Betaetigung der OFF-Taste aufgerufen. Die Taste wird an der Matrixposition
`0x38` erkannt, nicht anhand des Zeichens `O`. Die Abfrage erfolgt kooperativ,
unter anderem beim Editieren, RUN, LIST und CSAVE/CLOAD; lange Operationen
koennen sie verzoegern. Die neue BASIC-Cartridge liegt unter
`examples/basic/out/basic_20261129_122931_UTC.cart.32kb.bin`. Sie wurde
kompiliert und die Eingabewege wurden simuliert, die neue BASIC-Cartridge
aber noch nicht auf dem echten GL6000SL bestaetigt.

## Wemos BASIC Store

`examples/basic/esp_basic_store/` enthaelt Firmware und Anleitung fuer den
Wemos D1 mini (ESP8266). Beim ersten Start ist der AP `VGLBASIC-Setup`
erreichbar unter `http://192.168.4.1/`; das Standardpasswort und weitere
Schritte stehen in der [Anleitung](../examples/basic/esp_basic_store/README.md).
Im Webinterface kann man WLANs suchen und auswaehlen, zehn persistente
LittleFS-Slots bearbeiten, anlegen, herunterladen und loeschen sowie eine
kurze BASIC- und Anschlussdokumentation ansehen. Das WLAN-Passwort liegt
unverschluesselt im Flash; die Weboberflaeche hat keine Anmeldung.

Die aktuelle BASIC-Cartridge verwendet bereits `CSAVE n` und `CLOAD n` mit
dem vorhandenen seriellen Protokoll; dafuer wurde keine weitere Cartridge-
Aenderung vorgenommen. `CLOAD` loescht das vorhandene Programm zuerst.
Die Firmware begrenzt und validiert Webeingaben und verzoegert die Ausgabe,
da der GL-Empfang ungepuffert ist. Es gibt keine Empfangsbestaetigung oder
Pruefsumme; Programme nach `CLOAD` mit `LIST` kontrollieren.

Die D1-mini-Firmware wurde fuer ESP8266, 4 MB Flash und 2 MB LittleFS
kompiliert: `examples/basic/esp_basic_store/out/esp_basic_store.ino.bin`.
Im Spacehuhn-Webflasher wird nur diese Datei an `0x00000` geflasht;
separate ESP32-Bootloader oder Partitionstabellen sind nicht erforderlich.
Ein voller Flash-Erase loescht Programme und WLAN-Daten; auch eine automatische
Formatierung bei nicht mountbarem LittleFS kann Daten vernichten.

Firmware-Build und simulierte Tests fuer Validierung und CSAVE/CLOAD waren
erfolgreich. **Das Webinterface, WLAN, serielle Timing und die Verdrahtung
sind noch nicht auf realer Hardware verifiziert.**

## SparkFun-Pegelwandler

Der Nutzer verwies auf das
[SparkFun Logic Level Bidirectional Board](https://github.com/sparkfun/Logic_Level_Bidirectional)
(BOB-12009). Folgendes gilt nur fuer ein entsprechend beschriftetes,
funktionsgleiches Modul mit `HV`, `LV`, `HV1/LV1` und `HV2/LV2`.
Die Parallelport-Nummern stammen aus den bisherigen
[Softserial-Notizen](../include/arch/gl6000sl/softserial.h); Steckerbelegung
und Signalspannungen des konkreten Geraets muessen vor dem Anschluss
kontrolliert werden.

| Von | Ueber Wandler | Nach |
| --- | --- | --- |
| Wemos USB-5V-Pin | HV | 5V-Referenz des Wandlers |
| Wemos 3V3 | LV | 3,3V-Referenz des Wandlers |
| Wemos GND | Wandler GND | GL Parallelport Pin 18-25, GND |
| GL Parallelport Pin 2 (D0) | HV1 zu LV1 | Wemos RX/GPIO3 |
| Wemos TX/GPIO1 | LV2 zu HV2 | GL Parallelport Pin 11 (BUSY) |

Vor dem Verdrahten beide Geraete ausschalten, Steckernummerierung und
Versorgung/Polaritaet messen; ein GL-Ausgang darf nicht direkt an den
nicht-5V-toleranten ESP-RX. Den Wemos separat per USB versorgen, nicht aus
einem Parallelport-Datenpin. HV ist eine 5V-Referenz, keine Versorgung fuer
den GL. Bei diesem Wandler den in den FTDI-Notizen genannten 1k-Pulldown an
BUSY nicht zusaetzlich verwenden: Er kann den schwachen Wandler-Pull-up so
stark belasten, dass kein gueltiges HIGH ankommt. Der BUSY-Eingang und die
konkreten Pegel sind dennoch zu pruefen; 9600-Baud-Uebertragung und moegliche
Stoerungen wurden noch nicht gemessen.

TX/RX vor dem Flashen vom GL trennen. Den eingeschalteten Wemos/Wandler nicht
mit ausgeschaltetem GL verbunden lassen, solange Rueckspeisung ueber die
Signalleitungen nicht ausgeschlossen ist. Auch die passende Abschalt- und
Einschaltreihenfolge ist auf echter Hardware noch zu klaeren.

## BASIC-Beispiel und naechste Schritte

Der [Side-Scroller-Shooter](2026-11-29_basic_shooter.md) verwendet WASD,
Enter und ein mehrfach gezeichnetes Gegner-Sprite. Auch dieses Programm ist
nicht auf Hardware getestet.

Als naechstes: Spannungen und Pinbelegung am Geraet bestaetigen, Wemos
flashen und AP/WLAN/Oberflaeche pruefen, anschliessend kleine BASIC-Programme
per CSAVE/CLOAD uebertragen und `LIST` vergleichen. Bei Fehlern Timing und
Signalpegel messen, bevor groessere Programme getestet werden.
