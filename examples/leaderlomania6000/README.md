# Leaderlomania 6000 – Testcart und Machbarkeitsprüfung

Stand: 27.12.2026. **Erste Grafik-/Bedienungs-Testcart; noch kein Spiel
und kein Hardwaretest dieser Cart.**

## Erste Testcart

[27C512-Testcart herunterladen](out/leaderlomania-test-20261227-225747-108480Z.bin)
– 65.536 Bytes, SHA-256
`e616322cbcc6d605808395ee6311ecf494f4b605b67acd022ad1ba4df542dbfe`.
Das Image enthält Code und Daten nur in der ersten 16-KiB-Bank. Zum Flashen
OneROM auf **27C512** stellen; Cartridge nur bei ausgeschaltetem Gerät
einsetzen oder entfernen. Vorher vorhandenen OneROM-Inhalt und wichtige
Gerätedaten sichern; der Cartridge-Start benutzt Arbeits- und Bildschirm-RAM.

Der Bildschirm zeigt eine 4×4-Beispielkarte mit vier Partei-Symbolen,
vier 16×16-Gebäude, je zwölf 8×8-Beispieltrupps mit Zahlen sowie ein Menü
in 4×6-Schrift. Die Gebäude, Trupps und Werte sind nur Darstellung – es
gibt noch keine Wirtschaft, Forschung, Kämpfe, KI oder Netzwerk. Die
Sektoransicht ändert sich bei der Auswahl noch nicht.

| Taste | Funktion |
|---|---|
| Pfeile | Cursor bewegen; längeres Halten wiederholt die Bewegung |
| Enter | Kartenfeld oder rechten Menüeintrag unter dem Cursor auswählen |
| B / F / A | Beispielmenü Bau / Forschung / Armee öffnen |
| ESC | Zuerst laufende Sprachprobe stoppen, sonst Menü schließen |
| S | Testgeschwindigkeit 1 → 2 → 3 → 1 |
| Leertaste | Testzähler anhalten / fortsetzen |
| R | Testzähler und dessen internen Teilzähler zurücksetzen |
| 1 / 2 | Thorsten-Laut `A` / `F` manuell starten |
| OFF | Sprachprobe stoppen und Gerät ausschalten |

### Geschwindigkeit einschätzen

`T:0000` zählt Testschritte bis 9999 und beginnt danach wieder bei 0000.
Bei laufendem Zähler `R` drücken, 10 Sekunden mit einer externen Stoppuhr
messen und den angezeigten Wert durch 10 teilen: Das ergibt **Testschritte
pro Sekunde**. Für alle drei `S`-Stufen und gegebenenfalls bei Bewegung des
Cursors wiederholen. Die Zählung ist CPU- und hardwareabhängig; die
Stufenwerte sind keine kalibrierten Zeitangaben.

**Das ist kein FPS-Zähler und kein Benchmark des fertigen Spiels.** Die
Testschritte enthalten noch keine Spielsimulation, und der Bildschirm wird
nicht bei jedem Schritt vollständig neu gezeichnet. Der Zähler hilft nur,
die Testcart und spätere Builds unter denselben Bedingungen zu vergleichen.

### Optionale Sprachproben

`1` und `2` spielen einzeln den Vokal `A` und Konsonanten `F` aus den
[neu geschnittenen Thorsten-WAVs](../tts_gl6000sl/custom_cut/) ab; die
vorcodierten Daten stammen aus dem
[gesicherten LPC-Header](../../chat-sicherung/tts_units_custom_cut_20261227.h).
Es sind **keine** vollständigen Kampfrufe wie „arg“ oder „ugh“. Die Samples
starten nie automatisch. Wenn der Sprachkanal belegt oder nicht bereit ist,
wird ein Fehler angezeigt. Laufende Ausgabe nicht mit einer zweiten Probe
überlagern. Während des Tests laufen Eingabe und Testzähler im Modell weiter.
Das zeigt weder das NMI-Timing noch das Verhalten des echten Sprachchips.

Bei früheren Versuchen gab es Knacksen und mögliche Obertöne; die Ursache ist
offen. **Auch diese Kombination ist nicht als elektrisch sicher bestätigt.**
Die Grafik kann ohne Sprachausgabe getestet werden. Bei ungewöhnlichem
Knacken, Displayflackern, Spannungseinbruch oder Hängen sofort ausschalten
und den Versuch nicht wiederholen.

### Bauen und prüfen

Benötigt werden SDCC/SDAS, Make und Python 3 mit `z80==1.2.0`:

```sh
make -C examples/leaderlomania6000 cart
```

Der Build prüft Linkergrenzen, 64-KiB-Format, Tastaturmatrix, Cursor,
Parteizeichen, Menüs, Zähler und beide LPC-Streams im Z80-Modell. Die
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
  zusätzliche Parteien gesondert sichtbar machen. Die Darstellung für
  mehrere anwesende Parteien muss noch erprobt werden.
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

1. Kleine 27C512-Testcart: Raster, Cursor, Statuszeile und Eingaben inklusive
   OFF; Speicherbelegung und flackerfreie Teilaktualisierung messen.
2. Zustandsmodell, Produktion, Kampf und einfache KI zunächst mit
   reproduzierbaren Hosttests prüfen, anschließend auf den Z80 übertragen.
3. Ein vollständiges kurzes Spiel gegen die KI auf echter Hardware testen:
   Lesbarkeit, Bedienung, Reaktionszeit, Laufzeit pro Schritt und RAM-/ROM-
   Reserven dokumentieren. Erst danach Umfang und Zeitplan festlegen.
4. Erst nach einem funktionierenden Offline-Spiel den seriellen Austausch
   separat auf zwei Geräten erproben und dann WLAN/Internet angehen.

Ein konkreter Aufwand oder eine verlässliche Bild- bzw. Spielrate lässt sich
ohne diese Messungen nicht seriös zusagen.
