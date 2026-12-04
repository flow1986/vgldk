# 27C512-Testcartridge für GL6000SL

Experimenteller **64-KiB-ROM-Inhalt** für ein OneROM in der Einstellung
27C512. Er prüft, ob der konkrete Aufbau vier unterscheidbare 16-KiB-Seiten
im Cartridge-Fenster `8000–BFFF` lesen kann. Der Nutzer meldete auf seinem
6000SL mit OneROM **„4 BANKEN ERKANNT“**. Dies bestätigt die Markierungen,
nicht jedes Byte oder das Timing.

## Vorbereitung

1. Funktionierenden OneROM-ROM-Inhalt und die bisherigen Einstellungen sichern.
   Die Test-BIN überschreibt den vorhandenen ROM-Inhalt, nicht die
   OneROM-Firmware. Ungespeicherte BASIC-Programme gehen verloren.
2. 6000SL ausschalten, bevor die Cartridge oder das OneROM eingesetzt bzw.
   entfernt wird. Nicht im eingeschalteten Zustand wechseln oder umverdrahten.
3. Im OneROM den Typ **27C512** einstellen und die **vollständige 65.536 Byte**
   große, zeitgestempelte `27c512-test-...Z.bin` als ROM-Inhalt laden.
   Die Datei ist weder Firmware noch UF2.
4. Cartridge einsetzen und den 6000SL starten. Falls kein Testbild erscheint,
   das Gerät ausschalten und die vorherige funktionierende Konfiguration
   wiederherstellen. Ein fehlender Start beweist für sich allein nicht,
   dass 64 KiB unmöglich sind.

## Test und Ergebnis

Zunächst werden nur die bereits mit eBASIC verwendeten Bankwerte `20` und
`21` gelesen. Jede Zeile zeigt die erkannte Banknummer und die 16 gelesenen
Bytes in Hex. Ist die Basisprüfung erfolgreich, **ENTER** drücken: Dann
werden auch die experimentellen Werte `22` und `23` gelesen. Nach jedem
Lesen wird Bank `20` wiederhergestellt. **OFF** schaltet das Gerät aus.

- `20 -> 0 OK`, `21 -> 1 OK`, `22 -> 2 OK`, `23 -> 3 OK`:
  Die vier Seiten sind anhand der Testmarkierungen unterscheidbar.
- `22 -> 0` und `23 -> 1`: Die oberen Seiten spiegeln die unteren 32 KiB.
- `?`, andere Nummern oder `BASISTEST FEHLER`: kein erfolgreicher Nachweis.
  Bei einem Basisfehler werden `22` und `23` nicht angesprochen.

Bitte das Ergebnis und die angezeigten Rohdaten fotografieren oder notieren.
Spiegelung oder fehlende Markierungen können unter anderem an Verdrahtung,
OneROM-Konfiguration oder Bankauswahl liegen; der Test diagnostiziert die
Ursache nicht eindeutig. Er prüft nur zwei Markierungen pro Seite, **nicht
jedes Byte oder das Timing**. Ein Erfolg beweist noch nicht, dass eBASIC mehr
als zwei Banken verwenden kann.

Die Bankwechselroutine läuft im internen RAM bei `DA80`, ihre Lesedaten
liegen bei `D900`; sie schaltet nur Port `52` und fasst Port `55` nicht an.
Die Werte `22` und `23` wurden bei diesem Test auf dem konkreten Aufbau
erfolgreich gelesen. Kein Hardwareumbau und kein weiteres Ausprobieren
unbekannter Registerwerte ist für diesen Test erforderlich.

## Bauen und prüfen

```sh
make -C examples/27c512_test_cart cart
make -C examples/27c512_test_cart check
```

Benötigt werden SDCC, `sdasz80`, Python 3 und für die Modelltests zusätzlich
`z80==1.2.0`. Der Build erzeugt eine feste BIN und eine identische BIN mit
UTC-Zeitstempel. Im Ausgabeverzeichnis bleiben höchstens die drei neuesten
zeitgestempelten BINs erhalten.
