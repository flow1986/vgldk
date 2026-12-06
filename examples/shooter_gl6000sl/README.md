# Shooter als native GL6000SL-Cartridge

Dies ist eine C-Portierung des vorinstallierten
[eBASIC6000-Shooters](../../ebasic6000/demo.bas) zum Geschwindigkeitsvergleich.
Spieler, Schuss, Gegner, Bewegungs- und Kollisionsregeln, Startwerte und
Sprite-Bilder entsprechen dem BASIC-Programm. Dieselbe
[SPRFRAME-Zeichenroutine](../../ebasic6000/sprites.c) wird direkt verwendet.
Es gibt keine künstliche Verzögerung oder Begrenzung der Bildrate.

Im Z80-Modell stimmen die angezeigten Spritepositionen für mehrere
Eingabefolgen mit dem ausgeführten BASIC-Original überein. Der Nutzer
testete die Cartridge auf seinem 6000SL: Sie läuft deutlich schneller,
die Sprites erscheinen dabei verschwommen. Eine genaue Zeitmessung auf dem
Gerät liegt noch nicht vor.

## Start

1. Den bestehenden OneROM-Inhalt und die Einstellungen sichern. Ungesicherte
   BASIC-Programme gehen beim Wechsel verloren.
2. Die neueste `out/shooter-<UTC-Zeitstempel>.bin` als **ROM-Inhalt** in
   OneROM laden, mit der bereits für eBASIC funktionierenden Konfiguration.
   Die BIN ist 32 KiB groß; sie ist keine OneROM-Firmware und keine UF2.
3. Vor dem Einsetzen oder Entfernen der Cartridge den 6000SL ausschalten.
   Beim Start erscheint `SHOOTER C - ENTER START`; ENTER startet das Spiel.

Pfeile bewegen, Leertaste schießt, ESC bricht ab, OFF schaltet aus.
Nach Spielende oder Abbruch startet ENTER erneut. Anders als bei BASIC
erscheint nach Spielende kein BASIC-Prompt.

## Vergleich auf dem Gerät

Für einen reproduzierbaren Vergleich ohne Reaktionszeit beim Start:

1. BASIC-Shooter mit `RUN` starten und **keine Taste drücken**, bis
   `GAME OVER - PUNKTE: 0` erscheint.
2. C-Shooter mit ENTER starten und ebenfalls keine Taste drücken.
3. Jeweils die Zeit vom ersten sichtbaren Spielbild bis zur Anzeige
   `GAME OVER` messen, am besten mit einer Videoaufnahme und Einzelbildern.
   Mehrfach wiederholen. BASIC-Zeit geteilt durch C-Zeit ergibt den
   ungefähren Geschwindigkeitsfaktor für diesen Ablauf.

In beiden Versionen führt dieser Ablauf 82 Spielschritte bis zur Kollision
aus; das anfängliche Bild und die Darstellung von `GAME OVER` sind die
gleichen Messmarken. Start- und Textausgabe, LCD-Trägheit und Video-Bildrate
können die Messung beeinflussen. Bei sehr kurzem C-Durchlauf möglichst mit
hoher Bildrate filmen. Ein Vergleich mit gedrückten Tasten ist zusätzlich
sinnvoll, aber für einen fairen Vergleich müssen dieselben Tasten während
derselben Schritte gehalten werden.

Ein modellierter Vergleich über je 20 Spielschritte ergab etwa **7,2×**
ohne Taste und **9,5×** mit gehaltener rechter Pfeiltaste. Das sind
Z80-Modellwerte für diese Builds, keine Messungen am echten Gerät. Sie
umfassen neben dem Interpreter auch Unterschiede in Tastaturabfrage,
Kontrollfluss und Bankwechsel; sie sind kein allgemeiner Faktor für
beliebige BASIC- und C-Programme.

## Bauen und prüfen

```sh
make -C examples/shooter_gl6000sl cart
make -C ebasic6000 image
make -C examples/shooter_gl6000sl check
```

Benötigt werden SDCC, `sdasz80`, Python 3 und Make, für den Vergleichstest
zusätzlich das Python-Paket `z80==1.2.0`. Der BASIC-Build erzeugt die
Map-Dateien und das Image, die der Vergleichstest benötigt. Er kann dabei
auch neue eBASIC-BINs erzeugen.

Der Cartridge-Build erzeugt eine feste interne `shooter.bin` und eine
identische zeitgestempelte BIN; höchstens die drei neuesten
zeitgestempelten BINs bleiben erhalten. Die Tests führen beide
Cartridges im Z80-Modell aus, vergleichen Spritepositionen und Punktzahl
und prüfen Start, Neustart, ESC und OFF. Der Zyklusvergleich misst jeweils
20 Schritte und gibt seine Ergebnisse bei `check` aus.
