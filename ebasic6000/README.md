# eBASIC6000

## Status: experimentelles Cartridge-Image

Hier entsteht eine Portierung von eBASIC auf den Genius LEADER 6000 SL.
Das Image [ebasic6000-onerom-32k.bin](out/ebasic6000-onerom-32k.bin) ist
ein **experimenteller Teststand**, kein auf dem 6000SL bestätigtes Release.
Bildschirm, Tastatur, Interpreter und Sprites sind im vereinfachten
Z80-Modell getestet, aber weder in MAME noch auf dem 6000SL oder OneROM.
Insbesondere fehlen die vorerst zurückgestellte ESP-Speicherung und
mehrere BASIC-Systemdienste. Das Genio-Originalimage nicht als 6000SL-Image
verwenden.

Ziel ist, BASIC-Befehle vollständig einzutippen; die Genio-Aktivitätstasten
als Befehls-Hotkeys werden für den 6000SL nicht benötigt.

## Herkunft

- [eBASIC für Genio 2000](https://github.com/kresp0/ebasic), Santiago Crespo,
  Stand `404a5152d1a4744d9a7b96374c2fc10c6a9cc493`, Lizenz
  [0BSD](upstream/LICENSE).
- Der enthaltene BASIC-Interpreter BBCZ80 stammt von Richard T. Russell,
  [zlib-Lizenz](upstream/bbcz80/licence.txt). Lizenzhinweis und Herkunft
  müssen bei einer Weitergabe erhalten bleiben; Änderungen am BBCZ80-Quelltext
  müssen als solche gekennzeichnet werden.

Die Quellen unter [upstream/](upstream/) sind das Genio-Original, keine
6000SL-Portierung. Seine [Originaldokumentation](upstream/README.md) beschreibt
die dortigen BASIC-Befehle und die Genio-spezifische Bedienung; sie ist
**noch keine Befehlsreferenz für eBASIC6000**.

## Original-Build zum Vergleich

Mit `sdasz80`, `sdldz80`, Python 3 und Make:

```sh
cd ebasic6000/upstream
make SM=0 image
```

Das Ergebnis `ebasic_gl2000_AT28C256_32K.bin` ist ausschließlich für den
Genio-Originalaufbau. Es verwendet Genio-Bankumschaltung und -Hardware.
Der Build belegt nicht, dass die Portierung auf dem 6000SL funktioniert.

## Erste Schritte und BASIC-Befehle

Nummerierte Zeilen werden im flüchtigen RAM abgelegt, unnummerierte direkt
ausgeführt:

```basic
10 FOR I=1 TO 5
20 PRINT "HALLO ";I
30 NEXT I
RUN
```

Die folgende Liste beschreibt die vom Interpreter bereitgestellten
Befehlsgruppen. Sie sind nicht alle einzeln auf dem 6000SL geprüft; der
Modelltest umfasst unter anderem `RUN`, `PRINT`, `IF`, `FOR`, `NEXT`, `DIM`,
Arrays, Strings, `OSCLI` und `INKEY(0)`. Von der Plattform abhängige und
noch fehlende Befehle stehen im Abschnitt „Nicht verfügbar“.

| Befehl / Syntax | Funktion |
|---|---|
| `RUN` | Programm von Anfang an starten |
| `LIST` / `LIST a,b` | Programm oder Zeilenbereich anzeigen |
| `NEW`, `OLD` | Programm löschen bzw. nach `NEW` wiederherstellen, sofern sein Inhalt noch erhalten ist |
| `DELETE a,b`, `RENUMBER [start[,schritt]]` | Zeilenbereich löschen bzw. Programm umnummerieren |
| `LET A=5` oder `A=5` | Variable zuweisen; `%` für Integer, `$` für Strings |
| `DIM A%(2)` | Array anlegen, hier `A%(0)` bis `A%(2)` |
| `PRINT A;" Text"`, `INPUT "Name",N$` | Ausgabe bzw. Eingabe; `;` verbindet Ausgaben |
| `CLS`, `PRINT TAB(x,y);"Text"` | Bildschirm löschen bzw. Text positionieren |
| `POS`, `VPOS`, `SPC(n)` | Textspalte, Textzeile bzw. Leerzeichen bei `PRINT` |
| `IF bedingung THEN ... ELSE ...` | bedingte Ausführung |
| `GOTO zeile`, `GOSUB zeile`, `RETURN` | Sprung bzw. Unterprogramm |
| `FOR I=a TO b STEP s` / `NEXT I` | Zählschleife; `STEP` ist optional |
| `REPEAT` / `UNTIL`, `WHILE` / `ENDWHILE`, `EXIT` | weitere Schleifen und vorzeitiger Schleifenausstieg |
| `DATA`, `READ`, `RESTORE` | Daten im Programm ablegen und lesen |
| `DEF FN`, `FN`, `DEF PROC`, `PROC`, `LOCAL`, `ENDPROC` | Funktionen und Prozeduren |
| `CASE ... OF`, `WHEN`, `OTHERWISE`, `ENDCASE` | Fallunterscheidung |
| `REM`, `END`, `STOP` | Kommentar bzw. Programmende |
| `ON ERROR`, `ERROR`, `ERR`, `ERL`, `REPORT`, `REPORT$` | Fehlerbehandlung |
| `CLEAR`, `SWAP`, `TRACE ON`, `TRACE OFF` | Variablen löschen, Werte tauschen, Zeilenverfolgung |
| `GET`, `GET$`, `INKEY(0)`, `INKEY$(0)` | Tastatureingabe; Details unten |
| `OSCLI string$` | Sprite-Sternkommando aus einem String ausführen |

Rechenoperatoren sind `+`, `-`, `*`, `/`, `DIV`, `MOD`, `^`,
Vergleiche `=`, `<>`, `<`, `>`, `<=`, `>=` und `AND`, `OR`, `EOR`, `NOT`.
Wahr ist `-1`, falsch ist `0`. Zu den eingebauten Funktionen gehören
`ABS`, `SGN`, `INT`, `SQR`, `RND`, `PI`, `SIN`, `COS`, `TAN`, `ASN`,
`ACS`, `ATN`, `RAD`, `DEG`, `EXP`, `LN`, `LOG`, `LEN`, `ASC`, `CHR$`,
`LEFT$`, `RIGHT$`, `MID$`, `INSTR`, `STR$`, `STRING$`, `VAL` und `EVAL`.

Die 8×8-Zeichenschrift bietet 30 Spalten (0–29) und 12 Zeilen (0–11).
`TAB(x,y)` setzt, `POS` und `VPOS` lesen die Textposition.

### Sprites

Für Sprites gibt es acht 8×8-Muster auf dem 240×100-Pixel-Bildschirm.
Die Erweiterungen sind Sternkommandos, nicht die gleichnamigen VGL-BASIC-
Statements:

- `*DEFSP n,zeile,bits`: Zeile 0–7 von Sprite 0–7 definieren; `bits` 0–255.
- `*DRASP n,x,y[,farbe]`: Sprite zeichnen, Farbe 1 (Standard) oder 0.
- `*MOVSP n,x,y`: Sprite an der alten Position löschen und neu zeichnen.

Sternkommandos akzeptieren Zahlen, auch negative Koordinaten und Hexzahlen
mit `&`. Für BASIC-Ausdrücke und Variablen kann `OSCLI` einen String bilden:

```basic
10 OSCLI "DEFSP 0,0,&81"
20 X=8
30 OSCLI "DRASP 0,"+STR$(X)+",80"
40 K=INKEY(0)
50 IF K=136 THEN X=X-1
60 OSCLI "MOVSP 0,"+STR$(X)+",80"
70 GOTO 40
```

Diese Darstellung enthält nur die erste Zeile des Sprites. Beim Verschieben
werden gesetzte Spritepixel an der alten Position gelöscht; überdeckte
Hintergrundpixel werden nicht wiederhergestellt. Die Routine schneidet
Sprites an den Bildschirmrändern ab.

### Tastatur und Editor

`INKEY(0)` fragt die nächste Taste ohne Warten ab und liefert `-1`, wenn
keine ansteht; `INKEY$(0)` liefert dann einen leeren String. Pfeil links,
rechts, unten und oben liefern 136, 137, 138 beziehungsweise 139. `GET`
und `GET$` warten auf eine Taste. Die Abfrage liefert Tastendrücke, keinen
kontinuierlichen Zustand einer gehaltenen Taste.

Andere `INKEY`-Wartezeiten sind noch nicht implementiert und melden einen
Fehler, statt falsche Zeitwerte vorzutäuschen. ESC bricht ein laufendes
Programm oder die Zeileneingabe ab. Der Editor unterstützt Eingabe,
Rücktaste und Enter, aber noch keine Cursorbewegung oder Zeilenrückruf;
lange umbrochene Zeilen lassen sich nur eingeschränkt mit Rücktaste
bearbeiten. Schlüsselwörter werden außerhalb von Anführungszeichen in
Großbuchstaben umgewandelt; Zeichen innerhalb von Strings bleiben erhalten.
Sonderzeichen richten sich nach dem GL6000SL-Tastaturtreiber, beispielsweise
Shift+2 für `"`, Shift+0 für `=`, Shift+6 für `&` und Alt+F für `*`.

### Nicht verfügbar

`SAVE`, `LOAD`, `CHAIN` und Dateioperationen sind nicht angebunden;
`OPENIN`, `OPENOUT` und `OPENUP` liefern 0. Ohne Speichern gehen eingegebene
Programme beim Ausschalten oder Absturz verloren. Die ESP-Speicherung ist
bewusst auf später verschoben.

`MODE`, `PLOT`, `MOVE`, `DRAW`, `LINE`, `CIRCLE`, `ELLIPSE`, `RECTANGLE`,
`FILL`, `GCOL`, `CLG`, `ORIGIN`, `POINT`, `SOUND`, `ENVELOPE`, `WAIT`,
`TIME`, `COLOUR`, `TINT`, `MOUSE`, `SYS` und `QUIT` sind nicht implementiert.
`VDU`-Steuersequenzen des Originals werden nicht vollständig interpretiert.
Die Genio-Aktivitätstasten und dessen HELP-Anleitung sind nicht eingebunden.
Die Originaldokumentation ist keine Garantie für die hier verfügbaren Befehle.

## Banktrampoline

[bank.s](bank.s) enthält eine experimentelle Anpassung der eBASIC-RAM-
Trampoline an das 6000SL-Bankregister `0x52`. Sie schalten mit den Werten
`0x20` und `0x21` zwischen zwei 16-KiB-Cartridge-Seiten im Fenster `0x8000`.
Sie sind in den Interpreter eingebunden; die RAM-Adresse `0xDA80` ist vorläufig.
Die Trampoline setzen voraus, dass das Cartridge-Fenster bereits richtig
eingeblendet ist und Interrupts deaktiviert bleiben; sie ändern `0x55` nicht.
Die reale Cartridge-Verdrahtung und das Banking müssen noch geprüft werden.

## Bauen und testen

Mit SDCC, den zugehörigen Z80-Assembler-/Linkerwerkzeugen, GCC, Python 3 und
Make:

```sh
make -C ebasic6000 check
make -C ebasic6000 check-layout
make -C ebasic6000 image
```

Für die CPU-Modelltests wird zusätzlich `z80==1.2.0` benötigt:

```sh
make -C ebasic6000 check-bank check-port
```

Der Build erzeugt das **32.768 Bytes** große Rohimage
`out/ebasic6000-onerom-32k.bin`: Seite 1 bei Offset `0000`, Seite 2 bei
`4000`, unbelegte Bytes `FF`. Es ist ein ROM-Inhalt, keine OneROM-Firmware
und keine UF2-Datei. Das Image mit dem vorhandenen OneROM-Werkzeug als
32-KiB-ROM-Inhalt laden; vorher den bisher funktionierenden ROM-Inhalt und
die OneROM-Einstellungen sichern. Das Image setzt voraus, dass die
vorhandene Cartridge die benötigte höhere Adressleitung tatsächlich bis zum
OneROM führt. Das ist für den konkreten Umbau noch nicht bestätigt.

Für einen ersten Versuch 6000SL ausschalten, bevor die Cartridge eingesetzt
oder entfernt wird; keinen Cartridge-Wechsel im eingeschalteten Zustand.
Bei Reset, leerer Anzeige oder Absturz: Gerät ausschalten und den zuvor
gesicherten ROM-Inhalt wiederherstellen. Nicht gespeicherte BASIC-Programme
gehen verloren.

Die Tests booten das erzeugte Binärimage und prüfen unter anderem
Speicherbereiche, Banktrampoline, LCD-Framebuffer, BASIC-Ausführung,
Sprite-Kommandos einschließlich Variablen sowie Links-/Escape-Eingaben.
Das Modell simuliert Bankumschaltung und Tastaturmatrix; es validiert weder
die tatsächliche Cartridge-Verdrahtung noch elektrische Eigenschaften,
die Einblendung der beiden ROM-Seiten oder das Timing.

## Noch umzusetzen und zu prüfen

- 6000SL-Start, Speicherlayout und tatsächliche Cartridge-Bankumschaltung
  auf geeigneter Hardware oder in MAME prüfen.
- Display, Editor, Tastatur und OFF-Taste auf dem 6000SL prüfen; Sound und
  weitere Systemdienste implementieren, falls gewünscht.
- Software-Sprites und nichtblockierende Spieleingabe auf echter Hardware
  prüfen und gegebenenfalls erweitern.
- Speicherung über den Parallelport und
  [ESP BASIC Store](../examples/basic/esp_basic_store/README.md) anbinden;
  das VGL-BASIC-Textprotokoll kann nicht ohne Konvertierung mit dem internen
  BBCZ80-Programmformat gleichgesetzt werden.
- Befehle und deren tatsächliche Syntax dokumentieren und Build, Editor,
  BASIC, Sprite- und Speicherfunktionen testen. ESP-Übertragung und
  Verdrahtung sind bisher nicht auf echter Hardware bestätigt.

Die Original-Super-Memoria-Variante fordert zum Cartridge-Wechsel bei
eingeschaltetem Gerät auf. Das ist für dieses Projekt nicht vorgesehen:
ESP-Speicherung soll ohne Cartridge-Wechsel arbeiten.
