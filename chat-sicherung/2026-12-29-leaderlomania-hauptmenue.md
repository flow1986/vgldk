# Leaderlomania: Hauptmenü und Editorinseln

Sicherung des zugänglichen Verlaufs; ältere Teile stehen in den früheren
Dateien dieses Ordners. Antworten sind sinngemäß zusammengefasst. Die Antwort
auf die erste Frage ist nur noch dem Inhalt nach bekannt, nicht im Wortlaut.

## Verlauf

**Nutzer:** „hälst du es für realisisch, dass wir noch den kampagnenmodus und
den nezwerkmodus unter bekommen?
den editor modus könnten wir komprimieren, indem wir da absichtlich die editor
datei im internen editor bearbeiten? der braucht pro insel ja nur das 4x4 feld
und die anzahl an start leuten.
editor datei könnte dann in etwas so aussehen:
Insel 1:
WFGD
WWEF
WWWW
WWWW
50
(w)asser, (f)wald(forest),(e)bene usw“

**Assistent:** Frage zur Machbarkeit von Kampagne, Netzwerk und Textdatei-Editor
beantwortet.

**Nutzer:** „dann machen wir jetzt mit dem hauptmenu weiter.
das braucht die bekannten punkte zum auswählen:
kampagne, editor,schwirigkeit, netzwerk
wir bauen schon alle 4 Punkte ein, egal ob wir sie später alle verwirklichen
können.
wählt man kampagne, wird die interne editor datei gelesen, ob ein spielstand
drinn liegt, falls ja wird gefragt ob neu oder weiter
wählt man editor wird die interne editor datei gelesen, falls eine oder mehrere
inseln drinn liegen wird gefragt welche insel, dann gehts weiter zur personen
anzahl und auswahl wieviele ki gegner, dann zum spiel
schwierigkeit ist klar
netzwerk bleibt erstmal blank, oder mit der meldung nicht implementiert.

dann können wir punkt 1 und 2 jetzt bauen und testen, sollte ja beides
gleichzeitig möglich sein?“

**Nutzer:** „zum testen reicht es in dieser runde wenn man kampagne anwählt und
die speicherpobe macht, das er dann af das bisherige teslevel springt“

**Nutzer:** „für den editor haben wir noch vergessen das auch noch die
startepoche mit rein muss:
Insel 1:
ep1
WWWW
FFFF
WWWW
FFFF“

**Assistent:** Hauptmenü, Spielstandprobe und Editorinseln mit Startepoche
gebaut. Dabei einen Tabellenüberlauf bei hohen Startepochen gefunden und in
`play/tables.c` behoben.

## Stand für die Fortsetzung

* BIN: `examples/leaderlomania6000/out/leaderlomania-play-20261229-222129-828611Z.bin`
  (SHA-256 `0d6dbd7520c03ffe364a43221b199af2628682987fa105348253de521a2194ec`).
* Regeltest und 17 Cart-Tests im Modell bestanden; am Gerät noch nicht geprüft.
* Neu: `play/menu.c` (Bank 2), `play/island.c` (Bank 3), `play/crt0.s`.
* Dokument der Textverarbeitung: RAM-Bank 3, `WANG` ab `C000`, Zeiger auf
  Anfang/Ende bei `C004`/`C006`. Es wird nur gelesen. Ob es mit gesteckter Cart
  erhalten bleibt, muss am Gerät geprüft werden.
* Als Spielstand gilt vorläufig eine Zeile, die mit `SPIELSTAND` beginnt
  (Festlegung des Assistenten).
* Kampagne selbst, Speichern und Netzwerk fehlen noch.
* Freie Bytes: gemeinsam 173, Bänke 0–3: 86, 1939, 755, 1829; RAM 203.
