# Leaderlomania – Gespräch und Fortsetzungsstand

Stand unmittelbar vor dem Push vom 27.12.2026. Diese Datei ergänzt die
[frühere Sicherung](2026-12-27.md), ohne sie zu überschreiben. Der Verlauf
des gelöschten Codespaces ist nicht verfügbar. Die im Gespräch gezeigten
Bilder sind hier nicht mitgesichert; ihre Gestaltung wird unten beschrieben.
Der Gesprächsverlauf enthält Nutzerbeiträge und abschließende Antworten;
Zwischenmeldungen sind nur teilweise enthalten.

## Fortsetzungsstand

* Das [Projekt](../examples/leaderlomania6000/) enthält ein Konzept und eine
  erste 27C512-Grafik-/Bedienungs-Testcart. Noch kein vollständiges Spiel,
  keine Wirtschaft, keine KI und kein Netzwerk.
* Die
  [Test-BIN](../examples/leaderlomania6000/out/leaderlomania-test-20261227-225747-108480Z.bin)
  ist 65.536 Bytes groß; SHA-256:
  `e616322cbcc6d605808395ee6311ecf494f4b605b67acd022ad1ba4df542dbfe`.
  Sie wurde im Z80-Modell geprüft, nicht auf dem Gerät.
* `T` zählt rücksetzbare Testschritte, keine Bilder pro Sekunde und keine
  vollständige Spielsimulation. Mit externer Stoppuhr vergleichen.
* `1` und `2` spielen manuell die LPC-Laute `A` und `F` aus den neuen
  Thorsten-Schnitten ab. Es sind keine vollständigen Kampfrufe. Die Laute
  dieser Cart sind nicht hardwaregetestet; frühere Sprachtests zeigten
  teilweise Knacksen. Hinweise in der Projektanleitung beachten.
* Ziel: maximal 4×4 Sektoren, vier Parteien, Echtzeit mit drei
  Geschwindigkeiten, lokale KI, später optional ESP-Netzwerk und Maus.
  Regeln und Ressourcen möglichst am Vorbild orientieren, mit eigenem Code
  und eigenen bzw. passend lizenzierten Grafiken und Audiodaten.
* Lokaler Build: `make -C examples/leaderlomania6000 cart`; benötigt SDCC,
  SDAS, Python 3 und `z80==1.2.0`. Der Testlauf bestand mit sechs Tests.

## Zugänglicher Gesprächsverlauf

### Nutzer

neues projet:
lege einen ordner in examples an: leaderlomania6000:

schau dir diese beiden quellen an:
https://gigalomania.sourceforge.net/
https://github.com/fabiao/gigalomania

hälst du es für möglich das spiel mit einfacher grafik auf dem 6000er nachzubauen?
mit netzwerk multiplayer über esp paralellport seriell(local im wifi und über das internet) und lokalen "KI" Gegnern?
Netzwerk erstmal hinten anstellen, nur schon für spätere versionen mit einplanen. lokale "ki" ist erstmal ausreichend.

erstmal nur machbarkeit prüfen

### Assistent

**Ja – als deutlich vereinfachtes Strategiespiel mit lokaler KI ist es
voraussichtlich machbar.** Ein direkter Port des Originals wäre zu
aufwendig. WLAN und Internet sind für später eingeplant, aber noch ungeprüft.

Die Einschätzung liegt in der
[README.md](../examples/leaderlomania6000/README.md). Noch offen sind
insbesondere Speicherbedarf, Bedienbarkeit und Geschwindigkeit auf echter
Hardware.

### Nutzer

[Eine angehängte Skizze des Bildschirms, nicht mitgesichert.]

hier mal grob eine skizze vom bildschirm.
die grafik ist noch zu detailiert, aber statt dem top down view erscheint mir ein einfaches 2d bild dafür sinvoller? sag deine meinung dazu. dazu müsste man nur das gelände zeichen, sprites für die gebäude je epoche und sprites für die verschiedenen einheiten machen?

frage ist noch wie sich einheiten bei einem monochrom display unterscheiden können (farben für freund und feind gehen ja nicht)
alternativ, jede einheit nur einmal zeichnen und eine Zahl für anzahl und ein symbol oder buchstabe daneben für freund feind?

### Assistent

Ja, ich finde die **Seitenansicht für den ausgewählten Sektor** passender:
Sie vermittelt mehr vom Spiel als eine reine Draufsicht. Die kleine Karte
oben links würde ich trotzdem behalten, um zwischen Sektoren zu wechseln.

Für die Darstellung bräuchten wir im Wesentlichen Gelände, Gebäudesprites
und Einheitensprites – dazu noch Zahlen, Statusanzeigen und die
Bedienmenüs. Gebäude könnten je Epoche unterschiedlich aussehen; für den
Anfang reichen wenige Varianten.

Deine Idee mit **einer Figur pro Trupp und einer Zahl** gefällt mir besonders:

```text
  E:12        [BURG]        G:8
  eigene                    Gegner
```

Bei mehreren Gegnern könnten `A`, `B`, `C` die Parteien kennzeichnen.
Zusätzlich könnten eigene und gegnerische Figuren unterschiedlich gefüllt
oder gerahmt sein – die Buchstaben bleiben zur eindeutigen Erkennung
sichtbar. So müssen nicht 20 einzelne Figuren animiert werden.

Die Skizze ist allerdings deutlich größer und detaillierter als die echten
**240 × 100 Pixel**. Karte und Menü müssten wir daher stark vereinfachen,
eventuell mit umschaltbaren Menüs. Ich würde zuerst einen statischen
Beispielbildschirm in echter Auflösung testen, bevor wir viele Sprites
zeichnen.

### Nutzer

kannst du eine skizze erzeugen wie das aussehen könnte?

### Assistent

Eine Konzeptskizze – noch keine pixelgenaue 240×100-Darstellung.

[Die erzeugte Skizze mit Karte, Burg, zwei Trupps und Menü ist hier nicht
mitgesichert.]

### Nutzer

ok, gefällt mir schonml recht gut. aber das spielfeld mit grafiken müsste vermutlich kleiner werden, damit mehr menu zu sehen ist? bei 4 einheiten typen pro epoche können ja 4-12 einheitentypen pro seite angezeigt werden müssen (wenn man davon ausgeht, das die einzelnen felder auf der karte maximal 3 epochen auseinander liegen können?) mit zahlen und buchstaben drüber sollten die einheiten sprites 8x8 oder 12x12 nicht überschreiten denke ich

### Assistent

Ja, das erscheint mir sinnvoll. **8×8 Pixel pro Einheit** wäre ein guter
Ausgangspunkt; 12×12 nur dort, wo die Unterscheidung sonst zu schwer fällt.

Für den schlimmsten Fall mit **12 Einheitentypen je Seite** könnte man die
Trupps in je einem Raster von 4×3 darstellen:

```text
   EIGENE             SEKTOR             GEGNER      MENÜ
 [4×3 Trupps]         Burgbild         [4×3 Trupps]  BAU
  Sprite+Zahl                          Sprite+Zahl   FORSCH.
                                                     ARMEE
```

Die Überschriften **EIGENE** und **GEGNER** sparen Buchstaben über jedem
Sprite. Pro Einheitstyp steht darunter nur die Anzahl; nicht vorhandene
Typen bleiben leer. Die Minikarte könnte oben über einem Teil der Ansicht
liegen.

So bleibt die Seitenansicht erhalten, aber sie ist eher eine **Sektorgrafik**
als ein großes Schlachtfeld. Ob Zahlen und 8×8-Sprites auf dem echten
Display gut erkennbar sind, müssten wir mit einer **pixelgenauen
240×100-Skizze** prüfen.

### Nutzer

das burgbild ist zu groß, in späteren epochen müssen ja noch mehr gebäude angezeigt werden. vielleicht machen wir die einheiten zur erkennung einfach 2d side (so wie jetzt) und die gebäude 2d top down? dann könnten sich gebäude mit 16x16 pixeln realisieren lassen? und maximal sind es 4 gebäude pro terrain feld wenn ichs richtig im kopf habe.

das ganze spiel beruht auf dem spiel megalomania (da kannst du ja online nochmal nachforschugen anstellen, damit du siehst worauf es raus laufen soll)

rundenbassiert finde ich nicht so gut, es soll schon wie ein sehr frühes rts spiel sein kann aber verstehen das die resourcen knapp sind und das eventuell nicht zu verwirklichen ist

### Assistent

Ja, die Mischung gefällt mir: **Gebäude als 16×16-Draufsicht-Symbole**,
Einheiten weiterhin klein von der Seite. Das spart Platz, auch wenn die
Perspektiven bewusst gemischt sind. Vier monochrome 16×16-Grafiken brauchen
unverpackt nur 128 Bytes Bilddaten – ohne zusätzliche Masken oder Varianten.

Deine Erinnerung stimmt für **Gigalomania**: Der
[Quellcode](https://github.com/fabiao/gigalomania/blob/master/common.h) nennt
vier Gebäudetypen pro Sektor: Turm, Mine, Fabrik und Forschungslabor. Bei
den Epochen eine kleine Korrektur: Laut
[Anleitung](https://gigalomania.sourceforge.net/) kann eine Insel von ihrer
Startepoche aus **drei Epochen weiter** forschen – also insgesamt vier
Epochen einschließlich der Startepoche. Wie viele verschiedene Truppentypen
gleichzeitig erscheinen können, müssten wir für unser eigenes Regelwerk
festlegen.

**Echtzeit halte ich weiterhin für einen sinnvollen Versuch** – ich nehme
den Rundenvorschlag zurück. Das Spiel könnte auch außerhalb des angezeigten
Sektors regelmäßig kleine Simulationsschritte ausführen, während nur
geänderte Bildschirmbereiche neu gezeichnet werden. Eine regelbasierte KI
muss nicht bei jedem Schritt alles neu bewerten. Eine Pause und verschiedene
Geschwindigkeiten wären hilfreich; ob das flüssig genug läuft, muss ein
Prototyp auf dem 6000er zeigen.

### Nutzer

im orgeinal gabs auch noch die möglichkeit die spielgeschwindikeit in 3 stufen einzustellen, das will ich auch übernehmen. und bei den einheiten fände ich es gut wenn wir 4 symbole definieren (für die 4 möglichen charaaktere) diese kann man auch auf der karte verwenden um zu wissen wer welches terrain feld besetzt hat. sollte ja mit 4x4 oder 5x5 sprites lösbar sein? schriftgröße der zahlen müsste vermutlich etwas kleiner sein als die bisherigen tts und mega cart usw schriftgrößen

### Assistent

Ja, **vier 5×5-Symbole** halte ich für einen guten Ausgangspunkt; 4×4 könnte
knapp werden. Auf umkämpften Feldern sollten Besitzer und anwesende Gegner
getrennt erkennbar sein.

TTS und MegaCart nutzen 6×8-Schrift; 4×6 und 4×7 sind bereits vorhanden.
Welche auf dem Gerät lesbar ist, müssen wir testen. Drei
Echtzeit-Geschwindigkeiten und die Symbole sind im
[Konzept](../examples/leaderlomania6000/README.md) festgehalten.

### Nutzer

4x6 ist gerade noch lesbar, hatten wir glaub auch schon in einer cart.

### Assistent

Gut, dann nehmen wir **4×6 als Untergrenze** und verwenden größere Schrift,
wo genug Platz ist. Im [Konzept](../examples/leaderlomania6000/README.md)
notiert.

### Nutzer

wenn wir interne maus und externe maus genau untersucht haben will ich neben tastatursteuerung mit eingien hotkeys und pfeiltasten auch ne maussteuerung implementieren (vielleicht können wir es jetzt schon so bauen, dass die pfeiltasten einen cursor/pfeil bewegen?, dann haben wir später nicht mehr so viel arbeit)

### Assistent

Ja, das ist sinnvoll: zunächst einen **Cursor mit Pfeiltasten und Enter**,
dazu Hotkeys. Später können Mausbewegungen und Klicks dieselben
Auswahlfunktionen nutzen.

Ich habe das im [Konzept](../examples/leaderlomania6000/README.md)
vorgemerkt. Die Maussteuerung selbst bleibt offen, bis interne und externe
Maus untersucht sind.

### Nutzer

brauchst du noch mehr infos oder kontext um eine erste testcart zu bauen?

### Assistent

Nein, für eine **erste Testcart** reicht der Kontext. Ich würde sie für
27C512 bauen mit:

* Karte, vier Partei-Symbolen und bis zu vier 16×16-Gebäuden
* Beispieltrupps mit Anzahl und 4×6-Schrift
* Pfeil-Cursor, Enter, Hotkeys und drei Geschwindigkeitsstufen

Zunächst als Bedienungs- und Grafiktest, noch ohne vollständiges Spiel, KI
oder Netzwerk. Damit können wir Lesbarkeit und Steuerung am Gerät prüfen.

### Nutzer

kartengröße maximal 4x4 terrains reicht.versuche so viel wie möglich der logik und resourcen usw vom orginal zu übernehmen

### Assistent

Notiert: **maximal 4×4 Sektoren**. Regeln und Ressourcen sollen möglichst
nah am Original bleiben; nötige Vereinfachungen dokumentieren wir. Die
Vorbildmechaniken stehen jetzt im
[Konzept](../examples/leaderlomania6000/README.md).

Die erste Testcart bleibt zunächst ein Grafik- und Bedienungstest, kein
vollständiges Spiel.

### Nutzer

wenn man im menu unterwegs ist kann das auch teile vom spielfeld verdecken wenn es sein muss um die lesbarkeit im menu zu erhöhen. thema resourcen: ausgeschriebener test oder auch eigene symbole? nachdem neben den resourchen usw oft zahlen stehen müssen, sollten die symbole gleich groß sein wie die verwendete schriftgröße

### Assistent

Ich würde **beides kombinieren**: Im Spiel kleine Ressourcensymbole mit
Zahl daneben; im Menü beim Auswählen zusätzlich den ausgeschriebenen Namen.
So bleibt die Anzeige kompakt, ohne dass man sich alle Symbole merken muss.

Bei 4×6-Schrift wären auch die Symbole zunächst **4×6 Pixel**. Ob sie sich
gut genug unterscheiden, testen wir auf dem Gerät. Menüs dürfen die
Spielfläche überdecken; danach wird der aktuelle Spielzustand neu gezeichnet.
Im [Konzept](../examples/leaderlomania6000/README.md) notiert.

### Nutzer

das orginal war für seine sprachausgabe auf dem megadrive berühmt. "we can force a tec level" oder so ähnlich. wären ein paar sprachausgaben und vielleich kampf sounds(via sprachausgabe) auch noch realistisch? oder blokiert die laufende sprachausgabe dem game loop?

### Assistent

Ja, **ein paar kurze Ansagen und Kampfeffekte erscheinen realistisch**. Die
bisherige TTS-Cart wartet zwar während der Wiedergabe; der Sprachchip wird
aber über die Firmware-NMI versorgt. Eine anders aufgebaute Steuerung könnte
das Spiel dazwischen weiterlaufen lassen – wie viel Rechenzeit übrig bleibt,
müssen wir messen.

Ich würde vorcodierte ganze Ansagen statt zusammengesetzter TTS verwenden und
Sprache und Effekte zunächst nicht gleichzeitig abspielen. Die Option ist im
[Konzept](../examples/leaderlomania6000/README.md) vorgemerkt.

**Wichtig:** Frühere Versuche zeigten teilweise Knacksen; dessen Ursache ist
noch offen. Neue Sounds sind deshalb nicht automatisch sicher und brauchen
separate Tests.

### Nutzer

die kampf sounds machen wir auch über den speech chip, dann haben wir kein sound prblem. da reichen ein paar einfache laute: arg, ugh oder so.
die stimmen dazu holen wir und von thorsten wie früher schonmal

baue jetzt eine erste test cart die auch wenn möglich schon 1-2 sprach sounds drinn hat. pushe dann alles

### Assistent

Ich baue zuerst die vereinbarte Grafik- und Bedienungs-Testcart. Für die
Sprachprobe prüfe ich die Wiederverwendung vorhandener Thorsten-Daten.

### Nutzer

dann nimm als kampf sounds erstmal ein konsonanten und ein vokal, das reicht

### Assistent

Für die beiden Klangproben verwende ich einen Vokal und einen Konsonanten
aus deinen bereits geschnittenen Thorsten-Lauten. Sie werden nur auf
Tastendruck abgespielt, nicht automatisch im Kampf.

### Nutzer

baue villeicht noch einen fps counter oder was anderes ein damit ich ein feedback über die gamegeschwindikeit bekommen und einschätzen kann ob das flüssig genug läuft

### Assistent

Ich ergänze einen rücksetzbaren Schrittzähler statt eines geschätzten
FPS-Werts. Er zählt Testschritte, keine Bilder pro Sekunde oder Schritte
einer bereits existierenden vollständigen Spielsimulation.

Die Testcart zeigt inzwischen die 4×4-Karte, Gebäude, Truppgruppen und den
Schrittzähler. Die beiden Thorsten-Laute werden nur manuell ausgelöst.
Die Modelltests bestehen, einschließlich Tastaturmatrix, aller vier Symbole,
beider LPC-Ströme und des Schrittzählers während laufender Sprachsimulation.
