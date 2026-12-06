# GL6000SL: experimentelle RAM-Testcartridge

**Noch nicht auf echter Hardware getestet. Datenverlust möglich!**
Die Cartridge prüft vier vermutete Bankauswahlen `0–3` über Port `53` und
das Fenster `C000–DFFF`. Diese Eingrenzung folgt dem MAME-Modell und älteren
VGLDK-Notizen; sie ist keine vollständige Untersuchung aller denkbaren
Registerwerte oder eine Bestätigung der tatsächlichen Hardware.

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

## 1. Bank-Markierungen schreiben und vergleichen

1. Neueste `out/ram-test-<UTC-Zeitstempel>.bin` als ROM-Inhalt in OneROM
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

## Grenzen und Bauen

Falls `PORT 53 NICHT 0..3` erscheint, bricht die Cartridge ab, ohne Port
`53` umzuschalten. Port `54` und `55` werden nicht geändert. Interrupts
sind beim Cartridge-Start deaktiviert; reale Hardware und NMI-Verhalten
sind nicht geprüft. Bei fehlender Anzeige oder Absturz ausschalten und
den früheren OneROM-Inhalt wiederherstellen.

```sh
make -C examples/ram_test_gl6000sl cart
make -C examples/ram_test_gl6000sl check
```

Benötigt werden SDCC, `sdasz80`, Make und Python 3; für die Modelltests
zusätzlich `z80==1.2.0`. Der Build erzeugt eine zeitgestempelte 32-KiB-BIN
und behält höchstens drei davon. Modelltests decken unter anderem
Spiegelung, Fehler während des Volltests, Abbruch, OFF und simulierten
Neustart ab. Sie belegen keine Eigenschaften realer Hardware.
