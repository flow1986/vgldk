## Leaderlomania 6000

[Leaderlomania 6000](examples/leaderlomania6000/README.md) ist ein vom
Open-Source-Spiel Gigalomania inspiriertes Echtzeit-Strategiespiel für den GL6000SL: Auf
4×4-Inseln sammeln die Bewohner Rohstoffe, erforschen Waffen und kämpfen
gegen Computergegner. Die Testcart bietet eine Kampagne über acht Epochen,
eigene Inseln aus der Textverarbeitung und Sprachausgaben. Das Spiel ist noch
in Entwicklung; die aktuelle Cart wurde am originalen GL6000SL getestet.

**Persistenter Speicher auf dem GL6000SL:** Editorinseln und Kampagnenstand
teilen sich das Dokument der internen Textverarbeitung. Getestet wurden
7.168 Byte (7 KiB) Text; die tatsächliche Obergrenze ist unbekannt. Der
Kampagnenstand benötigt 44 Byte, gegebenenfalls plus einen Zeilenumbruch.
Das Speichern und Lesen des Spielstands nach Aus- und Einschalten wurde am
Gerät bestätigt. Der 7-KiB-Text blieb laut Rückmeldung auch nach mehreren
Neustarts erhalten, jedoch ohne kontrollierten Persistenztest für den gesamten
Text. Die rechnerischen 8.184 Byte sind nicht als nutzbare Kapazität belegt.
[Details zum Editor-Test](examples/ram_persistence_gl6000sl/README.md#editor-textprobe-i-variable-testlängen)

**Für Einsteiger:** [Spielanleitung](examples/leaderlomania6000/ANLEITUNG.md)
· [Spielanleitung als PDF](examples/leaderlomania6000/ANLEITUNG.pdf)
· [Testcart und technische Hinweise](examples/leaderlomania6000/README.md)
· [Browser-Version](examples/leaderlomania6000/README.md#browser-version)

edited with GitHub Copilot.

## Latest GL6000SL work

* **[GL6000SL RAM persistence experiment](examples/ram_persistence_gl6000sl/README.md):**
  dedicated destructive RAM-pattern cartridge and ESP8266-guided capture and
  analysis. All nine hardware test pairs identify 787 candidate bytes, with a
  longest contiguous range of 370 bytes in bank selection 0. BASIC and editor
  data appear in selections 2 and 3. The guide documents the results and an
  experimental editor `3`-to-`4` RAM write test, confirmed successful by the
  user on real hardware. A long-text and staged-dump procedure investigates
  editor encoding and capacity; no region is proven free or battery-backed.
* **[Cyber-Abwehr Dorf-Rallye](examples/cyber_rally_gl6000sl/README.md):**
  offline 27C512 cartridge with terminal commands, seven station games,
  finale and portable save codes. Z80 model-tested; real hardware timing and
  controls still need verification.
* **[GL6000SL/Prestige ROM analysis](info/gl6000sl_rom_analyse/README.md):**
  local firmware identification, cartridge and RAM mapping, NMI/sound findings
  and reproducible MAME probes. ROM archives are not included.
* **[GL6000SL LPC-Sprachtests](info/gl6000sl_speech_lpc/README.md):**
  Hardwarebefunde zu vier verständlichen englischen Talkie-Wörtern und drei
  deutschen Frame-Mischungen (`JA`/`DA` undeutlich, `NEIN` klar). Die
  ursprüngliche Cartridge mit Talkie-Daten bleibt lokal. Eine
  [Test-Cartridge mit neu generierten deutschen Wortproben](examples/speech_test_gl6000sl/README.md)
  ist veröffentlicht; ihre Wiedergabe auf echter Hardware ist noch offen.
* **[Experimental GL6000SL MegaCart](examples/261207_megacart/README.md):**
  64 KiB eBASIC/diagnostic menu, ESP save slots, mouse input, RAM/ROM tools,
  dump comparison and serial consoles. ESP slots 6–9 are seeded with a
  RAM-byte probe, shooter, mouse test and eight-sprite game. Internal sound stays disabled
  due to the documented current-draw risk; live cartridge hot-swap is not
  enabled. The user reports that the 64 KiB MegaCart boots on real hardware
  and opens eBASIC and the RAM test.
  eBASIC slot 6 provides a safe `DIM`-allocated RAM-byte test; BASIC
  `SAVE`/`LOAD` remains fixed at 9600 baud, now also the diagnostic default.
  Existing saved ESP baud settings are retained. The web editor handles
  eBASIC binary slots; old VGL BASIC support was removed from this ESP.
  Menu, eBASIC and MegaCart diagnostics now use larger 40×12 text. SAVE/LOAD
  and web-to-cartridge console reception use a new measured synchronization;
  flash the new 64 KiB cartridge and ESP images together. The user confirmed
  bidirectional console communication and eBASIC SAVE/LOAD on real hardware
  with the previous version; other baud rates and long-term operation remain unverified.
  The new keyboard/mouse matrix diagnostic updates changed rows without clearing
  the screen; its mouse mappings still need physical verification.
  The experimental `P` RAM-retention probe writes selected 8-byte markers
  only after confirmation; back up data first, as its locations and bank
  aliasing are not known to be safe. See the guide for the OFF/ON procedure.
  The experimental `G` pattern test overwrites all four RAM selections;
  the ESP can evaluate six baseline/after pairs and save a candidate report.
  Results do not prove free or battery-backed RAM, and real hardware testing is pending.
  Timestamped images, wiring and limits are in the detailed guide; the ESP8266
  build uses approximately 55% RAM, 92% IRAM and 34% of the application flash.
  [Session summary](info/2026-12-07_megacart_update.md).
* **[eBASIC6000](ebasic6000/README.md):** a separate BBC BASIC-based
  cartridge port with a German keyboard editor, `LIST /P`, graphics and
  sprites. The user confirmed the README hardware tests, OFF and the
  optimized built-in shooter on a real GL6000SL. The shooter is somewhat
  slower while a key is held.
* **OneROM and banking:** the user's OneROM sits in a ZIF socket wired
  1:1 in place of the original cartridge chip. The
  [27C512 test](examples/27c512_test_cart/README.md) detected four distinct
  16-KiB banks on this setup by their markers; it does not test every byte
  or timing. eBASIC currently uses only two banks. Eight banks / 128 KiB
  remain unverified and require checking the OneROM type, pinout and wiring.
* **[ROM dumper baseline](rom_dumper_gl6000/README.md):** experimental
  cartridge and PC receiver for the initial 16-KiB CPU window only, without
  bank switching or cartridge hot-swapping. Seven model and receiver tests
  pass, but UART timing, electrical levels and the dump have **not** been
  tested on the real device. Full internal ROM, external cartridges and
  SRAM are not yet supported. The small 4×20 text adapter is not a complete
  Genio compatibility layer.
* **[Multi-Test-Cartridge](examples/ram_test_gl6000sl/README.md):** the
  RAM-bank marker/full tests, raw keyboard-matrix diagnostics, a visible
  16-KiB ROM-window dump, an experimental 1-MiB internal ROM dump and
  32-KiB snapshots of four modeled RAM banks. The ESP8266 receives checked
  captures and its web UI downloads, deletes and byte-compares saved files,
  with paged, address-labeled hex/ASCII views highlighting differences.
  Short ROM filenames avoid the ESP8266 LittleFS open limit; older long
  published names are safely renamed when opened.
  Dump transfers offer selectable 9600, 14400, 19200 and experimental
  23040 baud plus a short CRC-checked GL-to-ESP link test.
  19200 baud is the cartridge and fresh ESP default; an existing saved ESP
  setting is retained. BASIC storage still requires 9600 baud.
  The user reports that the hardware link works; the new fastest rate still
  needs testing.
  Internal ROM banking follows MAME's port `0x50` model and is not confirmed
  on real hardware; the active RAM bank contains live program/stack data and
  is not an atomic snapshot. External cartridge dumping is not implemented.
  Detailed usage, limits and SparkFun BOB-12009 wiring are in the example
  guide. Cartridge and ESP images are built with UTC timestamps.
  A [RAM-dump comparison and follow-up procedure](examples/ram_test_gl6000sl/README.md#5-internes-basic-dump-befund-und-nächster-versuch)
  documents a possible tokenized internal BASIC line in bank 2; the Genio
  2000 token table supports `B2 = PRINT`, but full compatibility and the
  permanent storage location remain unverified. Raw dumps are kept private.
* **Next steps:** back up OneROM contents, ESP slots and WLAN settings before
  flashing or testing. Verify the internal bank map, the new 23040-baud timing,
  RAM snapshots and ESP comparison on real hardware. Do not hot-swap
  cartridges. Keep captured ROMs private and out of Git.
* **Build limits:** the ESP8266 now uses a 3-MB LittleFS layout to hold and
  compare multiple full internal ROM captures. This changes the prior
  2-MB filesystem partition location; export existing data before flashing,
  because it will not migrate automatically. Other diagnostics and the new
  23040-baud timing remain unverified on physical hardware.

Detailed decisions, tests and open questions are in the
[GL6000SL session notes](info/2026-11-30_gl6000sl_basic_cartridge_portierung.md).

## GL6000SL: ROM/RAM-Breadboard-Versuch

**Status: Schaltungskonzept, kein erprobter oder anschlussfertiger
Schaltplan.** ROM und RAM dürfen niemals gleichzeitig den Datenbus treiben.
Falsche Belegung, Pegel oder Buskonflikte können Gerät und Module beschädigen.
Die folgenden Steckerkontakte sind Kandidaten aus einer Netzliste, nicht
für diesen 6000SL bestätigte Messwerte. Vor einem gemeinsamen Test fehlen
insbesondere die geprüfte Cartridge-Freigabe `/C`, die Signaltimings und
die genaue OneROM-Steuerung. Wenn sie nicht geklärt sind: nicht verbinden.

Der eigene Super-Speicher konnte laut Nutzertest am 6000SL bereits mit
BASIC und Textverarbeitung speichern und laden. Er enthält einen
`KM62256BLG-10`, also 32 KiB SRAM. Das belegt einen funktionierenden
Schreibpfad mit diesem Originalmodul, nicht die hier vorgeschlagene
Kombination. Die vier ROM-Banken `20–23` wurden auf dem OneROM anhand
von Markierungen erkannt; ihre tatsächlichen Steckerpegel und weitere
RAM-Bankwerte sind damit nicht bestimmt.

### Teile für den Versuch

| Teil | Vorschlag |
|---|---|
| ROM | Vorhandenes OneROM im funktionierenden 27C512-Modus, 64 KiB Inhalt. |
| RAM | **Alliance AS6C62256-55PCN**, 32K × 8, 2,7–5,5 V, 55 ns, **PDIP-28 mit 600 mil**: direkt breadboard-tauglich, sofern erhältlich. [Herstellerdatenblatt](https://www.alliancememory.com/wp-content/uploads/AS6C62256-23-March-2016-rev1.2.pdf), Bestellangaben Seite 11. Die 55 ns allein beweisen nicht das gesamte Bustiming. |
| Decoder | [TI SN74HCT139N](https://www.ti.com/product/SN74HCT139), DIP-16, 4,5–5,5 V, zwei Decoder mit aktiv niedrigen Ausgängen. |
| Zusätzliche Logik | [TI SN74HCT32N](https://www.ti.com/product/SN74HCT32), DIP-14, vier ODER-Gatter, als Kandidat für die unten gezeigten aktiven Low-Signale. |
| Aufbau | Passender 36-Kontakt-Cartridgeadapter mit eindeutiger Orientierung, Breadboard, kurze Jumper, Multimeter; möglichst 5-V-geeigneter Logikanalysator/Oszilloskop. Je IC ein 100-nF-Keramikkondensator nahe VCC/GND. |

Die Verfügbarkeit des DIP-Typs ist nicht geprüft. Alternative:
[AS6C62256B-45SIN](https://www.alliancememory.com/AS6C62256B/) mit
passendem **SOP-28-330-mil-auf-DIP-28-Adapter**; das ist ein SMD-Chip und
muss für das Breadboard aufgelötet werden. Vor Bestellung Pinout und
Versorgung des tatsächlich gelieferten Bauteils prüfen. Ohne Pufferung
ist der SRAM flüchtig; eine Batterie oder F-RAM ist für diesen ersten
Versuch nicht vorgesehen.

### Prinzip und Bankaufteilung

```text
GL6000SL 36 Kontakte ── passender Adapter ──┬─ A0–A15, D0–D7 ── OneROM
                                            ├─ A0–A14, D0–D7 ── SRAM
                                            └─ Steuersignale ─── Decoder/Logik
                                                                   │
                                      getrennte ROM- und RAM-Freigabe
```

**Hypothese:** Falls die als A16 bezeichnete Leitung verfügbar und passend
geschaltet ist, könnte `A16=0` bis zu 64 KiB ROM und `A16=1` bis zu
32 KiB RAM auswählen. RAM-A14 wählt innerhalb des RAM zwei 16-KiB-Seiten;
RAM spiegelte sich bei dieser einfachen Dekodierung über A15. Dazu muss
man zuerst prüfen, welche Port-52-Werte tatsächlich A14–A16 erzeugen.
**Nicht annehmen**, dass `20–23` A16=0 oder dass `24–27` RAM auswählen:
das ist nicht gemessen. Der Decoder schaltet Chipfreigaben, er ersetzt
keine Adressleitungen und erhöht die adressierbare Kapazität nicht selbst.

Ein mögliches *logisches* Beispiel, nur bei nachgewiesenem aktiv niedrigem
`/C` für gültige Cartridge-**Lese- und Schreibzyklen**, gültigen `/RD`
und `/WR` und stabiler Bankauswahl:

| Bedingung | `/Y0` | `/Y1` | Beabsichtigt |
|---|---:|---:|---|
| `/C=1` | 1 | 1 | beide inaktiv |
| `/C=0`, `A16=0` | 0 | 1 | ROM-Bereich |
| `/C=0`, `A16=1` | 1 | 0 | RAM-Bereich |

Der 74HCT139N kann dafür prinzipiell `/C` an Pin 1 (`/1G`), A16 an
Pin 2 (`1A`) und GND an Pin 3 (`1B`) erhalten; `/Y0` ist Pin 4 und
`/Y1` Pin 5. Versorgung: Pin 16 VCC, Pin 8 GND. Unbenutzte zweite
Decoderhälfte: Pin 15 an VCC, Pins 13 und 14 an GND; deren Ausgänge
bleiben offen. Das sind **IC-Pins**, keine Cartridge-Kontakte.

Ein logischer Ansatz für zusätzliche Freigaben wäre
`/ROM_CE = /Y0 OR /RD`, `/RAM_CE = /Y1`, `/RAM_OE = /RD` und
`/RAM_WE = /WR OR NOT_WRITE_OK`. Die ODER-Funktionen könnte der
74HCT32N bereitstellen; `NOT_WRITE_OK=1` sperrt Schreiben. Dessen Versorgung
und unbenutzte Eingänge müssen nach Datenblatt definiert sein. Damit ist
die konkrete Schaltung aber **noch nicht fertig**: Die OneROM-Pin-20/22-
Steuerung muss zur tatsächlich verwendeten 27C512-Konfiguration und zur
Originalfreigabe passen. Die Steuerung darf insbesondere beim Schreiben
keinen ROM-Ausgang aktivieren. `/C` muss außerhalb des Moduls ungültig
sein und beim Schreiben ebenso wie beim Lesen funktionieren – ein reines
Lese-Enable genügt nicht. Den RAM-Schreibschutz anfangs fest sperren;
ein Handschalter allein ist kein geprüfter Reset-/Brownout-Schutz.

Auch die Wahrheitstabelle garantiert keine kurzzeitige Treibertrennung:
Bankwechsel nur außerhalb aktiver Zugriffe und Freigabe-/Abschaltzeiten
von OneROM, SRAM und Logik prüfen. Falls das nicht gewährleistet ist,
ist zusätzliche Verriegelung nötig. Die existierende RAM-Testcartridge
testet **internes** RAM; für externes Cartridge-RAM brauchen wir erst
eine passende, separat geprüfte Testsoftware.

### Kandidaten für die Verdrahtung

[Hotkey-/Kresp0-Kontaktliste](https://github.com/kresp0/vtech-genio2000-rom-dumper/blob/99db5f49ed798b205073a70fba7ac2e80bc40e89/hardware/PINOUT_36.md):
Kontakt 5 `/WR`, 12 A16, 33 `/RD`, 34 Versorgung, 18/32 GND.
Kontakt 35 ist ungeklärt; weder seine Funktion noch ein geeignetes `/C`
einfach voraussetzen. Zählrichtung, Ober-/Unterseite, Durchgang und
Versorgung für den eigenen Adapter prüfen. Die folgenden Verbindungen
sind **ebenfalls Kandidaten**, kein verifizierter GL6000SL-Pinplan:

| Signal | Kontakt | SRAM-Pin | Signal | Kontakt | SRAM-Pin |
|---|---:|---:|---|---:|---:|
| A0 | 9 | 10 | A8 | 15 | 25 |
| A1 | 10 | 9 | A9 | 14 | 24 |
| A2 | 26 | 8 | A10 | 11 | 21 |
| A3 | 25 | 7 | A11 | 13 | 23 |
| A4 | 24 | 6 | A12 | 20 | 2 |
| A5 | 23 | 5 | A13 | 16 | 26 |
| A6 | 22 | 4 | A14 | 17 | 1 |
| A7 | 21 | 3 | | | |
| D0 | 8 | 11 | D4 | 30 | 16 |
| D1 | 7 | 12 | D5 | 29 | 17 |
| D2 | 6 | 13 | D6 | 28 | 18 |
| D3 | 31 | 15 | D7 | 27 | 19 |

SRAM-PDIP-Pins nach [Herstellerdatenblatt](https://www.alliancememory.com/wp-content/uploads/AS6C62256-23-March-2016-rev1.2.pdf):
VCC 28, GND 14, `/CE` 20, `/OE` 22, `/WE` 27. Der Adapter muss diese
Pinfolge bei Verwendung der SOP-Alternative tatsächlich 1:1 auf seine
DIP-Stifte führen. Nicht mit einem
27C512-Sockel gleichsetzen: Ein SRAM hat andere Steuer-/Adressfunktionen.
OneROM nach seiner eigenen geprüften 27C512-Pinbelegung verbinden.

### Vorgehen

1. Daten sichern; nur stromlos und ohne eingestecktes USB umverdrahten,
   keine Cartridge im Betrieb einsetzen. Vor Durchgangsmessungen auch
   Pufferbatterien trennen: Dabei können Daten verloren gehen.
2. Adapterorientierung und Verbindungen messen, auf Kurzschluss prüfen;
   zuerst nur den bisherigen OneROM-Pfad ohne SRAM/Decoder nachbauen und
   testen. Versorgung und zulässige Last prüfen; keine externe 5-V-Quelle
   parallel zum Gerät und keine Rückspeisung über USB.
3. Decoder zunächst **getrennt vom 6000SL** mit geeigneter strombegrenzter
   5-V-Versorgung prüfen: alle Zeilen der Wahrheitstabelle messen. Danach
   Signale und Bankwerte am Gerät passiv prüfen; unbekannte Kontakte nicht
   aktiv treiben. Ohne geeignetes `/C`, `/RD`, `/WR` und Zeitnachweis
   nicht zum gemeinsamen Aufbau übergehen.
4. Erst mit verifizierter Freigabe SRAM verbinden und `/WE` gesperrt
   halten. ROM-Start, Buskonfliktfreiheit und RAM-Leseauswahl prüfen;
   anschließend mit geeigneter Testsoftware gezielt schreiben, zurücklesen
   und beide RAM-Hälften auf Spiegelungen testen. Bei unerwartetem Verhalten
   ausschalten und Verdrahtung/Messwerte prüfen.
5. Für persistente Spielstände später separat eine geprüfte Puffer- und
   Unterspannungsschutzschaltung oder geeignetes nichtflüchtiges RAM
   entwickeln. Der Breadboard-Versuch allein beweist weder Datenerhalt
   noch sicheres Verhalten beim Ein-/Ausschalten.

Weitere Hintergründe: [Multimodul-Sitzung](info/2026-12-07_multimodul_session.md)
und [Genio Super Memoria](https://github.com/kresp0/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/docs/firmware/SUPER_MEMORIA.md).

## Changes in this fork

Compared with [hotkeymuc/vgldk](https://github.com/hotkeymuc/vgldk):

* **GL6000SL keyboard:** fixed SDCC calling convention, extended German key
  mappings, added a [keyboard test](examples/keyboard_test_gl6000sl/) and
  [investigation notes](info/2026-09-15_gl6000sl_keyboard_session.md).
* **GL6000SL power-off:** shared routine and
  [test cartridge](examples/poweroff_gl6000sl/README.md); the sequence was
  confirmed on one real GL6000SL. Applications must handle the OFF key
  themselves. See the [power-off session](info/2026-11-28_gl6000sl_poweroff_session.md).
* **[VGL BASIC](examples/basic/README.md):** line-numbered interpreter with
  graphics, sprites, OFF-key handling and serial program storage; includes a
  [BASIC shooter example](info/2026-11-29_basic_shooter.md).
* **[Wemos BASIC Store](examples/basic/esp_basic_store/README.md):** web editor,
  Wi-Fi setup and persistent program slots for `CSAVE`/`CLOAD`. Serial transfer
  and wiring are not yet hardware-verified; see the
  [session and wiring notes](info/2026-11-29_wemos_basic_session.md).
* **Games and demos:** added [Pac-Man](examples/pacman/),
  [Roguelike](examples/roguelike/) and a simplified
  [Dungeon Bash](examples/dungeonbash/), and improved
  [Raycast](examples/raycast/). See the
  [game notes](info/2026-09-18_pacman_raycast_dungeonbash_session.md) and
  [Dungeon Bash notes](info/2026-09-20_dungeonbash_port_session.md).
* **Development:** added [MAME keyboard tracing](tools/mame_debug/) and
  VS Code C/C++ configuration; further session records are in [info](info/).

The fork has not merged upstream's GL2000/GL4000 power-off change; its
GL6000SL implementation uses the same sequence separately.


![VGLDK Logo](/info/VGLDKLogo.svg)

VTech Genius Leader Development Kit - an unofficial software development kit (SDK) for Z80 based VTech "Genius LEADER" learning computers (aka. "PreComputer", "YENO MisterX", "Genio" or "Compusavant").
This project is in no way affiliated with the VTech company. This is a pure hobby project, everything is provided as-is.

This project is still heavily *work in progress*, but quite usable. For some working proof-of-concept stuff, visit the [Hackaday project page](https://hackaday.io/project/166921-v-tech-genius-leader-precomputer-hacking) and get started using the zipped snapshots of "VGL CP/M" and other SDCC code examples.

![CP/M running on GL4000](/info/CPM_on_GL4000_small.jpg)

## Target platforms
	pc1000
		- VTech PreComputer 1000 [US/UK]
		- YENO Mister X [DE]
	gl2000
		- VTech PreComputer 2000 [US/UK]
		- VTech Genius LEADER 2000 [DE]
		- VTech Genius LEADER 2000 PLUS [DE]
		- VTech Genius LEADER 2000 Compact [DE]
		- VTech PreComputer THINK BOOK [UK]
		- YENO Mister X2 [DE]
	gl4000
		- VTech Genius LEADER 4000 Quadro [DE]
		- VTech Genius LEADER 4004 Quadro L [DE]
		- VTech PreComputer POWER PAD [UK]
	gl6000sl
		- VTech Genius LEADER 6000 SL [DE]
		- VTech Genius LEADER 7007 SL [DE]
		- VTech PC PRESTIGE [US]
		- VTech PC Navigator [US]
		- (YENO COMPUSAVANT [FR])

Newer models ("CX" series, circa 1999 onward) use a completely different system architecture, namely a CompactRISC CR16B CPU. Refer to the [VCXDK](https://www.github.com/hotkeymuc/vcxdk) for those models.

## Files
* examples: Some demonstrative use cases and experiments
* include: Hardware drivers and a rudimentary libc environment
* tools: Scripts that help development

## Recent fix: gl6000sl keyboard driver returned garbage row-select values
The `keyboard_matrix_out()` function in `include/arch/gl6000sl/keyboard.h` (used by every GL6000SL/7007SL/Prestige
keyboard read - `keyboard_ispressed()`, `keyboard_update()`, `keyboard_inkey()`, ...) fetched its byte parameter
from the stack (`ld hl,#2; add hl,sp; ld a,(hl)`), assuming SDCC always pushes function arguments onto the stack.
With the SDCC version now in use, a single byte parameter to a `__naked` function is instead passed directly in
register A and never pushed - so the function was reading leftover/garbage stack bytes instead of the intended
row-select value on every single call. This silently broke keyboard input on real hardware (and in MAME): most
keys did nothing, some produced seemingly random/ghosted scancodes, and games like the raycast demo effectively
read noise (which happened to often decode as "turn left"). Fixed by reading the parameter straight from
register A instead of the stack. See `examples/keyboard_test_gl6000sl/` for a small cart that live-displays the
raw matrix state, scancode, keycode and decoded charcode for every key press - useful for verifying keyboard
drivers/mappings on real hardware. `tools/mame_debug/` also has a MAME Lua script for tracing keyboard port I/O.

The test cart was also used to verify the German GL6000SL-specific mappings for `ue` (0x04), `oe` (0x2d) and
`ae` (0x35), as well as the dual-label keys Help/Player 1, Right/Player 2 and Insert/Delete. The driver now
includes those mappings and a preliminary ALT calculator-symbol map based on the red keycap labels. The latter
still needs confirmation on real hardware. `FONT_FULL_ASCII` must be defined before including `vgldk.h` when an
application needs the optional CP437 glyphs used for umlauts and calculator symbols; not all font/display paths
have been verified to render those glyphs yet.

The physical OFF key is matrix scancode 0x38. Earlier `OUT 0x55,0xfc` experiments did not shut down the
GL6000SL permanently. The later upstream `OUT 0x12,0x01` sequence worked on the user's real GL6000SL and
is now available through `poweroff()`; see the [power-off session](info/2026-11-28_gl6000sl_poweroff_session.md).

A complete record of the keyboard investigation, confirmed mappings, build requirements and remaining open
hardware questions is in [GL6000SL keyboard session notes](info/2026-09-15_gl6000sl_keyboard_session.md).

## Recent addition: sprite-based tile games and real-time WASD input
Two new GL6000SL cart examples show how to build a small tile/sprite game instead of a text-mode demo:
`examples/roguelike/` (turn-based rogue-like with patrolling monsters and a simplified fight) and
`examples/pacman/` (real-time Pac-Man clone with a proper maze, wrap-around side tunnels, power pellets that
freeze the ghosts for a while, lives and a restart menu). Both share the same low-level approach and are a good
starting point for the next tile-based game:

* **Byte-aligned sprite blitting**: tiles are fixed at 8x8 pixels and the grid's pixel origin (`GRID_X`) is kept
  a multiple of 8, so every tile occupies exactly one framebuffer byte per row. This lets `draw_tile()` just
  copy 8 raw bytes per sprite straight into the framebuffer (`lcd_addr + row*LCD_SCANLINE_SIZE + column_byte`)
  with no bit-shifting - much simpler and faster than `lcd_draw_glypth_at()`'s arbitrary-x text rendering.
* **Two different input styles, both needed**:
  * `keyboard_getchar()` / `keyboard_inkey()` are **edge-triggered** (fire once per physical keypress, no
    typematic repeat) - fine for turn-based games (`examples/roguelike/`) where one keypress = one move.
  * For **real-time/continuous** movement (`examples/pacman/`), poll the *currently held* keys instead: call
    `keyboard_update()` once per tick, then check the live `keyboard_pressed[]` scancode array (e.g.
    `KEY_CODES[keyboard_pressed[i]] == 'd'`). This is level-triggered and lets Pac-Man keep gliding in the last
    chosen direction without requiring a fresh keypress every tile, and also enables a debounced "confirm"
    button (see `wait_for_enter()` in `examples/pacman/pacman.c`) for game-over/restart menus.
  * There is no hardware timer/millis() used here - `pacman.c`'s `delay()` is a plain busy-wait (nop loop) and
    `FRAME_DELAY`/`PLAYER_TICKS`/`GHOST_TICKS` are untuned guesses; they will very likely need adjusting once
    tested on real hardware or in MAME, since busy-wait timing differs between emulation and real Z80 speed.
* **`void main()` (no `__naked`, no params) with local variables works fine** for cart targets, matching
  `raycast.mahnke.c` - only the no-args/no-return-value signature matters (see the `main()` pitfall noted in
  `info/2026-09-15_gl6000sl_keyboard_session.md`), `__naked` itself is not required.

Prebuilt 8KB cart binaries for the three game examples (`raycast`, `roguelike`, `pacman`) are committed under
each `examples/*/out/*.cart.*kb.bin` (normally `**/out` is gitignored as a build directory; these three are
force-added on purpose so they can be loaded straight into MAME/real hardware without a local SDCC toolchain).

## Recent addition: a small line-numbered BASIC interpreter
`examples/basic/` is a classic 1980s-style BASIC that runs standalone on the cartridge - type a line starting
with a number (e.g. `10 PRINT "HI"`) to store it in the program, type a line without one to execute it right
away. It's a "leichtes"/lightweight BASIC on purpose: `LET`(optional)/`PRINT`/`INPUT`, `IF ... THEN <line>|
<stmt>`, `GOTO`, `GOSUB`/`RETURN`, `FOR`/`TO`/`STEP`/`NEXT`, `REM`, `END`/`STOP`, `PEEK(addr)`/`POKE addr,val`,
`PLOT x,y[,c]`/`LINE x0,y0,x1,y1` for simple framebuffer drawing, `SOUND freq,len`/`BEEP`, `CLS`, `RND(n)`/
`ABS(n)`, and `LIST`/`RUN`/`NEW`. Variables are 26 signed 16-bit integers (`A`-`Z`, no strings/arrays - keeps
the interpreter small). The whole program is kept as plain text (2-byte line number + text per line, sorted,
directly in a fixed RAM array - "im internen RAM"), and statements are re-parsed from that text every time
they run instead of being compiled to bytecode - no dynamic memory needed, matching every other example here.
`GOTO`/`GOSUB`/`RETURN`/`NEXT` all work by having the statement set a global "jump target" pointer that the
main run loop picks up, and `FOR`/`GOSUB` resume execution at the start of the *next* program line rather than
mid-line, so `FOR ... TO ... STEP` must be the last statement on its line - a deliberate simplification to
avoid tracking mid-line resume points. `PLOT`/`LINE` reuse the same direct framebuffer bit-set technique as the
sprite blitting in `examples/pacman/`/`examples/roguelike/` (see above). It also has `IF ... THEN <line> ELSE
<line>`, `SAVE`/`LOAD` (a volatile backup/undo RAM slot), `CSAVE`/`CLOAD` for external serial storage,
and `EDIT n` to re-open an existing line for editing. The
REPL's line editor supports LEFT/RIGHT arrow cursor movement and shows a blinking cursor block, both done by
polling the already non-blocking `keyboard_inkey()` in a busy-wait loop (no hardware timer needed) and toggling
an XOR'd character cell the same way `lcd_draw_glypth_at()` splits bits across byte boundaries for
non-8-pixel-wide fonts. Builds as a 32KB cart (`CART_SIZE_KB = 32`, ~20KB used) since the full tokenizer/
expression-parser/FOR-GOSUB-stack machinery no longer fits an 8KB one.

## Getting started
* Clone this repo to some nice place
* Make sure you have SDCC (Small Devices C Compiler) installed
* Make sure you have MAME and "Genius Leader" ROMs installed if you wish to use emulation
* Enter an example directory (e.g. "monitor")
* Look at the `Makefile` and configure the desired target system and configuration flags
* Run `make cart` to compile a cartridge ROM file that can be burned or loaded into MAME
* Run `make emu` to start MAME with the compiled cartridge
* Run `make burn` to burn the cartridge ROM image to an EEPROM using MiniPro
* For speedy development you can connect a 5V TTL USB-to-serial adaptor to the VTech's parallel port (TX to BUSY, RX to DATA) and upload "apps" using `make app` and `make upload` (device must be running the monitor ROM)
* Take a look at the ParallelBuddy Arduino sketch which allows accessing files from SD card or from network

## History
* Started as a stand-alone reverse engineering project in late 2016
* Incorporated the code into the Z88DK repo Development branch (see z88dk.org, platform "vgl")
* Re-visited the whole project using just SDCC in 2019 (see [Hackaday project page](https://hackaday.io/project/166921-v-tech-genius-leader-precomputer-hacking))
* Several sub-projects emerged (CP/M, DOS, serial loader, bus buddy, ...) which I now try to develop under a common development environment
* As of 2020, the VGLDK hardware drivers have become much cleaner "pure C" implementations than the previous Z88DK assembly versions
* CP/M for Genius Leader 4000 series has been completely re-written in 2023-08

## Further Reading
* [Hackaday project page](https://hackaday.io/project/166921-v-tech-genius-leader-precomputer-hacking)
* [Discussion on the Z88DK forum](https://www.z88dk.org/forum/viewtopic.php?id=10055)
* [VTech hardware development](https://www.thingiverse.com/thing:3108809)
* [Alexandre Botzung dissecting the YENO COMPUSAVANT](https://alexandre.botzung.fr/fr/analyse-du-yeno-compusavant)
* [VCXDK for newer VTech models](https://www.github.com/hotkeymuc/vcxdk)
* [VTech on Fandom](https://vtech.fandom.com/wiki/VTech_Wiki)

2023-08-23 Bernhard "HotKey" Slawik
