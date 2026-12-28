# Leaderlomania – Gespräch und Fortsetzungsstand

Stand unmittelbar vor dem Push vom 28.12.2026. Diese Datei ergänzt die
[vorherige Sicherung](2026-12-27-leaderlomania.md), ohne sie zu überschreiben.
Aus dem gelöschten Codespace ist der nicht gesicherte Verlauf weiterhin nicht
verfügbar. Teile des laufenden Chats wurden zusammengefasst oder ausgelassen;
insbesondere fehlen zu mehreren unten wiedergegebenen Nutzerbeiträgen die
zugehörigen Assistentenantworten. Fehlende Beiträge sind nicht rekonstruiert.

## Fortsetzungsstand

* Das [Projekt](../examples/leaderlomania6000/) enthält eine Grafik- und
  Bedienungs-Testcart, noch kein spielbares Strategiespiel. Wirtschaft, KI,
  Kampf, Maus und Netzwerk fehlen.
* Die neue
  [27C512-Testcart](../examples/leaderlomania6000/out/leaderlomania-test-20261228-002124-118397Z.bin)
  ist 65.536 Bytes groß; SHA-256:
  `72259665e6edad9f9b2a352db21c1b503af0a94da4ab6988e821d9b970fb954e`.
  Sie ist im Z80-Modell geprüft, aber noch nicht auf dem Gerät getestet.
  Pro Cart bleiben nur die drei neuesten zeitgestempelten BINs erhalten.
* Die Beispielinsel hat höchstens 4×4 Felder, ein eingeschlossenes
  Wasserloch und auswählbare Wasserfelder. Vier getrennte blinkende Marker
  stehen für anwesende Parteien.
* Bis zu neun Truppentypen je Seite haben unterschiedliche 8×8-Symbole.
  Der 4×6-Anfangsbuchstabe steht davor, zwei Pixelspalten trennen ihn vom
  Symbol; Buchstabe und Summe sind einen Pixel tiefer gesetzt. Ein Klick
  zeigt den Platzhalternamen unten rechts. Nur vorhandene Typen erscheinen.
  Bis zu drei Partei-Symbole teilen sich eine Summe; vorgesehen sind
  höchstens 99 Truppen je Charakter und Typ, also höchstens 297 insgesamt.
  Die Demo hält dies ein; spätere Spielmechanik muss die Grenze durchsetzen.
* Gebäude mit Zustand null verschwinden. Jedes Gebäude lässt in seiner Mitte
  8×8 Pixel für einen späteren Verteidiger frei; Gebäudeverteidigung ist
  noch nicht implementiert.
* `S` wechselt weiterhin die drei Testgeschwindigkeiten. Der rücksetzbare
  `T`-Zähler misst Testschritte, keine FPS. Der gesonderte Tempo-Menüknopf
  wurde entfernt; Hotkeys werden im Menü geklammert.
* Die manuellen Thorsten-Lautproben `1` und `2` sind keine Kampfsimulation.
  Frühere Sprachtests zeigten teilweise Knacksen; das elektrische Verhalten
  dieser Cart ist ungeprüft. Sicherheitshinweise in der Projektanleitung
  beachten.
* Build: `make -C examples/leaderlomania6000 cart`; benötigt SDCC, SDAS,
  Python 3 und `z80==1.2.0`. Der letzte Build bestand mit 23 Modelltests.
  Die Tests ersetzen keinen Geräte- oder Hörtest.

## Zugängliche Nutzerbeiträge seit der vorherigen Sicherung

### Nutzer

ok, einpaar anmerkungen dazu:
es wäre noch gut zu wissen auf welchem kartenfeld man gerade ist, koordinaten dazu irgendwo im oberen bereich einblenden (statt feld 1-feld 16, lieber feld 1-1 für pben links und 1-4 für oben rechts usw) udn vielleicht auf der karte das feld invertieren oder einkreisen?bei der karte fehlen mir der ganz rechte und der untere strich, so sieht es merkwürdig aus. die gebäude sollten mindestens 1 (oder 2 pixel, also 1pixel pro gebäude) abstand zueinander haben.
bei srpahausgabe flackert der bildshirm kurz, bzw läd neu?
dann brauchen wir auf der karte auch noch die möglichkeit zu sehen, ob gerade truppen auf dem feld sind? vielleicht ein 1-4 pixel großer punkt der blinkt, oder sich leicht hin und her bewegt? menu finde ich gut. vielicht lassen sich die einzelen wörter im menu noch umranden oder in eine art tabelle packen ? dann wird das noch übersichtlicher. und ein rahmen um den bildschirmteil mit einheiten und gebäuden würde auch noch zur lesbarkeit beitragen

### Nutzer

sprache flackert nicht mehr. generle läuft das spiel recht langsam. hast du das begrenzt oder sind wir schon am ende der geschwindikeit angekommen. menu und rahmen sehen viel besser aus, (wenn man einen menupnkt anklickt sollte auch das dann erscheindene menu die rahmen haben)
die punkte für die simulierte truppenbewegung sind zu klein und flackern zu langsam. mach die 2x2 pixel groß. egal falls die dann teile vom charaktersymbol überdecken
die buchstaben tmfl unter den gebäuden sollen die namen der gebäude darstellen?
dass kann weg. wir versuchen die gebäude so zu bauen, das klar ist, was was ist.
um die gebäude wäre eine gepunktete (eventuell zigzag) line noch schön um das terrainfeld zu  symbolisieren? vielicht zigzag wenn wasser im terrain daneben ist und gepunktet wenn ein anderes inselfeld daneben ist?

### Nutzer

die truppenmarker können gerne noch größer werden: 1/4 des kartenfeldes => wir haben später ja auch mal von 2,3 oder 4 verschiedenen chrakteren truppen am feld, dann könnte jedes viertel des feldes für einen charakter stehen.
die gebäude kannst du gerne noch oben und unten ausseinander ziehen, dann kann man da drüber auch pro gebäude noch gut eine anzeige von 100-0 machen wie stark das gebäude getroffen ist.
im orginalspiel kann man in ein gebäude auch noch abwehr einheiten setzten. ich weiß nicht, ob sich das hier so gut implementieren lässt, oder ob wir nur auf angriffs truppen gehen sollen?

### Nutzer

falls möglich darf das blinken noch schneller sein.
dann hab ich mal überlegt das wir nur 3 angriffs einheiten pro epoche machen, was bei 3 möglichen epochen nur noch 9 statt 12 angriffstypen pro feld ergibt => somit hätten wir mehr platz am bildschirm. wir haben nähmlich noch was wichtiges vergessen: es sind ja nicht immer alle 4x4 felder der karte auch ein inselfeld..
möglichkeit 1 karte größer zeichen um die inselfelder noch einzeichnen zu könne, oder möglichkeit 2 (die gefällt mir besser) von dem 4x4 raster nur die rahmen zeichnen, die auch ein inselfeld haben? und auf der hauptansicht ist der unterschied zwischen wasserkante und inselkante noch nicht klar genug erkennbar. mach die wasserkante durcgehende line, und die inselkante (angrenzende insel) gepunktet mit 2 pixel abstand

### Nutzer

so wie die insel jetzt auf der karte gezeichnet wird ist es nicht möglich ein "loch" in der insell auf der karte darzustellen. ideen? aktuell kann ich auch ein nicht gezeichnetes inselfeld anklicken, das entweder raus nehmen oder in der hauptansicht dann die gebäude und inselsluette rausnehmen, das klar ist, dass das keininselfeld ist. mach das was einfacher und sinnvoller zum implemntieren ist. dann haben wir noch einen großen denkfehler, es können zwar nur 9 einheiten pro typ angreifen, aber es können ja 3 angreifer und 1 (oder 2 oder 3 bei bündnissen) verteidiger sein. sprich wir müssen die ansicht so umbauen, dass pro einheitentyp bis zu 3 zahlen und 3 symbole platz haben. wenn ein gebäude auf 0 ist muss es verschwinden. und es sollen nur die einheiten angzeigt werden die tatsächlich im spiel sind, also wenn eine einheit 0 einheiten seines typs auf dem feld hat, dann muss die ganze einheit nicht angezeigt werden

### Nutzer

es müssen sogar nur 3 symbole und 1 nummer angezeigt werden. die nummer ist einfach die summer der 2 oder 3 angreifer. das reicht ja

### Assistent

Wasserloch, Wasserauswahl, Gruppensummen und verschwindende Einheiten/Gebäude
wurden umgesetzt. 21 Modelltests bestanden; die Daten waren weiterhin Demo
und ein Gerätetest stand aus. Die damalige BIN wurde inzwischen entsprechend
der Aufbewahrungsregel entfernt.

### Nutzer

wenn ich eine einheit anklicke, muss der name der einheit angezeigt werden .s tempo im menu kannst du raus nehmen und klammere alle hotkeybuchtaben im menu und unten das s ein, damit klar ist das das hotkeys sind. die truppenanzeige gefällt mir sehr gut so. gut wäre noch der anfangsbuchstabe des einheiten namens, falls die sprites doch manchmal zu klein sind um sie eindeutig zu unterscheiden hat man so noch einen guten anhaltspunkt.
geht es auf der karte noch das bei den 4 blinkenden feldern ein pixel leer dazwischen ist? das würde die lesbarkeit noch erhöhen.
die zahl der truppenstärke auf beiden seiten noch etwas nach links rücken, aktuell kleben die zahlen so am rand das sie nicht ganz so gut lesbar sind.
die zahlen bei den gebäuden jeweils noch etwas tiefer/näher zu den gebäuden, das die zuordnung klar wird. gebäude so designen, das genau in der mitte jedes gebäude platz ist für ein verteidiger sprite.
truppenstärke ist auf 99 pro charakter begrenzt, sprich selbst bei 3 angreifen wird die zahl nie über 3 stellen hinaus kommen

### Assistent

Einheit anklicken: Der Demo-Name erscheint unten. Anzeige, Hotkeys,
Kartenmarker und Gebäude wurden angepasst. 23 Modelltests bestanden;
Gerätetest stand aus. Die 99er-Grenze galt für die Demodaten; die spätere
Spielmechanik muss sie noch durchsetzen.

### Nutzer

sehr schön. letzte änderungen für diese sitzung:
die einheitenbuchstaben vor das einheitensprite stellen. und baue gleich unterschiedliche einheiten sprites um rauszufinden ob das gut erkennbar ist. die einheitensprites müssen nicht unbedingt einen menschen symbolisieren, sondern ein pico der waffe reicht auch und ist visuell vermutlich klarer zu deuten.

### Assistent

Die Buchstaben stehen vor neun unterschiedlichen Einheitensymbolen.
23 Modelltests bestanden; die Erkennbarkeit am Gerät ist noch zu testen.

### Nutzer

die einheitennamen und die symbole "kleben" aneinander, bitte noch 1 pixel abstand. und die schrift ist 4x6 und die symbole 8x8? das sieht merkwürdig aus. entweder größere schrift (gibts 4x8?) oder die 4x6 schrift einfach im verhältniss zu den 8x8 symbol sprites 1 pixel tiefer zeichen, dann sieht das schöner aus.

pushe dann noch alles
