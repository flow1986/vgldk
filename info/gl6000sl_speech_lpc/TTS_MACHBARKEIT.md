# Machbarkeitsstudie: Sprache für das Cyberangriff-Spiel

Stand: 25.12.2026. Ziel sind feste Spielansagen und zusätzlich die Möglichkeit,
selbst Wörter einzutippen und ausgeben zu lassen. Die neun Python-Wizard-
Wörter sind laut Nutzerrückmeldung auf dem GL6000SL recht gut verständlich;
die drei neuen vollständigen Sätze und beliebiger Text sind noch nicht auf
Hardware nachgewiesen. Der genaue Sprachchip ist weiterhin unbekannt.

## Platz: gemessene Cart

Die [Speech-Testcart](../../examples/speech_test_gl6000sl/README.md) erzeugt
ein 65.536-Byte-Image im 27C512-Modus. Messung aus der Linker-Map des
Satz-Builds:

| Größe | Wert |
|---|---:|
| Aktuelles Code-/Datenfenster `8020–BFBF` | 16.288 Bytes |
| Davon derzeit belegt, einschließlich aller Proben | 10.492 Bytes |
| Noch frei in diesem Fenster | **5.796 Bytes** |
| Drei Satzproben zusammen, einschließlich GL-Präfix | 1.793 Bytes |
| Übrige drei 16-KiB-Seiten im 64-KiB-Image | 49.152 Bytes, derzeit ungefüllt |

Die drei Beispielsätze entsprechen zusammen rund 8,47 Sekunden Eingabe-WAV
und benötigen rund **212 Bytes pro Sekunde**. Bei gleicher durchschnittlicher
Kompression wären 5.796 Bytes rein rechnerisch etwa 27 Sekunden zusätzlicher
Samples. Das ist keine garantierte Kapazität: Sprache, Stille und
Frame-Typen ändern die Größe; Spielcode, Menüs, Metadaten und TTS belegen
ebenfalls Platz.

Die weiteren 48 KiB sind Speicherplatz im Image, aber **nicht automatisch
verfügbarer Platz für den aktuellen Player**: Seine Code- und Sprachdaten
liegen in derselben 16-KiB-Bank. Bankwechsel während NMI-Wiedergabe und die
tatsächliche OneROM-/GL-Zuordnung müssten entworfen und auf Hardware
getestet werden. Ein größerer Cart-Inhalt bedeutet daher nicht automatisch,
dass sich alle Samples ohne Weiteres abspielen lassen.

## Feste Ansagen

**Gut machbar.** Ganze Sätze auf dem PC erzeugen und wie die drei neuen
Proben vorbereiten: je ein LPC-Strom mit Präfix und Stop-Frame. Das liefert
zusammenhängende Aussprache ohne Pausen zwischen einzeln gestarteten Wörtern.
Für häufig wechselnde Spielteile können auch einzelne Wörter oder
Satzbausteine abgelegt werden; das spart möglicherweise Platz, braucht aber
eine getestete Ablaufsteuerung und kann hörbare Übergänge verursachen.

Der aktuelle Test startet einen gewählten Satz manuell und wartet auf
`ENTER`/`ESC`; für das Spiel muss die Wiedergabe in den Spielablauf
integriert und ein zuverlässiges Ende beziehungsweise ein Abbruch ohne
Blockieren getestet werden. Sound-FIFO, NMI und Bankwechsel dürfen einander
nicht stören.

## Eigene Wörter

**Einfaches experimentelles TTS erscheint platzmäßig möglich, ist aber noch
nicht umgesetzt oder qualitativ belegt.** Ein realistischer Minimalansatz:

1. Eingabe begrenzen und Groß-/Kleinschreibung, Umlaute und `ß` behandeln.
2. Regeln und kleine Ausnahmeliste wandeln Schreibweise in Laut-IDs um;
   z. B. `sch`, `ch`, `ei`, `eu`, `ie`, Endungen und Auslautverhärtung.
3. Passende deutsche Laut- oder besser kontextabhängige Übergangsbausteine
   aus einer selbst erzeugten Bibliothek wählen.
4. Frames bitgenau in einen RAM-Puffer setzen und mit genau einem Stop-Frame
   über den vorhandenen NMI-Pfad abspielen. Lange Wörter benötigen
   Begrenzung oder eine ausdrücklich getestete Block-/Streaming-Lösung.

Einzelne isolierte Phoneme reichen nicht automatisch: Koartikulation und
Übergänge entscheiden über Verständlichkeit; die bisherigen gemischten
englischen Frames waren teilweise undeutlich. Eine automatische
Text-zu-Laut-Regel wird zudem Namen, Fremdwörter und Ausnahmen nicht immer
korrekt aussprechen. Die Kinder müssten daher mit synthetischer Aussprache
und gelegentlichen Fehlern rechnen.

### Grobe Größenordnung – keine Speicherzusage

Bei 25-ms-Frames benötigt ein voller stimmhafter TMS-Frame 50 Bit, also
rechnerisch etwa 250 Bytes pro Sekunde. **45** idealisierte stimmhafte
Bausteine à **100–200 ms** ergäben etwa **1.125–2.250 Bytes**, zuzüglich
Stop/Padding, Indextabellen und Varianten. Stimmlose bzw. stille Frames
haben andere Größen. Das ist nur eine Rechenübung, keine Messung eines
deutschen Inventars: längere oder mehrere kontextabhängige Varianten,
Regeln, Wörterbuch, Texteditor, Puffer und Spielcode können deutlich mehr
benötigen. Auch RAM-Verfügbarkeit und NMI-Zugriff sind noch zu messen.

## Empfohlener nächster Schritt

1. Zunächst die drei vollständigen Satzproben auf dem GL einzeln testen und
   Verständlichkeit, Länge und Störgeräusche notieren.
2. Einen kleinen deutschen Laut-/Übergangssatz erzeugen und am PC sowie
   vorsichtig am GL vergleichen; keine Qualitätszusage vor Hardwaretests.
3. Einen begrenzten Eingabe-Prototyp mit wenigen Regeln und RAM-Puffer
   bauen. Flash-/RAM-Verbrauch und Wortverständlichkeit messen.
4. Erst danach Banknutzung und Integration ins Cyberangriff-Spiel festlegen.
   Bis dahin sind feste Ansagen die zuverlässigere Lösung.
