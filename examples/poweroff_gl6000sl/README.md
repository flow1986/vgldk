# GL6000SL: Ausschalt-Test

Eine Cartridge testet beide Ausloeser: die physische **OFF-Taste** und
**Ausschalten** im Bildschirmmenue. Beide verwenden dieselbe
Sequenz. Nach einem Versuch muss das Geraet gegebenenfalls neu gestartet werden,
bevor der andere Ausloeser getestet werden kann.

1. `out/poweroff_gl6000sl.cart.8kb.bin` auf das eigene Modul flashen und das
   Modul bei ausgeschaltetem Geraet einsetzen.
2. Geraet starten. Mit Hoch/Runter und Enter `Ausschalten` waehlen oder
   direkt die OFF-Taste druecken. `Weiter` laesst das Menue offen.
3. Beobachten, ob das Geraet wirklich ausgeht oder nur stehen bleibt bzw.
   erneut startet. Danach den anderen Ausloeser ausprobieren.

**Wichtig:** Das Modul ist selbst die Test-Cartridge. Nicht bei eingeschaltetem
Geraet ein- oder ausstecken. Bildschirmanzeige oder CPU-Stillstand allein
beweisen kein Abschalten.

## Stand der Erkenntnisse

Dieses Beispiel testet exakt die neue Ausschaltsequenz aus dem
[Originalprojekt](https://github.com/hotkeymuc/vgldk/commit/894e57e15e77d838a64677d86cd34764073cd2b6):
`DI; LD A, 0x01; OUT (0x12), A; HALT` in einer Endlosschleife. Sie wurde dort
auf einem Genio 2000 bestaetigt. Der Benutzer hat mit dieser Cartridge das
Ausschalten auf seinem echten GL6000SL mit eigenem Modul bestaetigt. Beide
Ausloeser rufen nun `poweroff()` aus `include/arch/gl6000sl/system.h` auf.

Die frueheren Versuche mit `OUT 0x55, 0xFC` und `OUT 0x0B, 0x00` schalteten
den echten GL6000SL laut [Session-Notizen](../../info/2026-09-15_gl6000sl_keyboard_session.md)
nicht dauerhaft aus. Die Port-0x12-Sequenz ersetzt diese Versuche.

Andere Programme koennen `poweroff()` direkt aufrufen. Die OFF-Taste wird
nicht automatisch behandelt: Jedes Programm muss sie selbst erkennen und
`poweroff()` aufrufen. Der bisherige Einstieg per `jp _main` bleibt unveraendert;
`main()` darf daher nicht zurueckkehren.

## Neu bauen

Mit SDCC (inklusive `sdasz80` und `makebin`), `make` und `bc`:

```sh
cd examples/poweroff_gl6000sl
make
```

Das Ergebnis ist `out/poweroff_gl6000sl.cart.8kb.bin`.
