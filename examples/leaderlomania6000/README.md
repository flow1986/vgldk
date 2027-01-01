# Leaderlomania 6000 – Testcart und Machbarkeitsprüfung

Die **spielbare Testcart** (Hauptmenü, Editorinseln aus der
Textverarbeitung, bis zu drei Computergegner, Bündnisse, Bankwechsel, Sprache)
steht unten. Der Nutzer meldete zur vorigen Cart mit 16 Rohstoffen und
verschobenem Bildpuffer, dass sie am GL6000SL rund läuft. Die anschließenden
Änderungen an Tempo, Kampftönen, Luftabwehr und Anzeigen sind noch am Gerät zu
prüfen.
Ein umfassender Playtest und die Balanceprüfung stehen noch aus.
Die Browser-Buildausgabe wurde für die neuen Gebäudegrafiken und Luftabwehrregeln
nicht aktualisiert und entspricht dort noch dem älteren Stand.

Die Spielregeln stehen in [REGELN.md](REGELN.md).
Für neue Spieler gibt es eine [Anleitung mit Schnellstart](ANLEITUNG.md),
auch [als PDF mit bebildertem Nachschlagewerk](ANLEITUNG.pdf).

Das PDF wird aus der Markdown-Anleitung und den lokalen Illustrationen
erzeugt. Dafür werden Python 3, die Pakete `Markdown` und `WeasyPrint` sowie
die Systemvoraussetzungen von WeasyPrint und die DejaVu-Schriftarten benötigt:

```sh
python examples/leaderlomania6000/screenshots/sprites/generate.py
python examples/leaderlomania6000/generate_manual.py
```

## Ordnerübersicht

* [web/](web/): Browserfassung und direkt ausführbare HTML-Datei.
* [play/](play/): Quellcode der aktuellen Spiel-Cart; [out/](out/) enthält
  die letzten drei Spiel-BINs und lokale Build-Ausgaben.
* [dev_process/](dev_process/): ältere Test-Carts und ihre Prototyp-Quellen.
  Ihre bisherigen `make`-Ziele und die Tests unter [tests/](tests/) bleiben nutzbar.
  Einige Links in älteren Chat-Sicherungen verweisen über symbolische Links im
  Ausgabeordner weiterhin auf die archivierten BINs.

## Änderungen nach dem Spieltest

Die folgenden Änderungen stehen im gemeinsamen Quelltext für Cart und
Browser. Die Cart vor den jüngsten Änderungen läuft laut Nutzer auf dem Gerät.

* **Rohstoffe und Balance:** Insgesamt 16 Rohstoffe: drei werden
  automatisch gesammelt (Holz, Stein, Knochen), drei im Tagebau und zehn in
  einer Mine gewonnen. Erz wird bereits ab Epoche 2 im Tagebau abgebaut. Die
  übrigen Rohstoffe und Rezepte stehen in den Spielregeln. Frühe Rezepte
  nutzen auch Knochen und Lehm. Die KI nutzt die geänderten Rohstoffe.
* **RAM und Anzeige:** Pro Gelände werden höchstens zehn Vorkommen
  gespeichert; Lagerbestände bleiben auch nach Erschöpfung erhalten. Bei
  mehr als acht sichtbaren Rohstoffen folgt die Liste der Auswahl auf eine
  zweite Seite. Der Bildpuffer liegt nun bei `D448–DFFF`, um den Bereich
  darunter zusammenhängend für Spieldaten nutzen zu können.
* **Gebäude:** Burg, Mine, Fabrik und Labor haben je Epoche eigene
  8×8-Grafiken. Das Aussehen richtet sich nach der Epoche des Feldes; die
  vergrößerten Grafiken in der Übersicht verwenden denselben Bildpuffer.
* **Forschung und Baupläne:** Zwischen den zwei möglichen Rezepten A und B
  vor Forschungsbeginn mit `H` wählen; bis zu drei Rohstoffkosten je Rezept
  sowie die Verfügbarkeit anzeigen und bei der Fertigung gemeinsam abbuchen.
  Fehlt ein Rohstoff, pausiert die Fertigung.
  Das gewählte Rezept nicht unbemerkt wechseln, wenn Rohstoffe ausgehen.
  Baupläne mit zweimal `P` vergessen und mit einem anderen Rezept neu
  erforschen können. Vorhandene Waffen und erreichte Epochen bleiben erhalten;
  einen laufenden Fertigungsauftrag für den Plan vorher beenden. Im
  Forschungs- und Bauplanmenü Epoche und Typ gut sichtbar zeigen: `A`
  Angriff, `V` Verteidigung, `R` Reparaturschild.
* **Gegner:** Die KI berücksichtigt die neuen Rohstoffe; ihre Reserven und
  Angriffsschwellen wurden angepasst. Die frühen Kampagneninseln müssen noch
  anhand weiterer Spielerfahrungen abgestimmt werden.
* **Stärken und Schilde:** `A`/`ANG` zeigt die Angriffsstärke, `V` die
  Verteidigerstärke und `R` den Reparaturwert eines Schildes. `L` bedeutet
  Luftabwehr: Gatling und Kampfpanzer sowie beide Flugzeuge treffen beide
  Flugzeugtypen. Verteidiger ab Epoche 6 treffen Doppeldecker, ab Epoche 7
  auch Düsenjäger. Nur ABWEHR stoppt Atomraketen. Bei der Atomrakete steht
  `---`, da sie keine normale Angriffsstärke hat.
* **Tempo und Kampftöne:** Die Spielgeschwindigkeit wurde reduziert, ohne die
  Cursorwiederholung zu verändern. Bei einem Angriff auf ungeschützte Gebäude
  erklingt „Klonk“, bei Truppenkämpfen „Ugh“ oder „Ah“. Die Änderung ist noch
  am Gerät zu prüfen.
* **Kampagnenspeicherung:** Wenn keine Editor-Datei erkannt wird, wird beim
  Speichern automatisch eine neue angelegt, auch wenn dabei vorhandene
  Editor-Daten überschrieben werden. Erkannte Dokumente und ihre Inseltexte
  weiterhin erhalten; echte Schreibfehler ausdrücklich melden.
* **Prüfung:** Gemeinsame Regeltests, Cart-/Z80- und Browser-Tests sowie
  Tastatur- und Touch-Bedienung prüfen. Hardwaremessungen und neue Cart-Tests
  ersetzen keine Überprüfung aller möglichen Speicher- und Spielsituationen.

## RAM-Messcart der bisherigen Spielversion

[RAM-Praxistestcart herunterladen (27C512, 64 KiB)](out/leaderlomania-ram-diag-20261231-154627-124582Z.bin)
– SHA-256 `7774dd0a4aee3ea76bea3d8988b031f8648a73f0447c72f66986237a7d8411cd`.
Diese ältere Mess-BIN enthält **nicht** die obigen Spieländerungen. Ihre
Anleitung und Werte unten gelten nur für diese BIN. Der spätere Neubau aus
dem aktuellen Quellstand verwendet den verschobenen Bildpuffer und testet
statt `DBB8–DFFF` den nach den Spieldaten verbliebenen freien Bereich bis
`D448`. Die vorherige
Messcart zeigte am Gerät nach einer Partie 117 Byte Stackspur sowie
`1096/1096` und `8192/8192`; die Muster waren auch beim Beginn der nächsten
Partie unverändert. Bei der verlinkten BASIC-Praxistestcart traten nach
720 Zugriffen ein Zugriffsfehler und `8174/8192` passende Bytes auf. Bank 2
wird deshalb nicht für die neuen Spieldaten verwendet.

**Achtung: Gerätedaten und OneROM-Inhalt vorher sichern!** Beide Tests sind
destruktiv und getrennt zu bestätigen. Der erste überschreibt `DBB8–DFFF` in
der aktiven RAM-Bank; der zweite überschreibt `C000–DFFF` in der BASIC-Bank 2.
Dabei gehen BASIC-Programme verloren; auch andere Gerätedaten einschließlich
Editor-Dokumenten können beschädigt werden, etwa durch Bankspiegelungen,
Firmwarezugriffe oder Unterbrechungen. Eine Rücksicherung gibt es nicht.
Schon der Cart-Start verändert RAM und Bildschirm. Ist Bank 2 beim Start
aktiv, kann bereits das normale Spiel BASIC-Daten überschreiben; der
zusätzliche Bank-2-Test wird in diesem Fall nicht ausgeführt.

Vor jedem Test alle wichtigen Daten extern sichern. OneROM als **27C512**
programmieren; Cart nur bei ausgeschaltetem Gerät einsetzen oder entfernen.
Bei Hängenbleiben, unerwartetem Verhalten oder Warnung ausschalten.

**Praxistest:**

1. Cart starten. Der erste Warnbildschirm fragt nach dem Test von
   `DBB8–DFFF`: `ENTER` testet, `ESC` überspringt ihn.
2. Der zweite Bildschirm fragt nach dem **BASIC-Bank-Test**: `ENTER`
   überschreibt und testet die 8.192 Byte in Bank 2; `ESC` überspringt nur
   diesen Test. Während der Prüfung steht `BASIC-BANK WIRD GETESTET...` auf
   dem Bildschirm. Nicht unterbrechen. `OFF` schaltet an den Eingabebildschirmen
   aus.
3. Der Messbildschirm erscheint nach den gewählten Tests. **Bitte ein Foto
   machen**:
   * `DATEN FREI` ist die laut Linker ungenutzte Reserve unter `D000`,
     einschließlich der Diagnose bei diesem Build: **183 Byte**, nicht
     zusätzlich zur Stackreserve.
   * `STACKSPUR` zeigt die bisher beobachtete Schreibspur innerhalb der
     reservierten 768 Byte; nahe der unteren Grenze erscheint eine Warnung.
   * `DBB8-DFFF` zeigt die Anzahl der noch zum geschriebenen Testmuster
     passenden Bytes von **1096**. Ohne Test steht `NICHT GETESTET`.
   * `BASIC` zeigt passende Bytes von **8192**. `NICHT GETESTET` bedeutet
     übersprungen; `AKTIV/UNBEK` bedeutet, dass Bank 2 aktiv oder die
     Bankauswahl unbekannt ist. `ABBRUCH` bedeutet Schreibfehler oder eine
     erkannte Überschneidung: **OFF drücken**, nicht weiterspielen.
   * `ZUGRIFFE` zählt erfolgreich gelesene, veränderte und zurückgelesene
     Bytes während der Partie. Bei `65535` bleibt die Anzeige stehen, der
     Test läuft aber weiter. Beim ersten Messbildschirm steht sie auf `00000`.
4. Bei unveränderten Werten `ENTER` drücken und eine Partie starten. Bauen,
   forschen, kämpfen und Sprache ausprobieren; möglichst auch eine Partie
   abschließen, den Spielstand speichern/laden und eine weitere beginnen.
   Dabei möglichst lange spielen, mindestens bis `ZUGRIFFE` über `08192`
   liegt. Test und Zähler laufen nur in der Spielhauptschleife, nicht während
   Startmenüs, Dialogen oder der Messanzeige.
5. Im Spiel öffnet `Q` den Messbildschirm erneut, `ENTER` kehrt zurück.
   Eine laufende Sprachausgabe wird dafür gestoppt. Fotos zu Beginn, während
   und nach der Partie festhalten; insbesondere auf `STACKSPUR`, beide
   Gleich-Zahlen und `ZUGRIFFE` achten. Bei `ZUGRIFFSFEHLER! BITTE OFF`,
   einer anderen Warnung oder Fehlverhalten **OFF drücken**. Ein erkannter
   Bankzugriffsfehler öffnet den Messbildschirm automatisch; weiterspielen ist
   dann gesperrt.

**Auswertung:** `1096/1096` bzw. `8192/8192` bedeutet nur, dass beim
jeweiligen Auslesen alle Bytes dem erwarteten Testmuster entsprechen. Während
der Partie liest der Test alle 16 Hauptschleifendurchläufe ein Byte aus Bank 2,
erhöht es und liest es erneut; nach 8.192 Bytes beginnt er wieder vorne. Der
Zähler misst erfolgreiche Schreib-/Lesezyklen, nicht die Anzahl einzelner
Bankwechsel. Es handelt sich weiterhin um Testdaten, nicht um ausgelagerte
Spielvariablen; der zusätzliche Aufwand kann den Spielablauf beeinflussen.
Die Werte sind keine Garantie für unabhängigen, dauerhaft freien RAM oder eine
gefahrlos nutzbare Größe. Der
BASIC-Test vergleicht vor jedem Schreibzugriff die gleiche Adresse in der
aktiven Bank und in Bank 3; erkennt er eine Änderung oder einen Schreibfehler,
wird beim **initialen Test** der letzte Testschritt zurückzunehmen versucht
und abgebrochen. Frühere Testbytes bleiben überschrieben. Der laufende
Praxistest prüft die Testbytes, aber nicht bei jedem Zugriff erneut die
anderen Bänke. Anders adressierte Teilspiegelungen und
Firmware-/NMI-Zugriffe können trotzdem unbemerkt Schaden anrichten; auch
Änderungen zwischen Abfragen können übersehen werden. Ein abweichendes
Ergebnis zeigt einen Konflikt, nicht seine Ursache. Die Stackspur ist nur ein
beobachteter Mindestwert, kein garantierter Höchstverbrauch. Während der
Prüfung und Anzeige steht die Spielsimulation still. Die Ergebnisse gelten nur
für die tatsächlich durchlaufenen Situationen.

**Welche Bank ist die vierte?** Die Auswahlwerte sind 0 bis 3. Bank 3 wird
für Editor und Spielstände verwendet, Bank 2 hier als zusätzlicher
Arbeitsspeicher erprobt. Die laufende Cart nutzt beim Start Bank 0 oder 1 als
aktive Arbeitsbank; welche davon aktiv ist, hängt vom Ausgangszustand ab.
Die jeweils andere ist damit nicht automatisch frei. Bei einem
[früheren Gerätetest](../ram_test_gl6000sl/README.md) veränderte sich Bank 0
beim normalen Gerätemenü deutlich. Das spricht gegen eine pauschale Annahme,
dass sie frei ist; Funktion, Unabhängigkeit und nutzbare Kapazität aller vier
Auswahlen sind nicht vollständig auf echter Hardware geklärt.

Nachbauen und im Z80-Modell prüfen:

```sh
make -j8 -C examples/leaderlomania6000 ram-diag-cart PYTHON=/pfad/zur/venv/bin/python
```

Benötigt werden SDCC, SDAS und Python mit `z80==1.2.0`; der Build behält die
drei neuesten RAM-Mess-BINs separat von den Spiel-BINs.

## Browser-Version

Die [einzelne HTML-Datei](web/leaderlomania.html) herunterladen (auf GitHub
über „Download raw file“) und im Browser öffnen. Sie enthält das Spiel und
die Sprache; ein Server und eine Internetverbindung sind zum Spielen nicht
nötig. Getestet wurde sie mit Chromium. Alternativ kann aus dem
Repository-Hauptverzeichnis ein lokaler Server gestartet und
`http://localhost:8000/web/` geöffnet werden:

```sh
python3 -m http.server 8000 --directory examples/leaderlomania6000
```

Die Browserfassung verwendet dieselben Spielregeln, Computergegner und
Zeichenfunktionen wie die Cart, aber keinen MAME- oder Z80-Emulator. Die
240×100-Anzeige und die Tastatursteuerung entsprechen weitgehend dem Gerät;
das Zeitverhalten ist angenähert. Eine Taste aktiviert die Sprache. Die
Sprachproben wurden mit dem LPC-Decoder aus den komprimierten Cart-Daten in
WAV umgewandelt; ihr Klang muss nicht exakt dem Sprachchip entsprechen.

Die [Bedienung](#bedienung) gilt auch hier. `O` entspricht `OFF` und lädt das
Spiel neu; eine laufende Partie geht verloren. Für eigene Inseln mit `Tab` zum
Bereich „Textdokument“ wechseln, ihn mit `Enter` öffnen und mit `Tab` ins
Textfeld wechseln. Dort Inseln wie [unten beschrieben](#inseln-für-den-editor-schreiben)
eingeben. `Strg+Enter` übernimmt den Text nach Bestätigung und startet neu.
Den Kampagnenblock im Text nicht löschen, wenn der Spielstand erhalten bleiben
soll.

Auf Handys und anderen Geräten mit Touchscreen werden die Auswahlmenüs durch
Antippen bedient. Im Spiel tippt man direkt auf ein Menüfeld, einen Button oder
ein Kartenfeld; bei der Startfeldwahl tippt man das gewünschte Land an. Auf dem
Rohstoffbildschirm hat jede belegbare Zeile eigene **−**/**+**-Flächen. `(ESC)`
in der unteren Statuszeile öffnet die Übersicht, `(O)` startet nach Bestätigung
neu. Die Anzeigen `(C)`/`(G)` oben ändern Cursor-/Spieltempo; `(N)` neben `DU`
schaltet Truppennamen um. Tastatursteuerung bleibt verfügbar.

Editorinseln und Kampagnenstand liegen im lokalen Browserspeicher, nicht auf
dem GL6000SL. Einzeldatei und Serverversion können getrennte Speicher verwenden;
auch andere Browser und Profile haben eigene Speicher. Löschen der Browserdaten
kann die Spielstände entfernen. Speicher- und Sprachfehler werden angezeigt.

Für Änderungen am Spiel `make web-build` mit Emscripten (`emcc`) und Python 3
ausführen; dies erstellt JavaScript/Wasm und die einzelne HTML-Datei neu.
`make web-check` benötigt zusätzlich Python Playwright mit installiertem
Chromium. Die bereits mitgelieferten WAVs sind nur bei Änderungen an den
LPC-Proben neu zu erzeugen:

```sh
python3 web/generate_audio.py --wizard /pfad/zu/python_wizard
make web-build
```

Diese Befehle im Verzeichnis `examples/leaderlomania6000` ausführen. Für die
Neuerzeugung muss der externe Python-Wizard-Checkout `lpcplayer` enthalten.

## Spiel-Testcart

[Spiel-Testcart herunterladen (27C512, 64 KiB)](out/leaderlomania-play-20270101-084445-063763Z.bin)
– SHA-256 `cf7972f4a83fc94688279a023347fbb730c758853f1afaa85eaf76a780abf032`.
An der vorherigen Version am Gerät bestätigt: Editorinseln, Startfeldwahl,
Speichern hinter dem Text (auch nach Aus- und Einschalten), Kampagne und
Speicheraufbau über das Fenster `4000`. Zur vorigen Cart mit 16 Rohstoffen
meldete der Nutzer am 1. Januar 2027, dass das Spiel rund läuft und der Umbau
funktioniert. Die neue Cart sowie ein umfassender Playtest und die
[Balanceprüfung](#balance) stehen noch am Gerät aus.
Die Kampagne speichert nach jeder gewonnenen Insel in
das Dokument der Textverarbeitung – vorher eine Kopie der Inseltexte notieren.
Vor dem Einsatz Gerätedaten und OneROM-Inhalt
sichern; OneROM im **27C512-Modus**, Cart nur bei ausgeschaltetem Gerät stecken
oder ziehen.
Zu den Sprachausgabe-Risiken siehe den Hinweis beim Sprachtest weiter unten.

### Hauptmenü

`W`/`S` wählt, `ENTER` oder Leertaste bestätigt, `ESC` geht zurück.

* **Kampagne:** 24 Inseln in acht Epochen, siehe [Kampagne](#kampagne).
* **Editor:** spielt eine Insel aus dem Dokument (siehe unten): Insel wählen,
  dann Startleute (`A`/`D`, Zehnerschritte, 1–999) und KI-Gegner (1–3, höchstens
  Landfelder − 1) einstellen, dann die Startfelder wählen.
* **Schwierigkeit:** leicht (Vorgabe), mittel, schwer; gilt für Kampagne und
  Editor (siehe [Schwierigkeitsgrad](REGELN.md#schwierigkeitsgrad)).
* **Netzwerk:** noch nicht implementiert.

Um das Menü stehen die vier Gebäude, unten der Dank an die Beteiligten und
„Made by flow86 and GitHub Copilot“. Unter dem Titel steht die Version: der
Zeitstempel aus dem Namen der BIN-Datei.

### Kampagne

* Liegt ein Spielstand im Dokument, fragt die Cart „WEITER“ oder „NEU“. „NEU“
  überschreibt den alten Stand erst beim ersten Sieg.
* Jede Epoche hat drei Inseln mit 1, 2 und 3 Gegnern; die Reihenfolge ist
  frei (`A`/`D`). Gewonnene Inseln werden nicht mehr angeboten.
* Du hast einen Vorrat an Leuten: 100 zu Beginn, je neuer Epoche 100 dazu.
  Mit `W`/`S` (Einzelschritte) wählst du, wie viele auf die Insel gehen;
  für jede weitere offene Insel der Epoche bleiben mindestens 10 im Vorrat.
  Vorgabe ist ein gleicher Anteil.
* Jede Gegnerpartei startet mit 20 + Epochennummer Leuten, plus der Hälfte
  dessen, was du über diese Grundzahl hinaus einsetzt. Bei zwei und drei
  Gegnern wachsen sie langsamer (siehe
  [Spielmodi](REGELN.md#9-spielmodi-und-speicherung)).
* Danach Startfelder wählen wie im Editor.
* Nur ein Sieg kostet die eingesetzten Leute und wird gespeichert
  („(ENTER) WEITER“ drücken, dann erscheint „GESPEICHERT“). Überlebende einer
  Insel kommen nicht in den Vorrat zurück. Nach einer Niederlage wird die Insel
  mit unverändertem Vorrat wiederholt.
* Ohne erkanntes Dokument wird beim ersten Speichern eines angelegt.
  Dabei können vorhandene Editor-Daten überschrieben werden.
* Die Schwierigkeit wird nicht gespeichert.

Der Spielstand steht hinter dem vorhandenen Text und wird dort an seiner Stelle
überschrieben. Beispiel: Epoche 2, erste Insel gewonnen, 150 Leute im Vorrat:

```
KAMPAGNE
EPOCHE 2
INSELN 100
LEUTE 150
ENDE
```

Die Werte dürfen geändert werden, die Zeilen und ihre Länge nicht (sonst wird
nichts gespeichert). Ein alter `SPIELSTAND`-Block aus dem Speichertest wird
nicht mehr gebraucht und kann im Textprogramm gelöscht werden.

Am Gerät prüfen: eine Insel gewinnen, „GESPEICHERT“ abwarten, aus- und
einschalten, Kampagne → „WEITER“: stimmen Epoche, Insel und Vorrat, und sind
die Editorinseln unverändert?

### Balance

Die folgende Messung stammt **aus der älteren Spielversion vor dem
Rohstoffumbau** und beschreibt die neue Balance nicht. `make play-balance`
lässt auf dem PC einen Computer anstelle des Spielers alle 24 Inseln spielen
(100 Partien je Insel, 33 eigene Leute). Gewonnene Partien, Mittel über die
acht Epochen:

| Spieler / Gegner | 1 Gegner | 2 Gegner | 3 Gegner |
|---|---:|---:|---:|
| mittel / leicht | 77 % | 87 % | 95 % |
| mittel / mittel | 53 % | 42 % | 42 % |
| mittel / schwer | 36 % | 36 % | 22 % |

Vor der Änderung waren es bei mittel / mittel 49, 23 und 15 %. Einzelne Inseln
weichen stark ab, vor allem in Epoche 7 und 8 gegen schwer (teils unter 5 %).
Der Ersatzspieler nutzt keine Bündnisse und keine Taktik; ein Mensch sollte
besser abschneiden. Das ersetzt keinen Spieltest.

### Inseln für den Editor schreiben

Im internen Textprogramm des Geräts, dann ausschalten und die Cart stecken:

```
Insel 1:
EP1
WFGD
WWEF
WEEW
WWFW
50
```

* `INSEL …` beginnt eine Insel; beliebig viele Inseln hintereinander.
* `EP1` bis `EP8` (oder `EPOCHE 3`) ist die Startepoche; ohne Zeile gilt 1.
* Vier Zeilen zu vier Buchstaben: `W` Wasser, `F` Wald, `E` Ebene, `G` Berg,
  `D` Wüste, `S` Sumpf. Mindestens zwei Landfelder.
* Die Zahl danach sind die Startleute je Partei (1–999); ohne Zahl 100.
* Groß/Klein und Leerzeichen sind egal; anderer Text wird übergangen.
  Fehlerhafte Inseln werden gezählt und nicht angeboten.

**Startfelder:** Die Reihenfolge der Parteien wird ausgelost und rechts
angezeigt. Wer vor dir dran ist, hat schon gesetzt; du wählst mit `WASD` oder
den Pfeilen ein freies Landfeld und setzt mit `ENTER`. Danach setzen die
übrigen Gegner, ein weiteres `ENTER` startet. `ESC` geht zurück (beim nächsten
Mal wird neu gelost). Die Gegner halten Abstand und bevorzugen Wald, ab
Epoche 5 geeignete Gelände.
Die Inselwahl im Editor liest das Dokument nur.

Ungetestet bzw. zu beachten:

* Die Rohstoffe hängen vom Gelände ab; manche Inseln bieten nicht alles.
* Land hinter Wasser erreichen nur Flugzeuge und Raketen; dort kann eine
  Partie unentscheidbar werden.
* Höhere Startepochen sind nicht ausbalanciert, die Truppensymbole bleiben
  gleich, und ab Epoche 5 brauchen Waffen eine Fabrik.

### Spielstart und Ziel

* Gewonnen ist, wenn kein Gegner mehr eine Burg oder Truppen hat.
  Nach dem Ende führt `ENTER` ins Hauptmenü, in der Kampagne zur Inselwahl.
  Aus einer laufenden Partie gibt es noch keinen Weg ins Menü (nur `OFF`).

### Bündnisse

`X` (oder „(X)BUND“ im Menü) zeigt die Gegner. Mit `W`/`S` einen wählen,
`D` fragt an, `A` löst das eigene Bündnis. Die Antwort ist „Akzeptiert“ oder
„Nein“. Danach ist diese Partei 40 Spielschritte gesperrt („WARTEN: 23“ zeigt
den Rest); die anderen kann man sofort fragen. Fragt ein Gegner dich, steht unten „BUND? (J)A (N)EIN“ mit seinem
Symbol; `J`/`N` drücken oder anklicken. Die Zahl hinter „(X)BUND“ zählt alle
Bündnisse auf der Insel (0 bis 2), auch die der Gegner untereinander; im
Bildschirm steht hinter „MIT“, wer mit wem verbündet ist. Regeln:
[Bündnisse](REGELN.md#bündnisse).

### Bedienung

| Taste | Wirkung |
|---|---|
| Pfeile, `ENTER` / Leertaste | Cursor bewegen, anklicken (Karte, Menü, Schaltflächen) |
| `B` `F` `R` `T` `Z` `V` `E` `M` `L` | Bau, Forschung, Rohstoffe, Truppen, Ziehen, Verteidigung, Reparieren, Fabrik, Baupläne |
| `ESC` | zurück zur Übersicht |
| `A` / `D` | vorheriger / nächster Eintrag (Rohstoffe: weniger / mehr Leute; Bündnisse: lösen / anfragen) |
| `W` / `S` | mehr / weniger Leute, Truppen setzen / zurück (Rohstoffe, Bündnisse: Zeile wählen); mit Shift 10-fach |
| `P` | Plan bzw. Auftrag ein/aus; im Bauplanmenü zweimal zum Vergessen |
| `+` / `-` | Stückzahl in der Fabrik |
| `H` | Verteidigerplatz bzw. Forschungsrezept A/B wählen |
| `U` | alle Truppen des Feldes in die Burg |
| `N` | Übersicht: Truppennamen statt Zahlen; bei Anfrage: Nein |
| `X` | Bündnisse |
| `J` | bei Anfrage: Ja |
| `G` | Spieltempo 0 (Pause) bis 3 |
| `C` | Cursortempo 1 bis 3 |
| `OFF` | ausschalten |

„(W) MEHR“ im Bau- oder Forschungsmenü legt ohne Plan automatisch den
angezeigten Eintrag als Plan fest.

Ziehen: `Z`, Ziel auf der Karte mit `ENTER` markieren, auf demselben Feld noch
einmal `ENTER`. Die Truppen ziehen, das Ziel wird zum aktiven Feld und das
Ziehen-Menü bleibt offen – so lassen sie sich mit je zweimal `ENTER` Feld für
Feld weiterführen. `ESC` beendet. Eine Rakete startet, ohne dass das aktive
Feld wechselt.

### Ablauf zum Ausprobieren

1. `R`: Holz, Stein und Knochen werden, soweit vorhanden, automatisch gesammelt.
2. `R`: Leute auf verfügbare Rohstoffe im Tagebau setzen; `B`: später eine
   Mine für weitere Rohstoffe bauen.
3. `F`: Waffen und Verteidigungen erforschen, Rezept mit `H` wählen;
   `B`: Fabrik (später Labor); `M`: fertigen.
4. `T`: Truppen aufstellen, `Z`: angreifen oder freie Felder besiedeln.

Die Menüs zeigen nur, was gerade geht: Rohstoffe, die man abbauen kann oder im
Lager hat, erforschbare bzw. erforschte Einträge, baubare Gebäude, vorhandene
Verteidiger und reparierbare Gebäude.

Die Gegner verteidigen, forschen, fertigen, besiedeln Nachbarfelder und
kämpfen auch gegeneinander. Dich greifen sie erst ab Schritt 1200 an. Tempo 2
entspricht ungefähr dem bisherigen Tempo 1, Tempo 3 dem bisherigen Tempo 2;
Tempo 1 ist langsamer. Die tatsächliche Geschwindigkeit muss am Gerät
geprüft werden und hängt vom Spielgeschehen ab. Eine gestartete
Atomrakete setzt das Tempo auf 1, ist in der Statuszeile mit Ziel und Restzeit
(40 Schritte) zu sehen und blinkt auf der Karte.

Sprachansagen: Entwurf fertig, Gebäude fertig, unter Beschuss, Sektor
erobert/verloren, zu wenig Rohstoffe, Rohstoff erschöpft (unten steht z. B.
„EISN LEER 2-3“; nur Felder mit eigener Burg), Bündnisanfrage, Bündnis
gebrochen (ein Verbündeter geht), Nein/Akzeptiert, Atomrakete, Turm kritisch,
neue Technologiestufe, gewonnen, Niederlage. Ist auf dem angezeigten Feld ein
Kampf oder ein Angriff auf ein ungeschütztes Gebäude, kommen gelegentlich
passende Kampflaute. Im Sprachbereich (4 KiB in Seite 0)
sind noch 455 Bytes frei.

### Bewusste Vereinfachungen dieser Testcart

* Zusätzliche Truppenart **MANN** (unbewaffnet, Stärke 1), um Leute zu
  bewegen und Burgen zu bauen.
* Die Atomrakete ist eine Truppenart. Steht sie auf dem Feld, schickt
  „Ziehen“ nur die Rakete; nur ein ABWEHR-Verteidiger hält sie auf.
* Flugzeuge treffen Bodentruppen und Gebäude. Gatling und Kampfpanzer treffen
  beide Flugzeugtypen; Verteidiger ab Epoche 6 Doppeldecker, ab Epoche 7 auch
  Jets. Gegen Atomraketen hilft nur ABWEHR.
* Die neue Kampagnenbalance ist noch nicht ausreichend durch Simulationen
  oder Spieltests geprüft; die [älteren Ergebnisse](#balance) gelten nicht
  für den Umbau.
* Netzwerk folgt später; der Editor ist die oben beschriebene Textdatei. Alle
  Spieleraktionen laufen über dieselbe Befehlsfunktion wie die der KI, als
  Grundlage für das Netzwerk.

### Aufbau und Prüfung

Der Code steht in [play/](play/). Seite 0 enthält Start, gemeinsamen Code
(Zeichnen, Tastatur, Sprache, Tabellen) und die Sprachproben; der Start
blendet sie fest in das Fenster `4000–7FFF` ein (wie in der
[Fenster-Testcart](#testcart-cart-fenster-bei-0x4000)). Bei `8000` wechseln die
Seiten: Bank 1 Eingabe und Bildschirmaufbau, Bank 2 Regeln und Menü, Bank 3 KI,
Kampf, Bündnisse und Textleser. SDCC schaltet bei `__banked`-Aufrufen über Port
`52` um. Das Bild entsteht im 3.000 Byte großen Puffer bei `D448–DFFF`
oberhalb der Programmdaten in der aktiven RAM-Bank. Der aktuelle Linkerstand
belegt ab `C000` 4.321 Byte einschließlich 768 Byte Stackreserve; bis `D448`
bleiben 871 Byte frei. Das ist keine Garantie für den tatsächlichen
Stackhöchstverbrauch. Der Compiler optimiert dafür mit
`--max-allocs-per-node 50000` (spart rund 2,7 KiB, dauert einige Minuten;
`make -j8` beschleunigt). Ein eigener Start ([play/crt0.s](play/crt0.s))
verhindert, dass die RAM-Bank der Textverarbeitung (Bank 3) als Arbeitsspeicher
dient.

```sh
make -j8 -C examples/leaderlomania6000 play-cart PYTHON=/pfad/zur/venv/bin/python
```

Der Aufruf führt einen Regeltest auf dem PC (inklusive Balancing-Simulation:
ein mittlerer Computer anstelle des Spielers gewinnt 69 von 100 Partien gegen
drei leichte, 8 von 100 gegen drei schwere Gegner; das ersetzt keinen Test
durch Menschen) und
Tests im Z80-Modell (Bankwechsel, alle Menüs, Spiellauf, Sprache) aus, baut
das Image und behält die drei neuesten. Das Modell prüft weder echtes Timing
noch den Sprachchip.

## Testcart: Cart-Fenster bei 0x4000

[Test-Cart herunterladen (27C512, 64 KiB)](dev_process/binaries/leaderlomania-window-20261229-232541-007108Z.bin)
– SHA-256 `8ec619ca941125a5a23ac60e378740e216b753c9643f4602ecf03bc672c9f9cc`.
**Am Gerät bestätigt:** 33 Durchläufe ohne Fehler, Seiten 0–3 „OK“, Sprache
in Ordnung.

Bis zu diesem Test hielt das Spiel den gemeinsamen Code (rund 6 KiB) in jeder
der vier 16-KiB-Seiten vor. Diese Cart prüft, ob eine einzige Kopie reicht: Ein
kurzer Starter bei `0x8000` schaltet mit Port `55` (Bit 1) und Port `51` Seite 0
zusätzlich in das Fenster `0x4000`. Von dort läuft das Programm und schaltet bei
`0x8000` die Seiten um. Die Spiel-Testcart ist jetzt so aufgebaut.
Quellen: [window/](dev_process/sources/window/).

Bedienung und erwartetes Ergebnis:

1. Gerätedaten sichern, ausschalten, Cart stecken, einschalten.
2. „PROGRAMM LAEUFT BEI 5…“ erscheint; alle vier Seiten werden „OK“,
   „DURCHLAEUFE“ zählt hoch, „FEHLER“ bleibt 0.
3. `ENTER` mehrmals: je eine Sprachansage, danach weiter ohne Fehler und
   Absturz. Andere Tasten werden angezeigt.
4. `OFF`, Cart ziehen: Das Gerät muss wieder normal starten.

Erscheint „0X4000 ZEIGT NICHT DIE CART.“, bitte die sechs Zahlen notieren.
Bei Absturz oder wirrem Bild ausschalten und melden, wann er auftrat.

```sh
make -C examples/leaderlomania6000 window-cart PYTHON=/pfad/zur/venv/bin/python
```

## Sprach- und Banktest: separate Testcart

[Sprachtest herunterladen (27C512, 64 KiB)](dev_process/binaries/leaderlomania-speech-20261229-114117-751793Z.bin)
– SHA-256 `b80da0b6755221f3960007d287d7ac02a7b9f224f4d0c88ef3eb026f262ee60e`.
Dies ist **nicht** die UI-Cart und keine Gamecart. Sie dient zuerst dem
Gerätetest der Sprache und der Bankwechsel; die Integration in die UI und
das automatische Auslösen bei Spielereignissen stehen noch aus.

Mit **links/rechts** eine der 14 Proben wählen, mit **Enter** abspielen,
mit **Esc** stoppen; **OFF** schaltet aus. Alle drei Zusatzbanken testen,
insbesondere Probe 1 (Bank 21), 6 (22) und 11 (23). Ein Bank-/Datenfehler,
ein belegter Sprachkanal oder fehlende Bereitschaft werden angezeigt. Jede
Probe ist einzeln manuell auslösbar; Kampfgeräusche werden nicht automatisch
erzeugt. Die gesprochenen „Ugh“, „Ah“ und „Klonk“ sind synthetische
Lautversuche, keine echten Kampf- oder Metallaufnahmen.

Die vollständigen kurzen Sätze stammen aus dem veröffentlichten Thorsten-CC0-
Piper-Modell, nicht von neu beauftragten Aufnahmen. Sie wurden 10 % länger
als das Standardtempo synthetisiert und mit Python Wizard in TMS5220-LPC
umgewandelt. Ihre 14 LPC-Ströme benötigen zusammen **2.542 Bytes**, der
längste 347 Bytes; hinzu kommen je 7 Bytes Prüfdaten, feste 512-Byte-Slots,
Programmcode und ein 512-Byte-RAM-Puffer. Das passt in diese Testcart;
ob das spätere vollständige Spiel mit allen Funktionen in 64 KiB passt, ist
noch nicht nachgewiesen. Die Verständlichkeit auf dem Gerät ist offen. Der
Encoder meldete bei allen Proben die bekannte Laufzeitwarnung
`invalid value encountered in scalar divide`.

Die von eBASIC und der 27C512-Testcart genutzte Port-`52`-Technik wird hier
als kleine RAM-Leseroutine verwendet: Bank `21`–`23` einblenden, einen Slot
in RAM kopieren, Bank `20` wiederherstellen und erst dann abspielen.
Während einer laufenden oder belegten Sprachausgabe erfolgt kein Bankwechsel.
Signatur, Länge und XOR-Prüfbyte erkennen einfache Datenfehler; sie sind
kein vollständiger Integritätsnachweis. Ein bestandener Test zeigt diese
Lese- und Rückkehrwege, **keinen allgemeinen Bankwechsel von Spielcode**.
NMI-Timing, RAM-Unabhängigkeit und der tatsächliche Sprachchip sind im Modell
nicht nachgewiesen.

**Hardwarehinweis:** Frühere Versuche zeigten teilweise Knacken und mögliche
Obertöne; elektrische Sicherheit ist auch für diese neue Kombination nicht
nachgewiesen. Nur bei ausgeschaltetem Gerät die vollständige BIN im OneROM-
27C512-Modus laden bzw. die Cartridge wechseln. Bei Knacken, Flackern,
Spannungseinbruch oder Hängen sofort ausschalten und den Test nicht
wiederholen.

Build und Modelltests mit SDCC, SDAS und Python mit `z80==1.2.0`:

```sh
make -C examples/leaderlomania6000 speech-cart PYTHON=/pfad/zur/venv/bin/python
```

Zur Neusynthese werden zusätzlich `piper-tts==1.3.0`, NumPy, SciPy, FFmpeg,
das [Thorsten-CC0-Modell](https://huggingface.co/Thorsten-Voice/Piper-Thorsten-CC0)
Revision `f452178c9105bdcbd662c219756dc3a177b4f6d5` samt ONNX-Konfiguration
und Python Wizard Revision `add73ebf3c8fed306225dffd2e0229aee1a38e8f`
benötigt. Danach die Cart neu bauen:

```sh
cd examples/leaderlomania6000
/pfad/zur/venv/bin/python -c 'import runpy; runpy.run_path("generate_speech.py", run_name="__main__")' \
  --wizard /pfad/zu/python_wizard/python_wizard --model /pfad/zum/modell.onnx
```

## Neue UI-Testcart: Menüs und Waffenrückgabe

[UI-Testcart herunterladen](dev_process/binaries/leaderlomania-ui-20261229-032052-660299Z.bin)
– 65.536 Bytes, SHA-256
`acae66584d9916d29b9c7d12157db22791d605f6d6616f9d47f1cd580c791d6d`.

**Vorher sichern:** Gerätedaten und vorhandenen OneROM-Inhalt sichern; der
Cartridge-Start verändert RAM und Bildschirm. OneROM als **27C512**
programmieren; Cart nur bei ausgeschaltetem Gerät einsetzen oder entfernen.
Bei Hängenbleiben oder unerwartetem Verhalten ausschalten.

### Bedienung

* Pfeiltasten bewegen den blinkenden Pfeilcursor; `ENTER` klickt ein Feld,
  einen Menüpunkt, einen Waffentyp oder eine Schaltfläche an. Ausgewählt ist
  zunächst die Beispielburg `1-1` oben links. Wellen auf der Karte bedeuten
  Wasser, die kleinen Partei-Symbole Burgen. Wasserfelder sind nicht auswählbar:
  Ein Klick meldet `WASSER`, das aktive Feld bleibt unverändert. Im Ziehen-Menü
  löscht ein Wasserklick das Ziel; vor `SENDEN` ein Landziel neu auswählen.
  Blinkende volle Quadrate zeigen Truppenpräsenz: oben links eigene, in
  den übrigen Vierteln die drei gegnerischen Parteien. Auf `4-4` werden
  drei Gegner als festes Beispiel gezeigt. Die Marker blinken unabhängig
  von der Demo-Geschwindigkeit deutlich schneller als zuvor.
* Unter der Karte stehen `FREI`, `BAU`, `FOR`, `ROH` sowie `TR`: die Summe
  aller eigenen bewaffneten Personen auf dem ausgewählten Feld. Daneben
  erscheinen die vorhandenen Waffentypen und ihre Feldzahlen in bis zu neun
  Zeilen je Seite; rechts stehen statische gegnerische Beispielzahlen.
  `EPO:1` ist für alle Felder eine Beispielanzeige. In der Mitte stehen
  Symbole fertiger Gebäude und jeweils deren Zustand. Die zwei Zahlen
  darunter stehen für die Verteidigerplätze: `0` bedeutet leer, `1` Wache,
  `2` Kanone und `3` Rakete. Dieselben Nummern stehen hinter den Namen im
  Verteidigungsmenü. Auf `4-4` zeigt `BURG:70` eine feste gegnerische Burgvorschau.
  `FA:` oben zeigt die zugeteilten Fabrikarbeiter. `N` schaltet in der
  Übersicht zwischen Symbolen mit Zahlen und ausgeschriebenen Waffennamen ohne
  Zahlen um; so bleiben die Gebäude frei. Rechts oben zeigt `(C)` die mit `C`
  umschaltbare Cursor-Geschwindigkeit 1–3. Die neue Stufe 1 entspricht der
  bisherigen Stufe 2, die neue Stufe 2 der bisherigen Stufe 3; Stufe 3 ist
  schneller. `(G)` zeigt die unabhängig davon mit `G` oder Leertaste
  wechselbare Demo-Geschwindigkeit 1–3; `0` pausiert die Demo-Fortschritte.
  Das Kartenblinken läuft auch in Pause weiter. Die
  Cursor-Stufen sind noch nicht am Gerät kalibriert.
* Rechts ein Menü anklicken oder den Hotkey drücken. In Bau, Forschung und
  Truppen wählt `A`/`D` den Eintrag und `W`/`S` erhöht/verringert die
  zugewiesene Zahl. Die eingeblendeten Schaltflächen lassen sich ebenfalls
  anklicken. Gedrücktes `W`/`S` wiederholt nach kurzer Pause die Zuteilung;
  mit gedrückter Umschalttaste erfolgen in Bau, Forschung, Truppen und
  Fertigung Schritte zu zehn statt einem. Verteidiger belegen einzelne
  Plätze; dort wird pro Platz höchstens eine Person zugewiesen. Im Rohstoffmenü verändert
  entsprechend `Shift` + `A`/`D` die Zahl um bis zu zehn; auch `A`/`D`
  lässt sich dort gedrückt halten. Bei fehlenden Personen oder Waffen stoppt
  die Änderung an der jeweiligen Grenze. `J`/`K` wählen alternativ einen
  Eintrag; `+`/`-` ändern alternativ die Zuteilung. Im Fertigungsmenü
  ändern `+`/`-` stattdessen die Auftragsmenge. Die Wiederholgeschwindigkeit und Kombinationen
  beider Umschalttasten müssen am Gerät geprüft werden.
  Zum schnellen Test starten in `1-1` 75 freie Personen und 70 gelagerte
  Keulen: Im Truppenmenü `Shift` gedrückt halten und fünfmal `W` drücken
  rüstet 50 davon aus.

  | Taste | Menü | Was sich ausprobieren lässt |
  |---|---|---|
  | `B` | Bau | Projekt mit `A`/`D` wählen, mit `P` oder Klick auf `PLAN` starten/abwählen; mit `W`/`S` Bauleute zuteilen/zurücknehmen. Fertige Gebäude erscheinen in der Mitte. |
  | `F` | Forschung | Forschungsziel mit `A`/`D` wählen, `P` oder `PLAN`; mit `W`/`S` Forschende zuteilen/zurücknehmen. `(A)` bezeichnet Angriffs-, `(V)` Verteidigungsbeispiele und `(R)` den Reparaturschild. |
  | `R` | Rohstoffe | Acht Beispiele in zwei Spalten: `NAME`, Personen `P`, Gebäudetyp `TYP` und abgebaute Menge `M`. `W`/`S` wählt den Rohstoff, alternativ anklicken; `A`/`D` nimmt Personen zurück bzw. teilt sie zu. `OFF` bedeutet offen, `MIN` Mine. |
  | `T` | Truppen | Waffentyp mit `A`/`D` wählen; `W` rüstet eine freie Person aus, `S` holt eine Person dieses Typs vom Feld in die Burg. `U` oder Klick auf `ALLE IN BURG` holt alle eigenen Typen zurück. Waffen bleiben nach Typ im Lager. `N` erzeugt eine Testwaffe. |
  | `Z` | Bewegung | Erst Ausgangsfeld wählen, Menü öffnen und ein waagerecht oder senkrecht benachbartes Landfeld anklicken. `W` oder Klick auf `SENDEN` bewegt **alle eigenen Truppentypen** gemeinsam. Bei Platzmangel für einen Typ wird die ganze Bewegung abgelehnt. |
  | `V` | Verteidigung | Typ mit `A`/`D` wählen, mit `H` oder Klick auf `(H) PLATZ` einen der acht Plätze auswählen. `W` besetzt ihn mit einer freien Person und einem Verteidigungsgerät aus dem Lager, `S` holt beides zurück. Das zugehörige Gebäude muss existieren. |
  | `E` | R(E)PAR | Eigenes Gebäude mit `A`/`D` wählen; `W` repariert 10 Zustandspunkte bis höchstens 99. Die Demo kostet dafür einen Schild und ein Holz. |
  | `M` | Fertigung | Produkt mit `A`/`D`, Menge mit `-`/`+` und Fabrikarbeiter mit `W`/`S` wählen. `P` startet oder bricht den Auftrag ab. Voraussetzung: Fabrik und Bauplan. Jedes Stück kostet in der Demo ein Holz; bei Holzmangel pausiert der Auftrag. Nach Abschluss oder Abbruch werden die Fabrikarbeiter frei. |
  | `L` | Baupläne | Mit `A`/`D` den Entwurf wählen; angezeigt werden Beispielkosten, Lagerbestand, bekannter Plan und die Fertigungsvoraussetzung `FABRIK JA/NEIN` für das ausgewählte Feld. In der Demo benötigen alle Typen eine Fabrik. `(M)FABRIK` und `(L)PLAENE` stehen auch als anklickbare Einträge im rechten Hauptmenü. |

  Arbeitszuweisung, Fertigung, Ausrüstung, Entwaffnung, Verteidigung und Reparatur
  funktionieren nur auf einem eigenen Burgfeld. Ein neues Burgfeld hat
  eigene freie Personen und Vorräte; zunächst sind diese leer.
* Bei einem ausgewählten Bau- oder Forschungsvorhaben zählt rechts neben dem
  Menü die **Demo-Restzeit in Schritten** herunter, sobald Leute zugeteilt
  sind; mehr Leute verkürzen sie. Bei null werden alle zugehörigen Personen
  automatisch wieder frei. Betreten Truppen ein leeres Landfeld, beginnt ein
  separater Burgbau-Countdown in der Mitte; mehr Truppen beschleunigen ihn,
  ohne Truppen pausiert er. Nach Abschluss erscheint die Burg und die
  anwesenden Truppen gehen automatisch hinein: Personen werden frei und
  Waffen nach Typ eingelagert. Auch Forschung schaltet den gewählten
  Beispielbauplan für den jeweiligen Sektor frei. Die Schritte sind nicht
  auf echte Sekunden kalibriert.
* Unten zeigt `B:` das eigene Bündnis und `G:` das Gegnerbündnis.
  Die drei unterschiedlichen Gegnersymbole sind jeweils anklickbar;
  unterstrichene Symbole sind ausgewählt. `KEIN` bedeutet kein aktives
  Bündnis: beim Gegner sind dafür mindestens zwei ausgewählte Parteien
  nötig. Eine Partei kann nicht gleichzeitig in beiden Bündnissen sein;
  zum Wechsel erst aus dem bisherigen Bündnis entfernen. Dies ist nur eine
  manuell bedienbare Anzeige ohne Diplomatie oder KI.
* `ESC` schließt das Menü, `X` setzt alle Beispieldaten sofort zurück,
  `OFF` schaltet aus. `Q` zeigt die Stack-Schreibspur, ein weiteres `Q`
  kehrt zurück. Die 768 Bytes sind reservierter Messbereich, nicht
  automatisch der tatsächlich benötigte Stack. `X` setzt die Messung nicht
  zurück; für einen neuen Messlauf ausschalten und neu starten.

### Beispiel: Waffe behalten und wiederverwenden

1. Auf `1-1` `T` drücken, `KEULE` wählen und `S` drücken: Ein Keulenträger
   geht in die Burg, eine Person wird frei und eine Keule kommt ins Lager.
2. `W` drücken: Dieselbe Art Waffe wird aus dem Vorrat wieder ausgegeben;
   in dieser Demo werden dabei keine Rohstoffe berechnet.
3. `U` drücken: Alle eigenen Truppentypen auf `1-1` kehren gemeinsam in die
   Burg zurück. Mit `W` und Waffenauswahl können sie wieder ausgerüstet
   werden.
4. Für den automatischen Burgbau mit `ESC`, `Z` das rechte Nachbarfeld
   `1-2` anklicken und mit `W` Truppen dorthin senden. Nach `ESC` das Feld
   wählen: In der Mitte läuft der Bauzähler. Bei Fertigstellung werden die
   Truppen automatisch in der neuen Burg zu freien Personen.

### Beispiel: Fertigung und Verteidiger

1. Auf `1-1` mit `B`, zweimal `D`, `P` die Fabrik planen. Mit zweimal
   `Shift` + `W` 20 Bauleute zuteilen und die Fertigstellung abwarten.
2. `L` zeigt beim Beispiel `KEULE` den vorhandenen Bauplan, `HOLZ:01` und
   den aktuellen Lagerbestand. Mit `A`/`D` andere Pläne ansehen.
3. `M` drücken. `+` erhöht die Auftragsmenge von 1 auf 2, `W` teilt
   einen Fabrikarbeiter zu, `P` startet. Nach zwei fertigen Stücken sind
   zwei Keulen mehr im Lager, zwei Holz verbraucht und der Arbeiter frei.
4. `V`: Mit `A`/`D` den Verteidigungstyp und mit `H` den Gebäudeplatz
   wählen. `W` besetzt ihn, `S` holt die Person und das Gerät zurück. Mit
   `ESC` zeigen die Zahlen unter den Gebäuden die belegten Plätze und Typen.

### Vergleich mit den Vorbildern

Quelle: [Gigalomania-Anleitung](https://gigalomania.sourceforge.net/#maingame).
Die Demo zeigt Arbeitszuweisungen, Rohstoff-, Forschungs-, Bau-, Fertigungs-,
Bauplan-, Truppen-, Verteidigungs- und Reparaturmenüs sowie Gebäudezustand,
Bündnisse und Bewegung. Einfache Beispielaufträge und Verteidigerplätze sind
bedienbar. Das ist eine UI-Grundlage, aber die Anzeigen und Regeln sind
teilweise Platzhalter und noch nicht mit einem fertigen Spiel verbunden.

Für eine Annäherung an die Vorbilder fehlen insbesondere:

* **Fertigung und Baupläne:** Das UI zeigt Beispielkosten und -bestände und
  fertigt mit einer einzigen Holz-Kostenregel. Echte Rezepturen, begrenzte
  Rohstoffe und Epochen-/Gebäudevoraussetzungen fehlen. Das Verwerfen und
  Neuerfinden von Bauplänen ist auf Nutzerwunsch nicht vorgesehen.
* **Verteidigung:** Zwei Plätze je Gebäude sind bedienbar, aber ihre Wirkung
  im Kampf und echte Forschungs- und Produktionsvoraussetzungen fehlen.
* **Kampf und Parteien:** Besitzer, Truppen aller Parteien, Bündniszustand,
  umkämpfte Sektoren, Verluste und Gebäudeschäden müssen tatsächlich
  modelliert und verständlich angezeigt werden. Die Gegner sind bisher
  statisch; die Bündnisschalter sind nur eine Demo.
* **Wirtschaft und Spielablauf:** Echte Sektorvorkommen, Verbrauch,
  Bevölkerungswachstum, echte Forschungsvoraussetzungen, KI und Sieg/Niederlage
  fehlen der UI-Cart. Rohstoffwerte sind bis auf Holz Platzhalter.
  Der ältere Spielprototyp enthält vereinfachte Regeln, ist aber noch nicht
  mit dieser UI verbunden.
* **Später:** Unbewaffnete Truppen, Flugbewegung über Wasser, besondere
  Spätwaffen und Kampagne/Speichern benötigen zusätzliche Regeln und
  gegebenenfalls weitere Bedienung. Die derzeit neun Zeilen je Seite sind
  eine bewusst kompakte Auswahl und noch kein vollständiger Technologiebaum.

Als Nächstes muss die Spielsimulation mit diesen UI-Aktionen verbunden
werden; für Kampagne und spätere Spezialregeln ist zusätzliche UI nötig.

### Grenzen und Rückmeldung

Dies ist eine **separate UI-Demo**, keine Erweiterung des spielbaren
Prototyps: Alle Zahlen und Regeln sind vorläufige Beispiele, keine
Originalwerte. Bau und Reparatur ändern die Demo-Gebäude. Forschung schaltet
Beispielpläne frei; bei Abschluss der Schildforschung kommt ein Testschild
hinzu. Fertigung verbraucht Holz und erzeugt Lagerbestand nach einer
vereinfachten Regel. Rohstoffproduktion, Bevölkerungswachstum, Kampf, KI,
Sprache und Speicherung laufen nicht. Die acht Rohstoffe und Mengen sind
Platzhalter; nur der Holzbestand ändert sich durch Reparatur und Fertigung.
`STEN`, `EISN` und `KRST` sind
kurze Beispiele für Stein, Eisen und Kristall. `N` im Truppenmenü erzeugt
kostenlos Testwaffen. Die drei Verteidigungstypen haben Beispielbestände;
anfangs gibt es auf `1-1` je drei Geräte. Das Einsetzen ist nicht an
Forschung gekoppelt.
Gegner sind statische Grafik. Bündnisse ändern weder Truppenanzeige noch
Spielregeln. Die Demo begrenzt freie und insgesamt in einer Burg zugewiesene
Personen sowie den Waffenbestand pro Typ jeweils auf 999. Passen bei einer
manuellen Sammelrückkehr nicht alle hinein, bleiben die übrigen Truppen
sichtbar im Feld und `GRENZE ERREICHT` meldet die Grenze. Ein einzelner Truppentyp
im Feld bleibt auf 99 begrenzt.

Die vier Gebäude-Sprites werden epochenübergreifend wiederverwendet. Ihre
Vorlagen belegen jeweils 8 Bytes (8×8 monochrom) und werden für die Übersicht
auf 16×16 Bildpunkte vergrößert. Vier alternative Vorlagen kosteten je
zusätzlicher Epoche 32 Bytes reine Bilddaten; Auswahlcode und Tabellen kämen
hinzu. Das aktuelle UI belegt 16.264 Bytes `_CODE` in der ersten Bank,
zzgl. 32 Bytes vor Codebeginn. Von 16.384 Bytes bleiben dort nur 88 Bytes;
die drei weiteren Banken enthalten zusammen 49.152 ungenutzte Bytes. Diese
sind erst nach sicher implementiertem Bankwechsel nutzbar.

Der Linker meldet 1.989 Bytes `_DATA` einschließlich 768 Bytes reserviertem
Stack-Messbereich. Zusätzlich benötigt der Bildschirm 3.000 Bytes. Bezogen
auf den unten beschriebenen konservativen Datenbereich von 3.584 Bytes wären
rechnerisch noch 1.595 Bytes verfügbar; das ist **keine nachgewiesene freie
RAM-Reserve**, da Stackverbrauch und Firmwarebedarf auf dem Gerät geprüft
werden müssen. Vier Parteien und die vollständige Wirtschaft erhöhen den
Bedarf. Für die momentane Demo ist kein Bankwechsel erforderlich, für
weitere größere Erweiterungen muss er aber eingeplant und separat
getestet werden; dass die fertige Version in 64 KiB passt, ist noch offen.

Die neun Zeilen je Seite lassen Platz für bis zu drei Partei-Symbole und
eine gemeinsame Truppenzahl; auf `4-4` sind drei Gegnersymbole und
Beispielzahlen fest vorgegeben, noch keine getrennten echten Armeen.
Der Modellzustand ist getrennt von der Darstellung, um eine spätere
Aufteilung zu erleichtern. Die Cart nutzt derzeit **nur die erste
16-KiB-Bank**; die übrigen drei sind mit `FF` gefüllt. Bank-Switching im
Spiel ist noch nicht implementiert: sichere Bankwechsel, Rücksprünge und
Interrupt-/Sprachzustände müssen später entworfen und am Gerät getestet
werden.

Bitte am Gerät besonders Lesbarkeit, Bedienung und eventuelles Flackern bei
Menüaktionen prüfen; Menüs werden dabei vollständig neu gezeichnet. Vor
`OFF` mit `Q` den Stackwert notieren oder fotografieren. Die frühere
flackerfreie Demo und ihr Stackwert sind keine Messung dieser neuen Cart.

## Vorherige spielbare 27C512-Prototyp-Cart

[Neue Spiel-Cart herunterladen](dev_process/binaries/leaderlomania-game-20261228-161933-133569Z.bin)
– 65.536 Bytes, SHA-256
`587d9ebb50475a026fab1d32476fb034d8bb529c5fc443935f3652474daf5ceb`.
Die Cart enthält ein vereinfachtes Echtzeitspiel Mensch gegen Computer auf
der bekannten 4×4-Karte. Geschwindigkeit, Lesbarkeit, Stabilität und
Stackbedarf müssen am GL6000SL geprüft werden.

**Vorher sichern:** Gerätedaten und vorhandenen OneROM-Inhalt sichern; der
Cartridge-Start verändert RAM und Bildschirm. OneROM als **27C512**
programmieren; Cart nur bei ausgeschaltetem Gerät einsetzen oder entfernen.
Bei Hängenbleiben oder unerwartetem Verhalten ausschalten. Sprachversuche
sind optional; die Warnungen unter „Optionale Sprachproben“ gelten auch hier.

### Schnellstart

1. Du beginnst oben links auf `1-1`, die KI unten rechts auf `4-4`. Mit
   Pfeiltasten den Cursor bewegen und mit Enter ein Kartenfeld wählen.
   Links stehen deine Truppen (`DU`), rechts die der KI; Kartenmarker
   blinken bei Truppenpräsenz. Wasser kann nicht betreten werden.
2. Die Übersicht links zeigt `BAS` für alle Personen in der Burg des
   gewählten Feldes (frei und zugewiesen), `TR` für **deine** bewaffneten
   Personen auf diesem Feld, `BAU` für Bauarbeiter, `M` für Rohstoffarbeiter
   und `F` für Forscher. In der Mitte stehen `V` für freie Personen,
   `R` für gewöhnlichen Rohstoff, `E` für seltenen Rohstoff und `F` für die
   Waffen-/Forschungsstufe 1–3. Bei einem gegnerischen Feld beziehen sich
   die Burgwerte auf dessen Bewohner, `TR` aber weiterhin auf deine Truppen.
   Oben zeigt `P` den Forschungsfortschritt und `T` die Simulationsschritte.
3. Rechts einen Menüpunkt mit Cursor/Enter anklicken oder per Hotkey öffnen:

   | Menü | Bedienung im großen Fenster |
   |---|---|
   | `B` Bau | `M`, `C` oder `L` startet Mine, Fabrik oder Labor; alternativ die jeweilige Beschriftung anklicken. Mit `+`/`-` Bauarbeiter zuweisen bzw. zurücknehmen. |
   | `F` Forschung | `F` oder die Start-Zeile startet Forschung. Mit `+`/`-` Forscher zuweisen bzw. zurücknehmen. |
   | `M` Rohstoffe | Mit `+`/`-` Rohstoffarbeiter zuweisen bzw. zurücknehmen. |
   | `A` Truppen | `+` bewaffnet eine freie Person mit der aktuellen Waffe. Rücknahme ist noch nicht implementiert. |

   Die `+`/`-`-Felder lassen sich auch mit Cursor/Enter anklicken.
   Das Fenster zeigt freie Personen, Arbeiter nach Aufgabe, Burgbevölkerung
   und eigene Truppen im Feld. `ESC` schließt es. Das Spiel läuft bei
   geöffnetem Fenster weiter, sofern es nicht pausiert ist. `NICHT MOEGL`
   meldet eine fehlende Voraussetzung; `ERLEDIGT` bestätigt eine Aktion.
   Menüaktionen auf fremden oder Wasserfeldern werden abgelehnt.
4. Zum Bewegen ein Feld mit eigenen Truppen auswählen, `G` drücken und mit
   Cursor/Enter ein direkt waagerecht oder senkrecht benachbartes Landfeld
   wählen. Alle eigenen Truppentypen ziehen gemeinsam; `ESC` bricht die
   Zielwahl ab. Auf neutralem Land bauen anwesende Truppen automatisch eine
   Burg, sofern keine Gegner dort sind. Auf eigenen Feldern verteidigen sie
   automatisch. Kampf und Belagerung laufen automatisch.
5. `S` wechselt Geschwindigkeit 1–3, Leertaste pausiert und setzt fort.
   Aktionen und Feldwahl bleiben in Pause möglich. `R` startet **sofort eine
   neue Partie**, `OFF` schaltet aus. `D` zeigt die Stack-Schreibspur;
   nochmals `D` kehrt zurück. `R` setzt die Markierungen nicht zurück.
   `1` und `2` sind optionale manuelle Sprachproben; `ESC` stoppt zuerst
   eine laufende Probe. Die früheren Warnungen zu Sprachversuchen gelten.

**Erster Wirtschaftstest:** Auf `1-1` pausieren. `B`, dann `M` für das
Minenprojekt drücken und mit fünfmal `+` Bauarbeiter zuteilen; `ESC`.
Mit `M` das Rohstoffmenü öffnen, fünfmal `+`, `ESC`. Mit `F` das
Forschungsmenü öffnen, zweimal `+`, `ESC`. Fortsetzen: Die Bauarbeiter
errichten die Mine und kehren anschließend zurück. Wenn `R` mindestens 20
zeigt, `F` und nochmals `F` drücken: Die Forschung beginnt; danach kehren
die Forscher zurück. Bei mindestens 25 `R` und fünf `E` im Baumenü mit `C`
die Fabrik starten und erneut Bauarbeiter zuteilen. Nach deren Fertigstellung
im Truppenmenü `+` drücken: Ein Speerträger entsteht. Die KI greift
währenddessen an; bei Bedarf pausieren und vorher Verteidiger ausbilden.
Vor `OFF` mit `D` die Stackanzeige fotografieren.

### Regeln dieser frühen Version

* Start pro Seite: Turm 100, 25 freie Personen, 25 `R`, 15 Keulen. Alle
  vier Schritte entstehen bei mindestens einer freien Person
  `1 + freie Personen / 20` neue freie Personen, abgerundet. Zugewiesene
  Personen beschleunigen das Wachstum nicht. Alle zwei Schritte erzeugt
  jeder Rohstoffarbeiter ein `R`. Eine Mine mit mindestens einem Arbeiter
  erzeugt zusätzlich alle vier Schritte ein `E`. Werte sind auf 99 je
  angezeigtem Bestand begrenzt; das Balancing ist eine Modellannahme.
* Gebäudeprojekte kosten beim Start: Mine 15 `R`, Fabrik 25 `R` + 5 `E`,
  Labor 20 `R` + 5 `E`. Pro Feld ist ein Projekt gleichzeitig möglich.
  Es benötigt 20 Baupunkte; jeder zugewiesene Bauarbeiter liefert einen
  Punkt pro Schritt. Ohne Bauarbeiter ruht es. Nach Fertigstellung kehren
  sie zurück, soweit bei `V` Platz ist; das angefangene Projekt lässt sich
  noch nicht abbrechen. Forschung kostet je Projekt 20 `R`; das zweite Projekt
  braucht zusätzlich Labor und 5 `E`. Ein Forscher liefert pro Schritt
  einen von 20 benötigten Punkten. `P` zeigt währenddessen 01–20 und sonst
  00; nach Abschluss kehren Forscher zurück, soweit bei `V` Platz ist.
  Forschungsstände und Vorräte sind sektorlokal.
* `+` im Truppenmenü bildet je eine Keule, einen Speer oder einen Bogen passend zur
  Forschungsstufe aus und kostet 1, 2 bzw. 3 `R`. Speer und Bogen brauchen
  eine Fabrik, Bogen zusätzlich 1 `E`. Pro Partei und Typ sind höchstens
  99 Einheiten pro Feld möglich; übervolle Bewegungen werden abgelehnt.
  Rekrutierung ist auf umkämpften Feldern nicht möglich.
* Neutraler Burgbau benötigt acht Baupunkte, pro ungestörtem Schritt
  `1 + Truppen / 8` Punkte, abgerundet. Feindkontakt oder Abzug unterbricht
  den Bau. Beim Abschluss wird, sofern Platz ist, eine Einheit zu einer
  freien Person. Bei Turmeroberung bleiben Bevölkerung, Zuweisungen,
  Rohstoffe, Gebäude und Forschung erhalten und gehören nun dem Eroberer.
* Keule, Speer und Bogen zählen als Kampfstärke 1, 2 und 3. Beide Seiten
  verlieren gleichzeitig `1 + gegnerische Stärke / 10` Personen je
  Schritt, schwächste Einheiten zuerst. Ohne verteidigende Truppen verliert
  der Turm `1 + Angreiferstärke / 5` Zustand je Schritt. Die KI handelt
  alle sechs Schritte; ohne eigene Burg hat eine Seite verloren.
* **Grenzen:** Nur zwei Rohstoffarten, drei Waffentypen und einfache KI;
  keine Teilbewegung oder getrennten Gebäude-Verteidigungsplätze. Waffen
  älterer Stufen lassen sich nach Forschung noch nicht auswählen.
  Kein separater Gebäudeschaden, Speichern, Bündnis oder Kampagne.
  Die Regeln und Zeiten sind ein Testmodell, keine originalen Formeln.

### Messung und Tests

Der Build belegt laut Linkerkarte 16.344 Bytes Code ab `0x8020`; bis
`0xC000` bleiben **8 Bytes**. Die drei weiteren 16-KiB-Banken benötigen
weiterhin Bankwechsel. `_DATA` belegt 1.359 Bytes inklusive
768 Bytes reserviertem Mess-Stack; der Bildschirm benötigt zusätzlich
3.000 Bytes. Die Messung unter `D` zeigt nur veränderte Stack-Markierungen,
keine garantierte freie Reserve oder vollständige Firmwarebelegung. Der
Bereich und seine Grenzen sind unter „RAM- und Stack-Mess-Cart“ erklärt;
bei `WARNUNG: GRENZE ERREICHT!` ausschalten und Ergebnis mitteilen.

Host-Regeltests sowie 15 Z80-Spieltests und sechs Stacktests bestanden.
Sie prüfen unter anderem Wachstum, Arbeitszuweisung, Forschung,
Gebäudevoraussetzungen, Arbeiterzuweisung über Menüs, Baufortschritt,
unterschiedliche Burgbaugeschwindigkeiten, Tasten,
Kampf, eine komplette Partie und den Vergleich der KI-Partie mit dem
Hostmodell. Der Spielbildschirm wird während der Simulation bereichsweise
aktualisiert. Flüssigkeit und Flackerfreiheit bleiben am Gerät zu prüfen.

Nachbauen: `make -C examples/leaderlomania6000 game-cart` mit SDCC/SDAS,
einem C-Hostcompiler, Python 3 und `z80==1.2.0`. Es entstehen
zeitgestempelte BINs; je Cart-Variante bleiben die drei neuesten erhalten.
Der Spielbuild verwendet `VGLDK_KEYBOARD_MATRIX_ONLY` und
`VGLDK_LCD_NO_TEXT_CONSOLE`: Er liest die Tastaturmatrix selbst und
zeichnet Glyphen direkt, ohne die unbenutzte Tastaturpuffer- und
Textkonsolenimplementierung einzubinden. Demo und Mess-Cart behalten die
normalen SDK-Funktionen. Bankwechsel wird hier noch nicht verwendet.

## Bisherige Grafik-/Bedienungs-Testcart

[27C512-Testcart herunterladen](dev_process/binaries/leaderlomania-test-20261228-002938-148688Z.bin)
– 65.536 Bytes, SHA-256
`aeaab9b6bd57d7f1690849b84995be501a534fb929ffc219577988f8c34e2c35`.
Das Image enthält Code und Daten nur in der ersten 16-KiB-Bank. Zum Flashen
OneROM auf **27C512** stellen; Cartridge nur bei ausgeschaltetem Gerät
einsetzen oder entfernen. Vorher vorhandenen OneROM-Inhalt und wichtige
Gerätedaten sichern; der Cartridge-Start benutzt Arbeits- und Bildschirm-RAM.

Der Bildschirm zeigt eine Insel in einem 4×4-Kartenbereich mit vier
Partei-Symbolen, Platz für vier 16×16-Gebäude, je neun mögliche
8×8-Beispieltrupp-Typen und eingerahmte Menüs in 4×6-Schrift. `FELD 1-1` bezeichnet oben
links, `FELD 1-4` oben rechts: zuerst die Zeile, dann die Spalte. Das
gewählte Kartenfeld ist invertiert. Nur Landfelder haben einen eigenen
Rahmen; Wasserfelder zeigen Wellen. Feld `2-2` ist ein vollständig von
Land umgebenes Wasserloch. Auch Wasser kann ausgewählt werden: Dann zeigt
die Hauptansicht `WASSER`, aber keine Gebäude, Truppen oder Geländeränder.
Das Innere jedes Landfeldes hat 8×8 Pixel. Vier 3×3-Marker darin stehen für
die Truppen der vier Parteien; zwischen den Markern bleibt jeweils eine
Pixelreihe frei. Die Anordnung der vier Partei-Symbole unter `TRUPP` erklärt
die Positionen. Die blinkenden Marker zeigen Demo-Belegungen mit bis zu vier
Parteien und können das Besitzersymbol zeitweise überdecken; danach erscheint
es wieder.
Sie wechseln zweimal pro Testschritt; bei Pause bleibt das Blinken stehen.
Der Geländerand um die Gebäude zeigt angrenzendes Wasser als durchgehende
Linie und angrenzendes Land als Punkte mit je zwei freien Pixeln Abstand.
Er richtet sich nach den Nachbarfeldern der Beispielinsel.
Die neun möglichen Beispieltrupp-Typen pro Seite zeigen das geplante
Platzbudget für drei Angriffstypen pro Epoche bei drei gleichzeitig
dargestellten Epochen. Pro Typ folgen auf das Einheitensymbol zunächst die
gemeinsame Summe und danach bis zu drei Partei-Symbole. Parteien mit Anzahl
null und Typen mit Gesamtsumme null werden nicht angezeigt. Gepunktete Linien
trennen die Typ-Zeilen; leere Zeilen bleiben frei, damit Verteidiger und
Angreifer weiterhin zeilenweise vergleichbar sind.
Vor dem Einheitensprite steht der Anfangsbuchstabe des Demo-Namens. Die 4×6-
Schrift ist gegenüber dem acht Pixel hohen Sprite um einen Pixel nach unten versetzt;
zwischen Buchstabe und Sprite bleiben zwei Pixelspalten frei. Die neun
Typen haben unterschiedliche 8×8-Symbole, meist für die jeweilige Waffe oder
das Fahrzeug; jeder Typ ist zum Test auf mindestens einer Seite vorhanden.
Die Erkennbarkeit auf dem Gerät ist noch zu prüfen. Mit Cursor und Enter auf
eine vorhandene Zeile klicken, um den vollständigen Namen unten links
anzuzeigen. Bei einem Feldwechsel verschwindet er wieder. Die Namen sind
Platzhalter:
Keule, Speer, Bogen, Axt, Lanze, Reiter, Muskete, Panzer und Flugzeug.
Vorgesehen sind höchstens 99 Truppen je Charakter und Typ und somit höchstens
297 für drei Gruppen. Die Demo-Daten halten das ein; eine spätere
Spielmechanik muss diese Grenze bei Änderungen durchsetzen.
Die früheren Buchstaben `T M F L` für Turm, Mine, Fabrik und
Forschungslabor wurden entfernt. Die Gebäude sind noch Platzhalter und
stehen weiter auseinander. In ihrer Mitte bleiben jeweils 8×8 Pixel frei
für ein späteres Verteidigersprite; eine Gebäudeverteidigung ist noch nicht
implementiert. Die sichtbaren Werte `100`, `75` und `30`
demonstrieren eine mögliche Zustandsanzeige; das vierte Gebäude hat Zustand
`0` und verschwindet samt Zahl. Schäden werden noch nicht berechnet.
Gebäude, Trupps und Werte sind nur Darstellung – es gibt noch keine
Wirtschaft, Forschung, Kämpfe, KI oder Netzwerk. Die Sektoransicht
zeigt für jedes Landfeld dieselben Demodaten; nur der Geländerand passt sich
an.

| Taste | Funktion |
|---|---|
| Pfeile | Cursor bewegen; längeres Halten wiederholt die Bewegung |
| Enter | Kartenfeld, vorhandenen Trupp oder Menüeintrag unter dem Cursor auswählen |
| B / F / A | Beispielmenü Bau / Forschung / Armee öffnen |
| ESC | Zuerst laufende Sprachprobe stoppen, sonst Menü schließen |
| S | Testgeschwindigkeit 1 → 2 → 3 → 1 |
| Leertaste | Testzähler anhalten / fortsetzen |
| R | Testzähler und dessen internen Teilzähler zurücksetzen |
| 1 / 2 | Thorsten-Laut `A` / `F` manuell starten |
| OFF | Sprachprobe stoppen und Gerät ausschalten |

### Geschwindigkeit einschätzen

`T:0000` über dem Menü zählt Testschritte bis 9999 und beginnt danach wieder
bei 0000. Geschwindigkeit und Lauf-/Pausenstatus stehen unter dem Menü.
Bei laufendem Zähler `R` drücken, 10 Sekunden mit einer externen Stoppuhr
messen und den angezeigten Wert durch 10 teilen: Das ergibt **Testschritte
pro Sekunde**. Für alle drei `S`-Stufen und gegebenenfalls bei Bewegung des
Cursors wiederholen. Die Zählung ist CPU- und hardwareabhängig; die
Stufenwerte sind keine kalibrierten Zeitangaben.

**Das ist kein FPS-Zähler und kein Benchmark des fertigen Spiels.** Die
Testschritte enthalten noch keine Spielsimulation, und der Bildschirm wird
nicht bei jedem Schritt vollständig neu gezeichnet. Der Zähler hilft nur,
die Testcart und spätere Builds unter denselben Bedingungen zu vergleichen.
Die Testschritte sind absichtlich durch 6.000, 3.000 beziehungsweise
1.500 Hauptschleifendurchläufe begrenzt; auch die Tastenwiederholung hat
eine Wartezeit. Das ist keine Messung der maximalen Spielgeschwindigkeit.

Das vollständige Neuzeichnen und die Menüanzeige wurden optimiert. Im
Z80-Modell benötigt der aktuelle komplette Neuaufbau etwa 2,16 Millionen
statt 4,00 Millionen Zyklen, das Öffnen des Baumenüs etwa 2,62 Millionen statt
8,12 Millionen. Das sind Modellwerte ohne Nachweis der tatsächlichen
Gerätezeit; das fertige Spiel und seine KI sind damit nicht gemessen.

### Optionale Sprachproben

`1` und `2` spielen einzeln den Vokal `A` und Konsonanten `F` aus den
[neu geschnittenen Thorsten-WAVs](../tts_gl6000sl/custom_cut/) ab; die
vorcodierten Daten stammen aus dem
[gesicherten LPC-Header](../../chat-sicherung/tts_units_custom_cut_20261227.h).
Es sind **keine** vollständigen Kampfrufe wie „arg“ oder „ugh“. Die Samples
starten nie automatisch. Der frühere Hinweis `1/2 SPRACHE` wird nicht mehr
ständig angezeigt; während einer Ausgabe oder bei Fehlern erscheint weiterhin
ein Status unter dem Menü. Wenn der Sprachkanal belegt oder nicht bereit ist,
wird ein Fehler angezeigt. Laufende Ausgabe nicht mit einer zweiten Probe
überlagern. Während des Tests laufen Eingabe und Testzähler im Modell weiter.
Das zeigt weder das NMI-Timing noch das Verhalten des echten Sprachchips.

Bei früheren Versuchen gab es Knacksen und mögliche Obertöne; die Ursache ist
offen. Bei einer früheren Cart wurde beim Sprachstart der ganze Bildschirm
neu gezeichnet. Nachdem dies entfernt wurde, meldete der Nutzer, dass die
Sprachausgabe nicht mehr flackert. Ein elektrisches Risiko ist dadurch
nicht ausgeschlossen.
**Auch diese Kombination ist nicht als elektrisch sicher bestätigt.**
Die Grafik kann ohne Sprachausgabe getestet werden. Bei ungewöhnlichem
Knacken, Displayflackern, Spannungseinbruch oder Hängen sofort ausschalten
und den Versuch nicht wiederholen.

### Bauen und prüfen

Benötigt werden SDCC/SDAS, Make und Python 3 mit `z80==1.2.0`:

```sh
make -C examples/leaderlomania6000 cart
```

Der Build prüft Linkergrenzen, 64-KiB-Format, Tastaturmatrix, Cursor,
Kartenränder, Wasserloch und Wasserauswahl, Koordinaten, Marker,
Gruppensummen, Namensauswahl, Geländeränder, Gebäudezustände, Menüs, Zähler, Zeichenkosten
und beide LPC-Streams im Z80-Modell. Die
Wiedergabe wird simuliert, nicht mit einem echten Chip geprüft. Erzeugt wird
eine BIN mit UTC-Zeitstempel; nur die drei neuesten BINs dieser Testcart
bleiben erhalten.

## Fazit

Ein eigenständiges, von Gigalomania inspiriertes Strategiespiel für den
GL6000SL erscheint **machbar**, wenn Karte, Grafik, Spielregeln und
Gegnerverhalten deutlich vereinfacht werden. Eine lokale regelbasierte KI
ist realistisch; eine direkte Portierung des vollständigen Originals ist es
nicht. Spielgeschwindigkeit, Speicherbedarf und Bedienbarkeit müssen erst
mit einem Prototyp auf dem Gerät nachgewiesen werden.

## Vorbilder und Grenzen

[Gigalomania](https://gigalomania.sourceforge.net/) ist ein Echtzeit-
Strategiespiel: Sektoren einer Insel werden kontrolliert, Bevölkerung und
Armeen verwaltet und Technologien erforscht. Das Original umfasst zehn
Zeitalter und 28 Karten. Das betrachtete
[GitHub-Repository](https://github.com/fabiao/gigalomania) enthält C++-Code
und Grafik-, Sound- und Kartendaten; der betrachtete Stand war
`47227833e5dc55e72639ceec4d6d250061de2b02`. Seine
[Build-Hinweise](https://github.com/fabiao/gigalomania/blob/master/gigalomania_source.txt)
nennen SDL-Bibliotheken und große Systeme. Für den Z80 ist daher eine
kompakte Neuentwicklung sinnvoller als eine direkte Übertragung.

Eigene Grafiken, Texte, Karten und Programmcode verwenden. Die Webseite und
die Build-Hinweise nennen für Gigalomania **GPL v2 oder später**; bei einer
späteren Übernahme fremder Bestandteile müssen deren jeweilige Lizenzen und
Urheberrechte gesondert geprüft werden. Insbesondere sind optionale Grafiken
eines anderen kommerziellen Spiels nicht automatisch frei verwendbar.

## Was die Hardware nahelegt

* Das [LCD](../../include/arch/gl6000sl/lcd.h) hat 240 × 100 Pixel; ein
  monochromer Vollbildspeicher belegt 3.000 Bytes. Wenige klar erkennbare
  Symbole, Zahlen und ein Raster sind sinnvoller als detailreiche Animationen.
  Eigentum etwa durch Symbole oder Muster unterscheiden, nicht durch Farbe.
* MAME modelliert einen Z80 mit 8 MHz; das ist laut
  [ROM-Analyse](../../info/gl6000sl_rom_analyse/README.md) kein eigener
  Geschwindigkeitsnachweis am konkreten Gerät. Der native
  [Shooter](../shooter_gl6000sl/README.md) lief laut Gerätetest deutlich
  schneller als die BASIC-Version, wobei schnelle Sprites verschwommen
  erschienen. Ein langsames Strategiespiel mit selten aktualisierten
  Bildschirmbereichen passt voraussichtlich besser zum LCD.
* Ein 27C512-Image enthält 64 KiB, aber nicht alles ist gleichzeitig
  unmittelbar adressierbar: Das Cartridge-Fenster ist 16 KiB groß.
  [Vier Bankmarkierungen](../27c512_test_cart/README.md) wurden auf dem
  OneROM des Nutzers erkannt; Bankwechsel und Rücksprünge brauchen trotzdem
  ein geeignetes, separat getestetes Layout. Für einen ersten Prototyp
  möglichst mit einer Bank beginnen.
* Als konservative Orientierung nutzt der bestehende
  [TTS-Build](../speech_test_gl6000sl/build_image.py) für seine Daten
  `C000–CDFF`, also höchstens 3.584 Bytes, mit Abstand zum Stack. Das ist
  **keine allgemeine Garantie für freien Speicher**. LCD, Stack,
  Firmware-/Interruptzustand und Puffer müssen im konkreten Spiel gemeinsam
  vermessen werden. Weitere RAM-Banken oder dauerhafter RAM sind nicht
  automatisch verfügbar.
* Tastatur und Pfeile als erste Bedienung vorsehen. Eine spätere Steuerung
  mit interner oder externer Maus setzt deren gesonderte Untersuchung und
  Gerätetests voraus. Ton ist für den ersten Entwurf nicht erforderlich.

## Vorschlag für eine erste spielbare Version

* Eine kleine Insel mit höchstens **4 × 4 Sektoren**, zunächst ein Mensch
  gegen einen lokalen Computergegner. Nicht jedes Rasterfeld muss Land sein.
  Vier Parteien sind als späteres Ziel bei der Gestaltung zu berücksichtigen.
* Einen Bildschirmcursor zunächst mit den Pfeiltasten bewegen und mit Enter
  eine Aktion auslösen; häufige Funktionen zusätzlich über Hotkeys
  erreichbar machen. Derselbe Cursor und dieselben auswählbaren Bereiche
  sollen später auch Mausbewegungen und Mausklicks annehmen. Tastatur- und
  Mausereignisse von Anzeige und Spielaktionen trennen. Die Pfeiltasten
  sollen im ersten Prototyp trotz Cursorbewegung praktikabel bleiben.
* Kurze Menüs und Zahlen zeigen Besitzer, Bevölkerung, Rohstoffbestand und
  Truppen. Nur geänderte Bildschirmbereiche neu zeichnen; der Cursor darf
  darunterliegende Spielgrafik beim Bewegen nicht dauerhaft überschreiben.
  Menüs dürfen die Sektoransicht teilweise verdecken, um lesbar zu bleiben.
  Das Spiel läuft währenddessen weiter; beim Schließen muss der aktuelle
  Sektorzustand neu dargestellt werden, nicht ein veraltetes Bildschirmbild.
* Für die Sektoransicht sind kleine Gebäude in Draufsicht, versuchsweise
  16 × 16 Pixel, und Einheiten in Seitenansicht mit 8 × 8 bis 12 × 12 Pixeln
  vorgesehen. Ein Sprite mit Zahl steht jeweils für einen Trupp eines Typs,
  nicht für einen einzelnen Menschen. Bis zu vier Gebäude benötigen Platz;
  Darstellung und Lesbarkeit sind noch nicht auf dem Gerät geprüft.
* Vier gut unterscheidbare Partei-Symbole, möglichst 4 × 4 oder 5 × 5 Pixel,
  sollen sowohl Trupps als auch Sektorbesitzer auf der Karte kennzeichnen.
  Besitz und anwesende Truppen sind nicht dasselbe: Umkämpfte Felder müssen
  zusätzliche Parteien gesondert sichtbar machen. Die vier Kartenviertel
  der Testcart sind dafür ein noch am Gerät zu erprobender Vorschlag.
* Zahlen und Menüs benötigen kleine, lesbare Schrift. Das Repository bietet
  bereits 4 × 6 und 4 × 7 neben den in TTS und MegaCart verwendeten
  6 × 8 Pixeln. Laut Nutzerrückmeldung ist 4 × 6 gerade noch lesbar; die
  Lesbarkeit der konkreten Zahlen und Symbole im Spiel bleibt zu prüfen.
  Ressourcen können in kompakten Anzeigen gleich große Symbole neben Zahlen
  erhalten; in einer Auswahl oder Detailansicht soll der ausgeschriebene Name
  die Zuordnung eindeutig machen. Unterscheidbarkeit der kleinen Symbole und
  Platz für größere Zahlen müssen mit echten Beispielen getestet werden.
* Das Spiel soll sich bei Regeln und Ressourcen möglichst eng am Vorbild
  orientieren. Welche Teile auf dem Gerät gleichzeitig hineinpassen und
  schnell genug laufen, muss der Prototyp zeigen; Vereinfachungen ausdrücklich
  dokumentieren. Die erste Grafik- und Bedienungs-Testcart muss noch kein
  vollständiges Regelwerk enthalten.
* Ziel ist **Echtzeit** mit drei einstellbaren Geschwindigkeiten und Pause.
  Alle Sektoren laufen weiter, auch wenn sie nicht angezeigt werden.
  Regelmäßige kleine Simulationsschritte und seltener aktualisierte KI und
  Anzeige sollen die Last begrenzen. Ein Simulationsschritt ist keine
  Spielerrunde: Aktionen sind während des laufenden Spiels möglich.
  Taktrate und Geschwindigkeit müssen auf echter Hardware gemessen werden.
* Die lokale „KI“ benötigt kein Sprachmodell: Sie bewertet z. B. Gefahr,
  verfügbare Ressourcen und benachbarte Felder und wählt daraus eine
  gültige Aktion. Unterschiedliche Prioritäten können später verschiedene
  Gegner ergeben.

**Grober RAM-Anhaltspunkt:** 16 Felder × beispielsweise 8 Bytes =
128 Bytes; das wäre nur ein sehr kleines Grundgerüst pro Feld. Ressourcen,
Bevölkerung, Forschung, Gebäudezustände, Armeen mehrerer Parteien und
Zeitgeber benötigen zusätzliche Daten. Dazu kommen Menüs, Stack, Grafik
und gegebenenfalls Kommunikationspuffer. Das ist keine Schätzung für das
vollständige Spiel. Kein zweiter kompletter Framebuffer, bevor dessen Platz
nachgewiesen ist.

### Spielregeln als Ziel

Die [Gigalomania-Anleitung](https://gigalomania.sourceforge.net/) beschreibt
folgende Mechaniken als Orientierung für die eigene Umsetzung:

* Sektoren haben eigene Bevölkerung, Rohstoffvorkommen, Vorräte und
  Forschungsstände. Freie Bevölkerung vermehrt sich; zugeteilte Personen
  forschen, fördern, bauen oder fertigen und fehlen für andere Tätigkeiten.
* Rohstoffe unterscheiden sich je Sektor und sind begrenzt. Forschung und
  Herstellung benötigen passende Ressourcen. Mehr zugeteilte Personen
  beschleunigen den jeweiligen Vorgang.
* Ein Sektor kann Turm, Mine, Fabrik und Forschungseinrichtung besitzen.
  Gebäude werden abhängig von der Epoche verfügbar und durch Angriffe
  beschädigt; ein zerstörter Turm beendet die Sektorkontrolle.
* Forschung schaltet je Epoche Entwürfe für Angriff, Verteidigung und
  Reparatur frei. Eine Insel beginnt in einer Epoche und erlaubt bis zu
  drei weitere Fortschritte; unterschiedliche Sektoren können unterschiedliche
  Epochen erreichen. Spätere Entwürfe benötigen Fabrik oder Forschungslabor.
* Armeen können zwischen Sektoren bewegt werden, kämpfen und in neutralen
  Sektoren einen Turm errichten. Unbewaffnete und bewaffnete Truppen sowie
  Verteidiger müssen im Regelmodell unterschieden werden. Bis zu vier
  Parteien und gleichzeitig anwesende Gegner bei der Datenstruktur bedenken.
* Bündnisse, besondere späte Waffen, Flugbewegung und eine inselübergreifende
  Kampagne sind weitere Vorbildfunktionen. Sie sind Ziele zur Prüfung, nicht
  bereits zugesagte Bestandteile der ersten Testcart.

Diese Liste beschreibt das Vorbild und die gewünschte Richtung, keine
fertige oder vollständig nachgebildete Implementierung.

### Gebäudeabwehr: möglicher vereinfachter Einstieg

Gebäudeabwehr muss nicht von vornherein entfallen: Ein möglicher erster
Schritt wäre höchstens ein zugewiesener Verteidigertyp pro Gebäude, ohne
zusätzliches Sprite. Ein Byte je Gebäude für „leer“ oder den Typ ergäbe
bei 16 Feldern mit je vier Gebäuden 64 Bytes; Gebäudezustand, Kampfzeitgeber,
weitere Spielzustände und KI kämen hinzu. Wirkung, Bedienung und Balance
wären noch festzulegen und auf dem Gerät zu messen. Die Testcart enthält
noch weder Verteidiger noch Kampflogik.

## Sprache und Kampfsounds: spätere Möglichkeit

Kurze feste Ansagen und einfache Effekte über den Sprachchip erscheinen
grundsätzlich möglich. Am GL verständliche vollständige Satzproben sind
bereits dokumentiert; zusammengesetzte TTS war weniger verständlich. Ein
Satz-Build belegte für drei Proben zusammen 1.793 Bytes für rund 8,47
Sekunden Eingabe. Das sind ungefähr 212 Bytes pro Sekunde für diese Proben,
kein garantierter Wert für andere Sprache oder Effekte. Spielcode und
Banking konkurrieren mit den Audiodaten um den verfügbaren Platz.
Siehe [Sprach-Machbarkeit](../../info/gl6000sl_speech_lpc/TTS_MACHBARKEIT.md).

Die Firmware-NMI versorgt den Sprachchip während der Wiedergabe. Die
vorhandene TTS-Cart wartet allerdings in `speak()` aktiv auf das Ende. Für
das Spiel wäre eine getrennte Start-/Fortschritts-/Stop-Steuerung nötig,
damit der Spielablauf dazwischen weiterlaufen kann. Der Sprachpuffer muss
währenddessen gültig bleiben; Bankwechsel, Erkennung des tatsächlichen
Endes und Unterbrechung müssen geklärt werden. Die NMI beansprucht CPU-Zeit.
Gleichzeitige flüssige Simulation und Wiedergabe sind noch nicht gemessen.

Sprache und Effekte zunächst als gemeinsame, begrenzte Audio-Ausgabe planen:
Prioritäten und Überlappungen müssen geregelt werden; gleichzeitiges Mischen
ist nicht nachgewiesen. Eigene oder ausdrücklich passend lizenzierte
Aufnahmen verwenden. Sprache und Effekte sollen abschaltbar sein.

**Sicherheit:** Bei früheren Sprachversuchen wurden Knacksen und mögliche
Obertöne gemeldet; deren Ursache ist offen. Der Treiber warnt auch vor
möglichen Stromversorgungsproblemen. Neue Sprach- und Effektkombinationen
nicht ohne weitere Untersuchung und vorsichtige separate Hardwaretests als
sicher betrachten. Bei Knacken, Displayflackern oder Spannungseinbruch
sofort ausschalten und den Versuch nicht wiederholen.

## Netzwerk später, Architektur jetzt

Erste Version vollständig offline und ohne ESP. Spielzustand und
Regelberechnung von Eingabe, Anzeige und späterem Transport trennen:
Ein menschlicher, KI- oder künftig entfernter Spieler liefert jeweils
dieselben gültigkeitsgeprüften Spielaktionen. Keine Netzwerk- oder
ESP-Abhängigkeit in die lokale Spiellogik einbauen.

Später könnte ein ESP am Parallelport serielle Nachrichten in WLAN- bzw.
Internetverbindungen übersetzen. Die
[MegaCart-Erfahrungen](../../info/2026-12-07_megacart_update.md) berichten
über bestätigte bidirektionale Kommunikation bei 9600 Baud auf dem Gerät;
das ist **kein Nachweis für dieses Spiel, Dauerbetrieb oder Internetspiel**.
Die [Softserial-Hinweise](../../include/arch/gl6000sl/softserial.h) warnen,
dass ohne Interrupts Bytes verpasst werden können. Daher kleine Nachrichten
mit explizitem Empfangsfenster oder Handshake, Längenprüfung, Prüfsumme,
Bestätigung und Wiederholung vorsehen; niemals annehmen, dass gleichzeitiges
Zeichnen und ungebremster Empfang funktionieren.

Als spätere Strategie bietet sich ein autoritativer Host an: Er bestätigt
Aktionen und sendet Spielschritte bzw. Zustandsprüfwerte; bei Abweichung
wird angehalten und gegebenenfalls ein vollständiger Zustand übertragen.
Auch Zeitüberschreitung, Verbindungsabbruch und Wiederaufnahme müssen
definiert werden. Bei synchroner Simulation wären zusätzlich gleiche
Regelversionen, feste Aktionsreihenfolge und kontrollierter Zufall nötig.
WLAN ist nicht automatisch Internet-Erreichbarkeit: NAT, Firewall und
gegebenenfalls ein Relay müssen noch gelöst werden. Unbekannte Gegenstellen
erfordern außerdem Authentifizierung und verschlüsselte Verbindungen durch
geeignete etablierte Netzwerksoftware auf dem ESP bzw. Relay.

Spannungen, Pegelwandler, gemeinsame Masse und Rückspeisung vor jedem
Hardwareanschluss prüfen; siehe die
[Wemos-Hinweise](../../info/2026-11-29_wemos_basic_session.md). Keine neue
Netzwerkverdrahtung gilt durch dieses Konzept als getestet.

## Nächster sinnvoller Machbarkeitstest

1. Kleine 27C512-Testcart: Der Nutzer bestätigt, dass die Grafikdemo auf
   dem Gerät läuft und nicht flackert. Für die Mess-Cart meldet er nach
   vielen Eingaben einschließlich Sprache eine Stack-Schreibspur von
   74 Bytes. Damit ist der erste praktische Teststand erreicht; weder der
   tatsächliche Worst Case noch die elektrische Sicherheit der Sprachausgabe
   sind damit bewiesen.
2. Zustandsmodell, vereinfachte Produktion, Kampf und KI wurden im Host-
   und Z80-Modell getestet und als erste Spiel-Cart gebaut. Regeln und
   Balancing sind ausdrücklich vorläufig.
3. Ein vollständiges kurzes Spiel gegen die KI auf echter Hardware testen:
   Lesbarkeit, Bedienung, Reaktionszeit, Laufzeit pro Schritt und RAM-/ROM-
   Reserven dokumentieren. Erst danach Umfang und Zeitplan festlegen.
4. Erst nach einem funktionierenden Offline-Spiel den seriellen Austausch
   separat auf zwei Geräten erproben und dann WLAN/Internet angehen.

Ein konkreter Aufwand oder eine verlässliche Bild- bzw. Spielrate lässt sich
ohne diese Messungen nicht seriös zusagen.

### RAM- und Stack-Mess-Cart

[Mess-Cart für 27C512 herunterladen](dev_process/binaries/leaderlomania-stack-20261228-105004-677482Z.bin)
– 65.536 Bytes, SHA-256
`af2bcfca7ddde9ff52c8207c082db3e2325fe124bbc0766449a81625d8183143`.
Diese Variante enthält dieselbe Demo mit einem zusätzlichen Messbildschirm.
Der Nutzer meldete nach vielen Eingaben einschließlich Sprache eine
Schreibspur von 74 Bytes. Das ist kein garantierter Höchstwert; insbesondere
gilt er nicht automatisch für die später gebaute Spiel-Cart.

**Vorbereitung:** Wichtige Gerätedaten und den bisherigen OneROM-Inhalt
sichern. Bereits der Cart-Start verändert RAM und Bildschirm; auch der
Messbereich wird überschrieben. Firmwarebelegung und Bankaliasing sind auf
dem konkreten Gerät nicht vollständig nachgewiesen. Den OneROM als 27C512
programmieren; Cart nur bei ausgeschaltetem Gerät einsetzen oder entfernen.
Bei Hängenbleiben oder unerwartetem Verhalten ausschalten.

**Test ohne Sprache:**

1. Gerät mit der Mess-Cart starten. Wie in der normalen Demo mit den Pfeilen
   den Cursor bewegen, mit Enter verschiedene Land- und Wasserfelder und
   Truppen auswählen. `B`, `F` und `A` öffnen Menüs, `ESC` schließt sie.
   Mit `S` alle drei Geschwindigkeiten ausprobieren, mit Leertaste pausieren
   und fortsetzen.
2. `D` drücken. Der Messbildschirm zeigt `STACK SPUR AB: .... BYTE` und
   entweder `GRENZE NICHT ERREICHT` oder eine Warnung. **Den ganzen Bildschirm
   fotografieren oder Zahl und Meldung aufschreiben, bevor `OFF` gedrückt
   wird.** Mit `D` geht es zurück zur Demo; während der Messbildschirm offen
   ist, stehen Demo und Zähler still.
3. Optional weitere Aktionen ausführen und erneut `D` drücken. Das Muster
   wird dabei nicht zurückgesetzt. Erst ein Neustart beginnt eine neue
   Messung; `R` setzt nur den Demo-Zähler zurück.
4. Falls `WARNUNG: GRENZE ERREICHT!` erscheint, Wert fotografieren und mit
   `OFF` ausschalten. Dann keine verlässliche Reserve ableiten: Der Stack
   könnte benachbarte Daten bereits beschädigt haben.

**Optionaler separater Test mit Sprache:** Nach `OFF` und erneutem Start
den Test wiederholen. Nur wenn die Hinweise unter „Optionale Sprachproben“
beachtet werden und der Nutzer den Versuch durchführen möchte: `1` und `2`
einzeln abspielen, jeweils bis zum Ende warten und dabei auch andere
Demoaktionen ausprobieren. Anschließend `D` drücken und Wert und Meldung
fotografieren. `D` stoppt eine noch laufende Sprachprobe. Bei Knacken,
Flackern, Spannungseinbruch oder Hängen sofort ausschalten und den
Sprachversuch nicht wiederholen. Beide Fotos mit Angabe „ohne“ bzw. „mit
Sprache“ zurückmelden; falls ein Sprachfehler angezeigt wurde, auch diesen.

**Was gemessen wird:** Der Linker reserviert für diese Variante 768 Bytes
Stack innerhalb von `_DATA`. Beim Start werden ausschließlich diese
768 Bytes mit `A5` markiert; zunächst läuft der Start noch auf dem bisherigen
Stack bei `0xD000`. Danach beginnt der Stack am oberen Ende des reservierten
Bereichs und wächst nach unten. Für die verlinkte BIN liegt er bei
`0xC015–0xC314`, der anfängliche Stackpointer bei `0xC315`. `D` sucht die
tiefste veränderte Markierung und zeigt deren Abstand zum oberen Ende als
`STACK SPUR AB` in Bytes. Auch die Messfunktion selbst und auf dem gleichen
Stack ausgeführte Interrupt-/NMI-Routinen können Spuren hinterlassen.
Die Warnung erscheint, wenn die ersten 32 Bytes des Bereichs verändert sind.

Der Wert ist **nur eine beobachtete Schreibspur**, kein garantierter maximaler
Stackverbrauch: unbeschriebene Stackplätze und zufällig wieder `A5` geschriebene
Bytes können übersehen werden. Ein Interrupt während des Auslesens kann erst
bei einer späteren Abfrage sichtbar werden. Ein Überlauf kann Daten zerstören,
bevor eine Warnung sichtbar ist. Die Instrumentierung und der verschobene
Stack können das Verhalten gegenüber der normalen Cart ändern. Früheste
Startaktivität vor dem Stackwechsel, andere Firmware-RAM-Bereiche, andere
RAM-Banken und ungetestete Abläufe werden damit nicht vollständig vermessen.
Ein `GRENZE NICHT ERREICHT` beweist daher weder sichere freie RAM-Reserve noch
einen Worst Case.

Zum Einordnen: Die normale Cart hat laut Linkerkarte 222 Bytes `_DATA`;
ihre Stackspitze ist unbekannt. Die Mess-Cart reserviert insgesamt
990 Bytes `_DATA`, darin die 768 Stack-Bytes und 222 weitere Datenbytes.
Der Bildschirm benötigt zusätzlich 3.000 Bytes; Firmware und weitere
Speicherbelegungen sind darin nicht enthalten.

**Nachbauen und Modellprüfung:**

```sh
make -C examples/leaderlomania6000 stack-cart
```

Der Build prüft den reservierten Bereich, Anzeige, Warnschwelle, `D`/`OFF`,
eine synthetische NMI-Stackspur und die bestehenden Demo-Modelltests. Er
erzeugt eine zeitgestempelte 64-KiB-BIN und behält die drei neuesten
Mess-Cart-BINs separat von den normalen Testcart-BINs. Die simulierte NMI
ist nicht die echte Firmware-NMI; echtes Timing, Hardwareverhalten und
elektrische Sicherheit sind dadurch nicht verifiziert.
