# GL6000SL und Prestige Elite: ROM- und Hardwareanalyse

Stand: 2026-12-07. Untersucht wurden die beiden vom Nutzer lokal
bereitgestellten MAME-ROMs. **Die Firmwaredateien und ZIP-Archive gehören
nicht zum Repository.** Die Ergebnisse gelten zunächst nur für diese beiden
Dump-Versionen und das jeweils angegebene Modell, nicht für alle Varianten.
Adressen, Portnummern und Registerwerte sind hexadezimal, sofern nicht anders
angegeben.

Für die später hinzugekommenen ROMs von GL2000, GL4000 und GL4004 und den
Vergleich mit kresp0s Genio-2000-Hardwaretests siehe die
[familienübergreifende Analyse](aeltere_modelle.md).

## Einordnung und wichtigste Ergebnisse

* **ROM-Befund** bedeutet: im konkreten Dump geprüft. **MAME-Befund** bedeutet:
  in MAME 0.264 beobachtet, nicht an echter Hardware. Vorwissen aus VGLDK
  bleibt als solches gekennzeichnet.
* Beide Firmwares besitzen sehr ähnliche NMI-Routinen für die Ports `10` und
  `11`. Ob der deutsche 6000SL damit verständliche Sprache ausgeben kann und
  welche Sprachfunktionen der Prestige tatsächlich nutzt, ist **nicht**
  bewiesen.
* Der VGLDK-Kommentar zur NMI-Adresse ist für diese GL6000SL-ROM-Version
  falsch: `0066` springt nach **`12DF`**, beim Prestige nach **`12F6`**.
* Der NMI-Datenpfad behandelt die Endadresse inklusive. Der experimentelle
  VGLDK-Aufruf setzt sie aber auf `start + länge`; das kann ein Byte über den
  beabsichtigten Bereich lesen. Dies ist ein Analysebefund, kein sicherer
  Soundtreiber.
* Der GL6000SL-Dump enthält 32 unterschiedliche 16-KiB-Seiten; der Prestige
  hat 64. Das beweist nicht, wie nicht vorhandene Bänke auf echter Hardware
  gespiegelt werden.
* Die MegaCart startet im MAME-Modell mit **beiden** Firmware-Dumps und
  schaltet beim 6000SL-Modell auf die erwarteten Menü-, BASIC- und
  Diagnose-Bänke. Displayinhalt, Spielbarkeit, elektrisches Timing und
  Betrieb an einem Prestige-Gerät sind damit nicht verifiziert.

## Identifikation

| Gerät | ZIP-Mitglied | Länge | CRC32 | SHA-1 |
|---|---|---:|---|---|
| GL6000SL Deutschland | `27-5894-01` | 524288 | `7336231c` | `35a1f739994b5c8fb67a7f76d423e50d8154e9ea` |
| PreComputer Prestige Elite | `27-6020-02.u2` | 1048576 | `6bb6db14` | `5d51fc3fd799e7f01ee99c453f9005fb07747b1e` |

Die ZIPs bestanden `unzip -t`, die entpackten Inhalte stimmen mit den
Prüfsummen im MAME-Treiber überein und beide MAME-ROM-Audits waren
erfolgreich. Die SHA-256-Werte lauten für den GL6000SL
`b2c0e4cff9f3a99651a1ab20c807ba082d3203a6d1e25a75bff6607f3c937e67`
und für den Prestige
`d9de6f772b1ecde351f84d3d859089bbcd4ecf5e0efe7f09a7af040d2d6971dd`.
Gleiche Prüfsummen identifizieren die Dumps; sie bestätigen nicht die
Vollständigkeit aller Varianten oder die Herkunft.

## Adressierung: ROM, RAM und Cartridge

Das aktuelle [MAME-Prestige-Modell][mame] verwendet:

| CPU-Fenster | Port | Modellfunktion |
|---|---:|---|
| `0000–3FFF` | `50` | 16-KiB-ROM-Bank |
| `4000–7FFF` | `51` | 16-KiB-ROM-/Cartridge-Fenster |
| `8000–BFFF` | `52` | 16-KiB-ROM-/Cartridge-Fenster |
| `C000–DFFF` | `53` | 8-KiB-RAM-Bank |
| `E000–FFFF` | `54` | 8-KiB-RAM-Bank |
| — | `55` | Steuerung der Fenster; im Modell u. a. Cartridge-Zuordnung |

Weitere Details stehen im MAME-Treiber; `56` ist dort kein vollständig
erklärtes Register. Die Implementierung modelliert vier 8-KiB-RAM-Bänke
und standardmäßig 32 KiB RAM. Port `55`, Bit 1 bzw. 2 beteiligt das
Cartridge-Mapping an den Fenstern `4000` bzw. `8000`; Bit 0 und weitere
Voraussetzungen sind ebenfalls relevant. **Die Bankzahl und Schalterlogik
des Modells sind kein Beleg für jede reale Cartridge.**

Das aktuelle MAME legt für den GL6000SL eine 1-MiB-ROM-Region an, lädt aber
nur 512 KiB. Deshalb ist zwischen 64 *modellierten Slots* und 32
*vorhandenen Dump-Seiten* zu unterscheiden. Im installierten MAME 0.264
ergab ein Test der ersten 256 Bytes über Port `50` bei GL-Banken `20` und
`3F` Nullen; beim Prestige entsprachen die Fenster den dort vorhandenen
ROM-Seiten. Das sagt nicht, ob echte GL-Hardware dort Nullen, Aliase oder
andere Daten liefert.

Ein separater **Emulator-only**-Test schrieb je ein Byte in die vier
modellierten RAM-Bänke und las dieselben Werte im zweiten Fenster mit
passend eingestelltem Port `54`. Die Bytes und Register wurden anschließend
zurückgesetzt. Das zeigt das MAME-Aliasmodell, nicht die tatsächliche
physische RAM-Größe oder einen Hardwaretest.

Für Entwickler: Code und Stack dürfen beim Bankwechsel nicht versehentlich
ausgeblendet werden. Die MegaCart benutzt dafür kurze RAM-Trampoline, z. B.
bei `DA00`. RAM-Dumps sind keine atomaren Snapshots; Stack, Puffer und
Bildschirmspeicher können bereits durch den Cartridge-Start verändert sein.
Ein schreibender RAM-Test zerstört unter Umständen Nutzerdaten.

## Cartridge-Erkennung im ROM

Die folgenden Angaben wurden anhand des jeweiligen ROM-Codes und durch
MAME-Starttraces geprüft, nicht auf einem echten Prestige:

* GL6000SL: Erkennungsroutine ab `2737`; sie sichert `55` und `52`, setzt
  `55=0C` und `52=20` und prüft das Fenster ab `8000`. Die Signatur
  `55 AA 59 45` wird erkannt; für den entsprechenden Startpfad setzt die
  Firmware die Bank erneut und springt nach `8004`.
* Prestige: vergleichbarer Prüfpfad ab `263B`, aber **nicht an derselben
  Adresse**. Er versucht zusätzlich, den Inhalt von `8001` testweise zu
  verändern und zurückzulesen; bei erkanntem schreibbarem Speicher wird
  der ursprüngliche Wert zurückgeschrieben. Ein weiterer `GA`-Zweig prüft
  zusätzliche Kennungsbytes. Die vollständige Bedeutung aller
  Cartridge-Typcodes ist noch offen.
* Das MAME-Startprotokoll mit dem aktuellen MegaCart-Image zeigte bei beiden
  ROMs die Folge `52=20` und später den MegaCart-RAM-Switch `52=23`. Beim
  GL-Modell führte Taste `1` danach zu Wechseln `20/21`; Taste `2` führte
  zu `22`. Dieser Nachweis betrifft die beobachteten Code- und Bankpfade,
  nicht die korrekte Darstellung oder alle BASIC-Funktionen.

Das Vorhandensein eines schreibbaren Cartridge-Pfads im Prestige-ROM sagt
noch nicht, wie eine reale RAM-Cartridge verdrahtet ist, ob der GL6000SL
identisch reagiert oder ob Speicherdaten dauerhaft erhalten bleiben.
Keine Cartridge unter Spannung wechseln.

## NMI, Sound und mögliche Sprache

Beide NMI-Vektoren enthalten einen Sprung zu einer ähnlichen Routine:

| | GL6000SL | Prestige |
|---|---:|---:|
| Vektor | `0066` | `0066` |
| Einstieg | `12DF` | `12F6` |
| Ende der untersuchten Routine | `1387` | `139E` |
| bankweiser Byte-Lesehelfer | `2529` | `242D` |

Die 169 Bytes der beiden Routinen unterscheiden sich an vier Stellen,
entsprechend den zwei Aufrufen des jeweils anders platzierten Lesehelfers.
Die Routine liest Status von I/O-Port `10`; bei passendem Status liest sie
zunächst Daten über den Zeiger bei `F981`, vergleicht mit `F983` und schreibt
ein Byte an I/O-Port `11`. Ein weiterer Pfad verwendet `F97A`, `F97E` sowie
die Zustände `F985–F988`; der GL-Helfer wählt abhängig vom CPU-Fenster
vorübergehend ein Bankregister und stellt es wieder her. Deren vollständige
Semantik und Synchronisation sind offen. Aus Codeähnlichkeit allein folgen
weder identische externe Sound-Hardware noch gleiche Sprachfähigkeiten.

### Endadresse: überprüfter Grenzfall

Die Disassemblierung zeigt einen Vergleich, der den Zeiger noch liest,
wenn er **gleich** dem Ende ist. Der beiliegende Z80-Modelltest führt beide
Originalroutinen mit synthetischen Daten aus: Start `7000`, Ende `7001`,
Daten `12 34 56`, Statusportwert `05`, übrige Zustände null. Drei Aufrufe
liefern über Port `11` `12 34 00`. Damit wird das Byte an `7001` noch
gelesen; der dritte Aufruf geht hier in den Nullpfad.

Der bisherige [VGLDK-Speech-Treiber][speech] berechnet das Ende als
`start + länge`, nicht `start + länge - 1`. Mit den dort aktivierten
Zusatz-Zuständen können nach dem Grenzbereich außerdem weitere Pfade
ausgeführt werden. Null-Länge, Adressüberlauf, Bankwechsel, parallele
NMI-Zugriffe und Abbruch müssen vor einer Nutzung separat behandelt werden.
**Nicht einfach diesen Treiber in der MegaCart aktivieren.**

### ROM-Effekte und Sprachfrage

Hotkeymuc beschreibt LPC-artige Sounddaten im deutschen ROM ab etwa
`6D000`, zwei führende Nullbytes bei eigenen Daten und eine experimentelle
Wiedergabe über die NMI-Routine. Er vermutet einen TI-kompatiblen Chip;
die exakte Chipidentität ist ungeklärt.

Ein lokaler Bytevergleich fand die 11 Bytes des von VGLDK referenzierten
deutschen Bing-Ausschnitts `6D131` im Prestige-Dump an `6ECEE`, `72CEE`
und `EDE77`. Ein 64-Byte-Ausschnitt des Effekts bei `6D8A9` findet sich
bei `6D6D9` und `EF5D5`, einer bei `6DAF7` bei `6D927`, `EF823` und
`F3823`. Dies sind **Byteübereinstimmungen**, keine bestätigten
Asset-Grenzen, kein Beweis für Sprachinhalt und keine Wiedergabetests.
Die Beispiele zeigen, dass eine für ein ROM feste Adresse nicht einfach
auf das andere übertragen werden darf.

Im MAME-Starttrace wurde Port `10` angesprochen, aber kein vollständiger
Sprachtest beobachtet. MAME 0.264 meldet für beide Geräte null Soundkanäle;
der aktuelle MAME-Treiber führt Sound als TODO und beide Geräte als
`MACHINE_NO_SOUND`/`MACHINE_NOT_WORKING`. Ein stummes MAME-Ergebnis beweist
daher **nicht**, dass die Originalgeräte keinen Ton oder keine Sprache
haben. Die realen Sprachfunktionen des englischen Prestige bleiben zu
untersuchen.

Hotkeymuc warnt bei Experimenten vor hoher Stromaufnahme, Brownouts und
möglichen Schäden. Keine zufälligen Klangdaten oder Portfolgen am Gerät
testen. Vor realen Versuchen Stromversorgung und Strombegrenzung für das
konkrete Gerät klären; bei Auffälligkeiten sofort abschalten. Sound bleibt
in der MegaCart deaktiviert.

## Weitere Schnittstellen und BASIC

* MAME modelliert Z80 mit 8 MHz und LCD mit 240×100 Pixeln. Das sind
  **Modellparameter**, nicht hier neu vermessene Hardwarewerte.
* Das Modell benutzt `40` für die Tastaturmatrix und `41/42` zum Lesen;
  Mausachsen sind bei `04/05`. Die bisherigen VGLDK-Quellen beschreiben
  Maustasten und Parallelport-Signale über `21`, Ausgabe über `20–23`.
  Nicht alle davon sind im unveränderten MAME-Sound-/I/O-Modell emuliert.
* Beide ROMs enthalten Textmarker für BASIC, der Prestige zusätzlich
  Hinweise auf einen BASIC-Tutor und Cartridge-RAM. Text allein beweist
  weder dessen Implementierung noch Kompatibilität zum GL6000SL.
* Unser [eBASIC6000](../../ebasic6000/README.md) ist eine eigene
  Cartridge-Implementierung. Eine bessere Version lässt sich in ihren
  vorhandenen Quellen entwickeln, ohne Originalfirmware umzuschreiben.
  Neue Sound-/Sprachbefehle brauchen erst eine geprüfte Schnittstelle und
  reale Tests; ein vorhandener LPC-Dekoder ist noch kein Text-to-Speech.

## Reproduzieren

Voraussetzungen: eigene passende ZIPs lokal unter `examples/zips/`,
MAME 0.264, Python mit dem Paket `z80` und optional `z80dasm` 1.1.6.
Die ZIPs sind in `.gitignore` ausgeschlossen. Keine Firmware oder
Disassemblierungen committen; die untenstehenden Tools lesen ROMs nur lokal.

```sh
/usr/games/mame -rompath examples/zips -verifyroms gl6000sl
/usr/games/mame -rompath examples/zips -verifyroms prestige
python3 info/gl6000sl_rom_analyse/probe_nmi.py examples/zips
```

Die nächsten Befehle benutzen ausschließlich die Emulation; die RAM-Probe
schreibt **im Emulator** und stellt ihre Testwerte zurück:

```sh
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy /usr/games/mame gl6000sl \
  -rompath examples/zips -skip_gameinfo -video none -sound none -nothrottle \
  -autoboot_delay 0 -autoboot_script info/gl6000sl_rom_analyse/probe_banks.lua \
  -seconds_to_run 3
```

Für den Prestige `gl6000sl` im obigen Aufruf durch `prestige` ersetzen.
MegaCart-Bankpfad mit Taste `1` oder `2`, wobei der Pfad auf das vorhandene
64-KiB-Image zeigen muss:

```sh
MENU_KEY=1 SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy /usr/games/mame gl6000sl \
  -rompath examples/zips -cart examples/261207_megacart/out/megacart-64k-20261207-094616Z.bin \
  -skip_gameinfo -video none -sound none -nothrottle -autoboot_delay 0 \
  -autoboot_script info/gl6000sl_rom_analyse/probe_menu.lua -seconds_to_run 5
```

`probe_banks.lua` und `probe_menu.lua` sind für die beschriebenen
MAME-Gerätemodelle geschrieben, nicht für reale Hardware. Ein erfolgreicher
Prozessstart allein ist kein bestandener Funktionstest: die ausgegebenen
Bankwerte sind mit den oben beschriebenen Ergebnissen zu vergleichen.

## Nächste Fragen

1. Reale ROM-Dumps mit diesen Referenz-Hashes vergleichen und Aliasverhalten
   zusätzlicher Banknummern am konkreten Gerät vorsichtig untersuchen.
2. Cartridge-RAM und Schreibschutz getrennt modellieren und nur nach
   Dokumentation der realen Hardware testen; keine Hot-Swap-Annahme.
3. NMI-Datenformat, `F985–F988`, Ende und Abbruch in weiteren isolierten
   Modellen untersuchen. Für echten Sound fehlt insbesondere die validierte
   elektrische und zeitliche Umsetzung.
4. Prestige-Sprachfunktionen durch gezielte Firmware-Analyse identifizieren;
   MAMEs fehlenden Chip nicht mit nicht vorhandener Hardware verwechseln.
5. Erst danach eine abgesicherte eBASIC-Schnittstelle und regressionsfähige
   Tests entwickeln.

## Quellen

* [MAME prestige.cpp, analysierter öffentlicher Stand][mame]; installiert
  wurde das Ubuntu-Paket MAME 0.264, das nicht derselbe Quellstand ist.
* [hotkeymuc: speech.h][speech] und [Soundexperiment][experiment].
* [MegaCart-Anleitung](../../examples/261207_megacart/README.md) und
  [RAM-Diagnose](../../examples/ram_test_gl6000sl/README.md).
* [Sitzungsprotokoll](../2026-12-07_rom_analyse_session.md).

[mame]: https://github.com/mamedev/mame/blob/b7d5787e682050f5c5ce9fddcc895ed1f2bb1b2d/src/mame/vtech/prestige.cpp
[speech]: https://github.com/hotkeymuc/vgldk/blob/740bc00b39e45811dce39452e7161123056cc30b/include/arch/gl6000sl/speech.h
[experiment]: https://github.com/hotkeymuc/vgldk/blob/740bc00b39e45811dce39452e7161123056cc30b/examples/experimental_gl6000sl/app_gl6000sound.c
