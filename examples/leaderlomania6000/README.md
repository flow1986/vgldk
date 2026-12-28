# Leaderlomania 6000 – Testcart und Machbarkeitsprüfung

Stand: 28.12.2026. Die neue Wirtschaftsversion ist im Modell getestet,
**aber noch nicht auf dem Gerät**. Die ältere Grafikdemo lief laut Nutzer
flackerfrei; bei deren Mess-Cart wurden nach verschiedenen Eingaben
einschließlich Sprache 74 Bytes Stack-Schreibspur gemeldet. Das ist kein
garantierter Höchstwert und gilt nicht automatisch für diese Spiel-Cart.

## Spielbare 27C512-Prototyp-Cart

[Neue Spiel-Cart herunterladen](out/leaderlomania-game-20261228-131541-112041Z.bin)
– 65.536 Bytes, SHA-256
`224ff269b0503e64b532b03a77d90a7df8ad544c12ae5e35b8b62f4cf0f7faa4`.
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
2. In einem eigenen Feld zeigt `V` die **freien** Personen, `M` die
   Rohstoffarbeiter und das `F` links daneben die Forscher. In der Mitte
   stehen `R` für gewöhnlichen Rohstoff, `E` für seltenen Rohstoff und `F`
   für die Waffen-/Forschungsstufe 1–3. Oben zeigt `P` den laufenden
   Forschungsfortschritt und `T` die Simulationsschritte.
3. Jede Betätigung von `M` teilt eine freie Person den Rohstoffarbeitern zu;
   `N` nimmt eine zurück. `E` teilt einen Forscher zu, `W` nimmt einen
   zurück. `B` baut eine Mine. `F` startet ein Forschungsprojekt und `A`
   bewaffnet **eine** freie Person. `C` baut eine Fabrik, `L` ein Labor.
   `NICHT MOEGL` bedeutet, dass eine Voraussetzung fehlt. Die fünf
   Menükästchen rechts sind auch per Cursor/Enter bedienbar: Sie teilen
   jeweils einen Arbeiter bzw. Forscher zu, bauen eine Mine, starten die
   Forschung oder bewaffnen eine Person. Zurücknehmen, Fabrik und Labor
   erfolgen über die genannten Tasten.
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

**Erster Wirtschaftstest:** Pausieren, auf `1-1` mit `M` fünf Arbeiter und
mit `E` zwei Forscher zuweisen, dann `B` für die Mine drücken. Fortsetzen.
Wenn `R` mindestens 20 zeigt, `F` drücken: `P` steigt mit den Forschern;
nach Abschluss kehren sie zu `V` zurück. Bei mindestens 25 `R` und fünf
`E` mit `C` die Fabrik bauen; danach bewaffnet `A` eine Person mit einem
Speer. Für das Labor und die nächste Forschung wird weiteres `E` benötigt.
Die KI greift währenddessen an; bei Bedarf pausieren und mit `A` vorher
Verteidiger ausbilden. Vor `OFF` mit `D` die Stackanzeige fotografieren.

### Regeln dieser frühen Version

* Start pro Seite: Turm 100, 25 freie Personen, 25 `R`, 15 Keulen. Alle
  vier Schritte entstehen bei mindestens einer freien Person
  `1 + freie Personen / 20` neue freie Personen, abgerundet. Zugewiesene
  Personen beschleunigen das Wachstum nicht. Alle zwei Schritte erzeugt
  jeder Rohstoffarbeiter ein `R`. Eine Mine mit mindestens einem Arbeiter
  erzeugt zusätzlich alle vier Schritte ein `E`. Werte sind auf 99 je
  angezeigtem Bestand begrenzt; das Balancing ist eine Modellannahme.
* Gebäude entstehen sofort: Mine 15 `R`, Fabrik 25 `R` + 5 `E`, Labor
  20 `R` + 5 `E`. Forschung kostet je Projekt 20 `R`; das zweite Projekt
  braucht zusätzlich Labor und 5 `E`. Ein Forscher liefert pro Schritt
  einen von 20 benötigten Punkten. `P` zeigt währenddessen 01–20 und sonst
  00; nach Abschluss kehren Forscher zurück, soweit bei `V` Platz ist.
  Forschungsstände und Vorräte sind sektorlokal.
* `A` bildet je eine Keule, einen Speer oder einen Bogen passend zur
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

Der Build belegt laut Linkerkarte 16.350 Bytes Code ab `0x8020`; bis
`0xC000` bleiben nur **2 Bytes**. Die drei weiteren 16-KiB-Banken benötigen
weiterhin Bankwechsel. `_DATA` belegt 1.330 Bytes inklusive
768 Bytes reserviertem Mess-Stack; der Bildschirm benötigt zusätzlich
3.000 Bytes. Die Messung unter `D` zeigt nur veränderte Stack-Markierungen,
keine garantierte freie Reserve oder vollständige Firmwarebelegung. Der
Bereich und seine Grenzen sind unter „RAM- und Stack-Mess-Cart“ erklärt;
bei `WARNUNG: GRENZE ERREICHT!` ausschalten und Ergebnis mitteilen.

Host-Regeltests sowie 13 Z80-Spieltests und sechs Stacktests bestanden.
Sie prüfen unter anderem Wachstum, Arbeitszuweisung, Forschung,
Gebäudevoraussetzungen, unterschiedliche Burgbaugeschwindigkeiten, Tasten,
Kampf, eine komplette Partie und den Vergleich der KI-Partie mit dem
Hostmodell. Der Spielbildschirm wird während der Simulation bereichsweise
aktualisiert. Flüssigkeit und Flackerfreiheit bleiben am Gerät zu prüfen.

Nachbauen: `make -C examples/leaderlomania6000 game-cart` mit SDCC/SDAS,
einem C-Hostcompiler, Python 3 und `z80==1.2.0`. Es entstehen
zeitgestempelte BINs; je Cart-Variante bleiben die drei neuesten erhalten.

## Bisherige Grafik-/Bedienungs-Testcart

[27C512-Testcart herunterladen](out/leaderlomania-test-20261228-002938-148688Z.bin)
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

[Mess-Cart für 27C512 herunterladen](out/leaderlomania-stack-20261228-105004-677482Z.bin)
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
