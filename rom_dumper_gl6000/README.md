# GL6000SL-ROM-Dumper: Basistest

**Unvollständige, experimentelle Neuimplementierung:** Diese Cartridge liest
nur das beim Start sichtbare CPU-Fenster `0000–3FFF` (16 KiB). Sie schaltet
keine ROM-Bank um und verändert keine Bankregister. Welche physische Bank
dort auf einem konkreten Gerät liegt, ist noch zu prüfen. Ein erfolgreicher
Empfang ist **kein vollständiger Firmware-Dump**.

Der Genio-[ROM-Dumper](https://github.com/kresp0/vtech-genio2000-rom-dumper)
ist die funktionale Vorlage; dessen Genio-BIN, Banking, UART-Protokoll und
Cartridge-Wechsel sind nicht portiert. Der Basistest wurde bisher nur im
Z80-Modell geprüft, **nicht auf einem 6000SL oder mit einem USB-Adapter**.
USB-UART-Timing und Pegel müssen zuerst geprüft werden.

## Sicherheit und Verbindung

- OneROM-Inhalt und Einstellungen vorher sichern. Die vorhandene
  OneROM-Cartridge bleibt während des Tests eingesteckt; keine andere
  Cartridge bei eingeschaltetem Gerät wechseln.
- Gerät ausschalten, bevor Cartridge oder Kabel angeschlossen werden.
- Der vorhandene [6000SL-Softserial-Treiber](../include/arch/gl6000sl/softserial.h)
  beschreibt den Parallelport-Datenausgang D0 (Pin 2) zu USB-UART-RX und
  gemeinsame Masse. **Vor Anschluss** Steckertyp, Pinzählung, Spannungen
  und die erlaubten Eingangspegel des konkreten Adapters prüfen. Nicht
  USB-5V oder TX an den 6000SL anschließen. Ist ein Adaptereingang nicht
  5-V-tolerant, ist eine geeignete Pegelanpassung nötig.
- Die alte Treiberimplementierung verwendet neben D0 auch die übrigen
  Datenausgänge und verändert STROBE. Keine weiteren Geräte gleichzeitig
  anschließen. 9600 Baud ist ein Ausgangswert des Treibers, **keine
  Messung an diesem Gerät**.
- ROM-Daten sind möglicherweise urheberrechtlich geschützt. Dumps lokal
  und privat aufbewahren; nicht ins Repository oder öffentlich hochladen.

## Aufbau und Empfang

SDCC, `sdasz80` und Python 3 sind zum Bauen nötig, `pyserial` auf dem
Empfangsrechner. Mit `make image` entsteht eine 32-KiB-BIN mit UTC-Zeit im
Dateinamen; höchstens drei zeitgestempelte Versionen bleiben im `out/`.
Das Image ist ein Cartridge-ROM, keine OneROM-Firmware oder UF2.

1. Zeitgestempelte BIN ins OneROM laden, mit der bereits funktionierenden
   Konfiguration starten. Beim Einschalten sollte `GL6000 ROM BASIS`
   erscheinen. Bei Problemen ausschalten und den früheren Inhalt
   wiederherstellen.
2. Empfänger starten, danach innerhalb von 120 Sekunden ENTER am 6000SL
   drücken. Den Port und Dateinamen anpassen:

   ```sh
   python3 rom_dumper_gl6000/receive.py --port /dev/ttyUSB0 --output ~/gl6000-rom-1.bin
   ```

3. Für einen unabhängigen zweiten Durchlauf dieselbe Prozedur mit einem
   neuen Namen wiederholen und vergleichen:

   ```sh
   python3 rom_dumper_gl6000/receive.py --port /dev/ttyUSB0 --output ~/gl6000-rom-2.bin
   cmp ~/gl6000-rom-1.bin ~/gl6000-rom-2.bin
   sha256sum ~/gl6000-rom-1.bin ~/gl6000-rom-2.bin
   ```

Der Empfänger speichert nur nach vollständigem Empfang und erfolgreicher
Prüfung; vorhandene Dateien werden nicht überschrieben. Jeder 128-Byte-Block
hat eine Sequenzadresse und CRC-16; die Cartridge liest ihn ein zweites Mal
und überträgt zusätzlich dessen CRC. Beide Lesungen und der empfangene
Block müssen übereinstimmen. CRCs und zwei gleiche Durchläufe verbessern
die Fehlererkennung, beweisen aber weder den physisch vollständigen ROM
noch eine fehlerfreie Bankzuordnung. OFF bricht zwischen Blöcken ab; ein
unvollständiger Empfang wird verworfen.

## Kompatibilität und offene Arbeit

`compat.h` stellt bislang nur eine einfache 4×20-Zeilenoberfläche und die
OFF-Tastenabfrage für dieses Programm bereit. Es emuliert weder einen
HD44780-Controller noch Genio-Tastencodes oder Firmware-Aufrufe und ist
noch keine allgemeine Genio-Kompatibilitätsschicht.

Für einen vollständigen Dumper fehlen die Hardwareprüfung von UART und
Pegel, die sichere Bestimmung der internen ROM-Bankauswahl und der
tatsächlich erreichbaren ROM-Größe sowie das Dumpen externer ROM- und
SRAM-Cartridges. Ein Cartridge-Wechsel bei eingeschaltetem Gerät ist
elektrisch nicht abgesichert und wird hier nicht angeboten.

## Tests

```sh
make -C rom_dumper_gl6000 check
```

Die Tests benötigen zusätzlich `z80==1.2.0`. Sie prüfen den vollständigen
Basistransfer einschließlich Empfänger, ungültige Daten, das
Serial-Aufruf-ABI und den Bitmusterablauf im Z80-Modell. Das Modell
ersetzt keine Messung von Baudrate oder elektrischen Pegeln.
