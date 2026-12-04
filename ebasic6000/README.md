# eBASIC6000

## Status: experimentelles Cartridge-Image

Hier entsteht eine Portierung von eBASIC auf den Genius LEADER 6000 SL.
Das Image [ebasic6000-onerom-32k.bin](out/ebasic6000-onerom-32k.bin) ist
ein **experimenteller Teststand**. Die vorherige Version wurde vom Nutzer auf
seinem 6000SL mit OneROM gestartet; die Änderungen an Editor, Entprellung und
Grafik, Tastenwiederholung, Umlaute, seitenweises `LIST`, kleinere Schrift
und die ergänzten Tastenkombinationen sind bislang nur im vereinfachten
Z80-Modell getestet.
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
Beim Bauen passt [prepare_main.py](prepare_main.py) eine generierte Kopie
des BBCZ80-Hauptmoduls an, unter anderem für die Ausgabe von Umlauten in
`REM`- und `DATA`-Zeilen.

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

Beim Start wird das Sprite-Beispiel automatisch in den flüchtigen RAM
geladen: `LIST` zeigt es an, `RUN` startet es. Mit `NEW` kann man ein eigenes
Programm eingeben; beim erneuten Einschalten erscheint wieder das Beispiel.
Änderungen an Programmen gehen ohne Speichermöglichkeit verloren.

Nummerierte Zeilen werden im flüchtigen RAM abgelegt, unnummerierte direkt
ausgeführt:

```basic
NEW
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
| `LIST /P` | Ganzes Programm seitenweise anzeigen |
| `NEW`, `OLD` | Programm löschen bzw. nach `NEW` wiederherstellen, sofern sein Inhalt noch erhalten ist |
| `DELETE a,b`, `RENUMBER [start[,schritt]]` | Zeilenbereich löschen bzw. Programm umnummerieren |
| `LET A=5` oder `A=5` | Variable zuweisen; `%` für Integer, `$` für Strings |
| `DIM A%(2)` | Array anlegen, hier `A%(0)` bis `A%(2)` |
| `PRINT A;" Text"`, `INPUT "Name",N$` | Ausgabe bzw. Eingabe; `;` verbindet Ausgaben |
| `CLS`, `PRINT TAB(x,y);"Text"` | Bildschirm löschen bzw. Text positionieren |
| `PLOT x,y`, `PLOT 69,x,y` | Pixel setzen |
| `PLOT 70,x,y`, `PLOT 71,x,y` | Pixel invertieren bzw. löschen |
| `MOVE x,y`, `DRAW x,y`, `LINE x1,y1,x2,y2` | Startpunkt setzen, Linie zeichnen bzw. zwei Punkte verbinden |
| `CLG` | Bildschirm löschen und Grafikposition zurücksetzen |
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

Die 4×6-Zeichenschrift wie in VGLDK BASIC bietet 60 Spalten (0–59)
und 16 Zeilen (0–15).
`TAB(x,y)` setzt, `POS` und `VPOS` lesen die Textposition.
Die einfachen Grafikbefehle verwenden Pixelkoordinaten mit Ursprung oben
links: x=0–239, y=0–99. Koordinaten außerhalb des Bildschirms und andere
`PLOT`-Codes melden einen Fehler; `BY`, Clipping und die komplexen
BBC-Grafikmodi sind noch nicht implementiert.

### Sprites

Für Sprites gibt es acht 8×8-Muster auf dem 240×100-Pixel-Bildschirm.
Die Erweiterungen sind Sternkommandos, nicht die gleichnamigen VGL-BASIC-
Statements:

- `*DEFSP n,zeile,bits`: Zeile 0–7 von Sprite 0–7 definieren; `bits` 0–255.
- `*DRASP n,x,y[,farbe]`: Sprite zeichnen, Farbe 1 (Standard) oder 0.
- `*MOVSP n,x,y`: Sprite an der alten Position löschen und neu zeichnen.

Sternkommandos akzeptieren Zahlen, auch negative Koordinaten und Hexzahlen
mit `&`. Für BASIC-Ausdrücke und Variablen kann `OSCLI` einen String bilden:

### Einfaches Sprite-Beispiel

Dieses bereits geladene Programm zeichnet ein 8×8-Quadrat. Pfeiltasten
gedrückt halten bewegt es kontinuierlich, auch diagonal; Loslassen hält es
an, ESC beendet. Es bleibt innerhalb des Bildschirms. Geschwindigkeit und
gleichzeitige Tastendrücke sind noch auf echter Hardware zu prüfen.

```basic
10 FOR I=0 TO 7:OSCLI "DEFSP 0,"+STR$(I)+",255":NEXT
20 X=40:Y=40:CLS
30 OSCLI "DRASP 0,"+STR$(X)+","+STR$(Y)
40 A=X:B=Y
50 IF INKEY(-136) AND X>0 THEN X=X-1
60 IF INKEY(-137) AND X<232 THEN X=X+1
70 IF INKEY(-138) AND Y<92 THEN Y=Y+1
80 IF INKEY(-139) AND Y>0 THEN Y=Y-1
90 IF X<>A OR Y<>B THEN OSCLI "MOVSP 0,"+STR$(X)+","+STR$(Y)
100 GOTO 40
```

Beim Verschieben
werden gesetzte Spritepixel an der alten Position gelöscht; überdeckte
Hintergrundpixel werden nicht wiederhergestellt. Die Routine schneidet
Sprites an den Bildschirmrändern ab.

### Tastatur und Editor

`INKEY(0)` fragt die nächste Taste ohne Warten ab und liefert `-1`, wenn
keine ansteht; `INKEY$(0)` liefert dann einen leeren String. Pfeil links,
rechts, unten und oben liefern 136, 137, 138 beziehungsweise 139. `GET`
und `GET$` warten auf eine Taste. Diese Abfragen liefern Tastendrücke,
keinen kontinuierlichen Zustand.

Für Spiele liefert `INKEY(-136)`, `INKEY(-137)`, `INKEY(-138)` bzw.
`INKEY(-139)` den aktuellen Zustand von Links, Rechts, Unten bzw. Oben:
1 solange gedrückt, sonst 0. Die Zustandsabfragen funktionieren unabhängig
voneinander und verbrauchen keine normalen Zeicheneingaben; andere negative
Werte sind nicht implementiert. Die Bewegungsgeschwindigkeit hängt momentan
von der Laufzeit des BASIC-Programms ab.

Andere `INKEY`-Wartezeiten sind noch nicht implementiert und melden einen
Fehler, statt falsche Zeitwerte vorzutäuschen. ESC bricht ein laufendes
Programm oder die Zeileneingabe ab. Im Editor markieren ein invertiertes
Zeichenfeld den Cursor; Links/Rechts bewegen ihn, Eingabe fügt ein,
Rücktaste löscht links und Shift+Einfg löscht am Cursor. Beim Halten der
jeweiligen Löschtaste wird nach einer kurzen Verzögerung weiter gelöscht;
Tempo und Entprellung sind noch nicht am echten Gerät kalibriert. Lange Zeilen
werden seitlich verschoben; ein Zeilenrückruf ist noch nicht vorhanden.
Die experimentelle Entprellung prüft beim Loslassen einer Taste mehrfach
nach; ihre Zeit muss gegebenenfalls am Gerät abgestimmt werden.
Schlüsselwörter werden außerhalb von Anführungszeichen in
Großbuchstaben umgewandelt; Zeichen innerhalb von Strings bleiben erhalten.
Sonderzeichen richten sich nach dem GL6000SL-Tastaturtreiber, beispielsweise
Shift+2 für `"`, Shift+0 für `=`, Shift+6 für `&` und Alt+F für `*`.
Shift+3 erzeugt `#`; die Taste rechts neben `0` erzeugt `ß`, mit Shift `?`
und mit Symbol `\`.
Die Feststelltaste schaltet die Großschreibung von Buchstaben und Umlauten
ein und aus; zusammen mit Shift werden sie wieder klein geschrieben.
Ziffern und Sonderzeichen bleiben unverändert. Beim Einschalten ist die
Feststellung aus; die Anzeigeleuchte wird nicht angesteuert. Außerhalb
von Strings wandelt der Editor Buchstaben weiterhin unabhängig davon für
den Interpreter in Großbuchstaben um.
Die als ä, ö und ü beschrifteten Tasten liefern die Umlaute; mit Shift
Ä, Ö und Ü. Diese Zeichen können unter anderem in Strings, `REM`- und
`DATA`-Zeilen verwendet und mit `LIST` angezeigt werden. Die Schrift und
Zeichenkodierung sind CP437. Der Alt-/Symbol-Tastenplan enthält auch
unbestätigte bzw. nicht unterstützte Spezialfunktionen; nicht alle
Beschriftungen sind schon implementiert oder auf Hardware verifiziert.

Für lange Programme `LIST /P` eingeben: Es werden bis zu 15 Bildschirmzeilen
angezeigt, anschließend setzt eine Taste fort; ESC bricht die Auflistung ab.
Auch lange, umbrochene Programmzeilen werden berücksichtigt. Normales
`LIST` bleibt unverändert; Bereiche wie `LIST 10,100` gibt es bisher nur ohne
`/P`.

### Nicht verfügbar

`SAVE`, `LOAD`, `CHAIN` und Dateioperationen sind nicht angebunden;
`OPENIN`, `OPENOUT` und `OPENUP` liefern 0. Ohne Speichern gehen eingegebene
Programme beim Ausschalten oder Absturz verloren. Die ESP-Speicherung ist
bewusst auf später verschoben.

`MODE`, `CIRCLE`, `ELLIPSE`, `RECTANGLE`,
`FILL`, `GCOL`, `ORIGIN`, `POINT`, `SOUND`, `ENVELOPE`, `WAIT`,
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
Der Nutzer bestätigte den Start der vorherigen Version mit seiner konkreten
OneROM-Cartridge; das ersetzt keinen vollständigen Banking- oder Hardwaretest.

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

Jeder Aufruf von `make -C ebasic6000 image` erzeugt eine zusätzliche
BIN mit UTC-Zeitstempel im Namen, z. B.
`out/ebasic6000-onerom-32k-20261203-234052-123456Z.bin` (Datum, Uhrzeit,
Mikrosekunden). Der vollständige Pfad wird am Buildende ausgegeben. Der Build
behält nur die drei neuesten zeitgestempelten BINs und löscht ältere. Diese
BINs können mit Git versioniert werden; beim Commit auch gelöschte ältere
Versionen erfassen. Eine Kopie ohne Zeitstempel bleibt für bestehende Tests
erhalten.
Der Zeitstempel bis auf die Sekunde ist außerdem in der BIN enthalten und
wird beim Start als `BUILD JJJJ-MM-TT HH:MM:SS UTC` angezeigt.

Der Build erzeugt das **32.768 Bytes** große Rohimage
`out/ebasic6000-onerom-32k.bin`: Seite 1 bei Offset `0000`, Seite 2 bei
`4000`, unbelegte Bytes `FF`. Es ist ein ROM-Inhalt, keine OneROM-Firmware
und keine UF2-Datei. Das Image mit dem vorhandenen OneROM-Werkzeug als
32-KiB-ROM-Inhalt laden; vorher den bisher funktionierenden ROM-Inhalt und
die OneROM-Einstellungen sichern. Das Image setzt voraus, dass die
vorhandene Cartridge die benötigte höhere Adressleitung tatsächlich bis zum
OneROM führt. Die vorherige Version startete auf dem Aufbau des Nutzers.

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

### Bankwechsel am Gerät prüfen

Nach dem Laden der BIN den angezeigten Buildzeitstempel prüfen. `LIST` muss
das Beispiel vollständig anzeigen; `RUN` muss das Quadrat zeichnen und die
Pfeiltasten müssen es bewegen. ESC soll zurück zum Prompt führen. Mehrfach
`LIST` und `RUN` ausführen und zwischendurch z. B. `PRINT 2+3` eingeben:
Diese Abläufe wechseln wiederholt zwischen Interpreter und Plattformseite.
Ein Hänger, falsche Anzeige oder andere Fehler bitte mit Zeitstempel und
genauem Schritt melden. Ein bestandener Test zeigt, dass diese Bankwechsel
auf dem konkreten Aufbau funktionieren, beweist aber nicht alle möglichen
Banking- und Timingfälle. Der Nutzer berichtete, dass wiederholte Wechsel
zwischen `LIST`, `RUN` und `PRINT "HELLO WORLD"` auf seinem Aufbau klappten;
das ist ein praktischer Teiltest, kein vollständiger Nachweis.

Weitere kurze Tests ohne Löschen des geladenen Beispiels:

1. In einem `PRINT`-String die Feststelltaste zweimal betätigen; jeweils
   Buchstaben und Umlaute eintippen. Beim Halten der Feststelltaste darf
   kein `C` erscheinen oder wiederholt umgeschaltet werden. Shift bei
   aktivierter Feststellung muss Buchstaben klein schreiben.
2. `#`, `ß`, `?` und `\` über Shift+3, ß, Shift+ß und Symbol+ß testen.
   Mehrere Buchstaben tippen, mit den Pfeiltasten im Editor bewegen und
   Rücktaste beziehungsweise Shift+Einfg gedrückt halten. Auf Doppelzeichen
   und unangenehme Wiederholgeschwindigkeit achten.
3. Das eingebaute Beispiel mit `RUN` starten; alle Richtungen halten und
   loslassen, bei Bedarf diagonal bewegen und mit ESC beenden. Mit einem
   Programm von mehr als 15 Bildschirmzeilen `LIST /P` testen: Eine Taste
   zeigt die nächste Seite, ESC bricht ab.
4. `FOR I=1 TO 50:PRINT I;:NEXT` direkt eingeben. Die Ausgabe muss bis `50`
   laufen; anschließend `LIST` prüfen. Danach `CLG` und
   `LINE 0,0,239,99` eingeben: Eine Diagonale soll sichtbar sein.
   `PLOT 240,0` muss `Bad graphics parameter` melden.

Vor einem OFF-Test beachten: Nicht gespeicherte eigene Programme gehen
verloren; das eingebaute Beispiel wird beim nächsten Start neu geladen.
Bei Fehlern bitte Buildzeit, Eingaben und beobachtetes Verhalten notieren.

## Noch umzusetzen und zu prüfen

- 6000SL-Start der vorherigen Version bestätigt; die neue Version und weitere
  Bankwechsel auf Hardware prüfen.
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
