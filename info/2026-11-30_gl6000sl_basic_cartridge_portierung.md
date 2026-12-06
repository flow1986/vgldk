# GL6000SL: BASIC-Portierung und kombinierte Cartridge

Stand: 1. Dezember 2026. Ziel ist eine eigenständige Cartridge für den
Genius LEADER **6000 SL** mit BASIC, mehr nutzbarem RAM und WLAN, möglichst
ohne Belegung des Parallelports. Dieses Dokument beschreibt eine Untersuchung
und einen Versuchsplan, **keinen fertigen Schaltplan und keine bereits
nachgewiesene Hardwarekompatibilität**.

## Kurzfazit

- Das vorhandene [VGL BASIC](../examples/basic/README.md) läuft als
  Cartridge-Programm und bringt bereits Grafik, Software-Sprites, Tastatur,
  OFF-Taste und ein einfaches Speicherprotokoll mit. eBASIC ist eine
  interessante Alternative bzw. Quelle für einen leistungsfähigeren
  Interpreter, aber kein direkt einsetzbares GL6000SL-Binary.
- Eine Karte aus **ROM + separatem SRAM + ESP + geeigneter Buslogik** ist ein
  sinnvolles Forschungsziel. Ob der GL6000SL RAM und Kommunikation
  gleichzeitig über seinen Cartridge-Anschluss zulässt, muss elektrisch und
  softwareseitig erst nachgewiesen werden. Ein gemeinsamer Stecker allein
  bedeutet noch keinen nutzbaren gemeinsamen Adressraum.
- Diese Kombination heißt in der weiteren Unterhaltung **Multicart**.
  Sie erscheint anhand des funktionierenden OneROM, des vom Nutzer am
  6000SL verwendeten Super-Speichers und der untersuchten Vorbilder technisch
  realistisch, ist aber noch kein nachgewiesenes Gesamtgerät. Das konkrete
  Prototypkonzept und seine offenen Voraussetzungen stehen am Dokumentende.
- OneROM als wiederbeschreibbarer ROM-Ersatz, SRAM als Arbeitsspeicher und ein
  ESP als WLAN-/Speicherdienst sollten zunächst als getrennte Funktionen
  betrachtet werden. ESP-Flash und WLAN ersetzen kein unmittelbar am Z80-Bus
  les- und schreibbares SRAM.
- Als risikoärmere Vergleichsbasis gibt es bereits den
  [Wemos BASIC Store](../examples/basic/esp_basic_store/README.md) am
  Parallelport. Verdrahtung und Übertragung sind noch nicht auf dem echten
  Gerät bestätigt. Für die Wunschlösung bleibt der Parallelport frei.

## ROM/RAM-Breadboard: vorläufiger Prototypentwurf

Ziel ist zuerst ein **flüchtiger ROM/RAM-Versuch ohne WLAN und ohne
Batterie**, nicht die fertige Multicart. Dieser Entwurf beschreibt die
Funktionsblöcke und Testbedingungen, **noch keine sichere Pin-zu-Pin-
Verdrahtung**. Kontaktbelegung, reale Selektionsmöglichkeiten, Pegel,
Stromversorgung und Timing des 6000SL müssen vor dem Aufbau geprüft
werden. Ein breadboardtauglicher Aufbau ist wegen Buslast und langer
Leitungen selbst nach erfolgreichem Pinabgleich experimentell.

```text
GL6000SL --- Originalbuchse/kurzer, geprüfter Adapter --- Busverteilung
                                                           |
                    +--------------------------------------+
                    |                  |                   |
                 OneROM          32K × 8 SRAM     Auswahl-/Schreiblogik
               (Boot-ROM)         (flüchtig)       mit Schreibsperre
```

Benötigt werden voraussichtlich die vorhandene OneROM-Cartridge und ein
geeigneter, eindeutig kontaktierter Anschluss zum Breadboard, ein
32K × 8 SRAM, ein Breadboard mit kurzen Verbindungen, Abblockkondensatoren,
ein definierter Schreibschutz sowie noch auszuwählende Logikbausteine.
Zusätzliche Buchse/Breakout und ein Multimeter sind für einen kontrollierten
Aufbau hilfreich. Das Original-Super-Speichermodul bleibt Vergleichsstück,
nicht Bauteilspender. Ohne bestätigten Steckertyp und OneROM-Pinout keine
Kauf- oder Verdrahtungsfreigabe; insbesondere die vorhandene Cartridge
nicht einfach zusätzlich mit SRAM am Datenbus zusammenschalten.

### Logische Verschaltung als zu prüfende Voraussetzung

1. Nach gemessener Zuordnung gelangen Busadressen an die passenden
   Adresspins beider Speicher und der bidirektionale Datenbus an ihre
   Datenpins. Das OneROM bleibt elektrisch passend zu seiner **konkreten**
   Konfiguration; SRAM-Pinbelegung und Versorgung werden anhand des
   tatsächlich ausgewählten Datenblatts geprüft. Datenbit- und
   Adresszuordnungen nicht aus der Nummerierung anderer Module ableiten.
2. Der Versuch benötigt ein als gültig nachgewiesenes Cartridge-
   Auswahlsignal `C`, einen qualifizierten Lese- und Schreibzugriff
   `R`/`W` und einen während des Zugriffs stabilen, vom Host kontrollierbaren
   Speicherbereich `S` (`0` ROM, `1` RAM). Diese Symbole beschreiben
   **logisch aktive Zustände**, nicht reale Pin-Nummern oder Polaritäten.
   Ob es `C`, `S`, `R` und `W` in dieser Form gibt, ist offen.
3. Für einen konzeptionellen Zugriff gilt, falls `R` und `W` gegenseitig
   ausschließend und zeitlich qualifiziert vorliegen: ROM darf nur bei
   `C ∧ ¬S ∧ R` den Bus treiben; SRAM nur bei `C ∧ S ∧ R`. SRAM darf
   nur bei `C ∧ S ∧ W ∧ WRITE_OK` schreiben. Bei ungültiger Auswahl,
   widersprüchlichem Zugriff oder unsicherer Versorgung dürfen keine
   Ausgänge treiben und kein Schreibzugriff stattfinden. Die Umsetzung
   über `/CE`, `/OE` und `/WE` hängt von beiden konkreten Datenblättern
   und Bus-Timings ab; dies ist keine fertige Gatterschaltung.
4. `WRITE_OK` beginnt gesperrt, auch beim Einschalten und Reset, und darf
   erst nach erfolgreichem ROM-Start bewusst freigegeben werden. Ein
   einfacher Schalter allein ersetzt keine geprüfte Power-on-/Brownout-
   Schreibsperre. Auswahlwechsel dürfen keine Überschneidung der Treiber
   erzeugen; Hardware und Zeitverhalten müssen das gewährleisten.

Falls der 6000SL keinen geeigneten Bereich `S` oder kein zuverlässig
dekodierbares Schreibsignal für einen eigenen Selektor bereitstellt, ist
der Ansatz **nicht direkt aufbaubar**: dann zunächst Bankmechanismus oder
eine alternative Schnittstelle untersuchen. Nicht annehmen, dass die
beispielhaften Seitenbits des nachfolgenden Multicart-Konzepts existieren.
Zwei getrennte CPU-Fenster wären günstig; muss das ROM-Fenster ausgeblendet
werden, muss eine zuvor kopierte RAM-Trampolinroutine samt Stack und
Interruptbehandlung unabhängig vom ausgeblendeten Fenster funktionieren.

### Aufbau und Test in Stufen

1. Nur nach Pin-/Pegelabgleich: stromlos kurz verdrahten, Versorgungsschienen
   auf Kurzschluss prüfen, Versorgung und Abblockung passend zu den
   Bauteilen auslegen. Keine externe Spannungsquelle parallel zum Gerät
   anschließen; Rückspeisung und zulässige Last vorab klären. Keine
   unversorgten Speicher oder OneROM-Eingänge vom Bus treiben lassen.
2. OneROM zuerst mit **bekannter funktionierender Konfiguration** starten;
   SRAM-Ausgänge und Schreiben bleiben zuverlässig gesperrt. Kein Gerät
   oder USB während des Betriebs umstecken.
3. Erst nach geprüfter Auswahl und stabiler Spannung RAM-Zugriff
   freigeben. Ein angepasstes Testprogramm verwendet nur nachgewiesene
   RAM-Fenster und schreibt/liest `00`, `FF`, `55`, `AA`, wechselnde
   Einzelbits und adressabhängige Muster; verschiedene Adressen und beide
   16-KiB-Bereiche getrennt und auf Aliasing prüfen, **sofern** beide
   tatsächlich erreichbar sind. Zurück in ROM wechseln und dessen
   Erreichbarkeit/Inhalt sowie wiederholte Bankwechsel prüfen.
4. Reset, Aus-/Einschalten und wiederholte Tests dokumentieren; alle
   Messbedingungen und Fehler am Display festhalten. Kein Batteriepuffer
   bedeutet, dass RAM-Inhalte nach Ausschalten verloren gehen können.
   Schlägt ein Test fehl, erst Versorgung, Zuordnung und Auswahl prüfen;
   schnelle Steuerzyklen und Buskonflikte benötigen gegebenenfalls
   Logic Analyzer bzw. Oszilloskop. Ein erfolgreicher Breadboard-Test
   allein garantiert keine sichere Fertigung.

### Variante nach Hotkeys Bus-Doubler

Hotkey beschreibt im
[CP/M-Log](https://hackaday.io/project/166921/log/170580-cpm-on-vgl-issues-and-solutions-updated)
einen Bus-Doubler für **zwei Cartridges**: ROM und originaler Super-Speicher.
Er trennte dazu auf seinem GL4000 Quadro interne Brücken auf und führte
die Chip-Select-Signale von internem ROM, internem RAM und Cartridge
heraus. Damit konnte er das externe ROM statt des internen ROMs auswählen.
Der Log berichtet, dass die Vorbereitung des SRAM zunächst funktionierte
und nach Anpassung der Initialisierung auch das Booten aus SRAM gelang.
Das ist ein konkretes Vorbild, aber der Artikel liefert hier keinen
vollständigen, überprüften Doubler-Schaltplan und keinen Nachweis für
einen **unveränderten GL6000SL**.

Für unseren Breadboard-Versuch ist deshalb folgende **Variante B** sinnvoll:
vorhandenes OneROM und originalen Super-Speicher vorerst getrennt belassen,
ihre Anschlüsse über einen noch zu prüfenden, kurz verdrahteten Adapter
zugänglich machen und ihre Auswahl gezielt beobachten bzw. später
gegenseitig verriegeln. Das kann den eigenständigen SRAM-Aufbau aus
Variante A zunächst ersetzen und bekannte funktionierende Baugruppen als
Vergleich nutzen. Ein Adapter benötigt eine passende Gerätebuchse und zwei
zum Cartridge-Stecker passende Gegenstücke; Bauformen und Orientierung sind
zu bestätigen.

**Nicht einfach alle Kontakte beider Module parallel verbinden:** Es muss
für jeden Betriebszustand nachgewiesen sein, dass höchstens ein Modul den
Datenbus treibt, SRAM-Schreiben nur bei beabsichtigtem Zugriff stattfindet
und Versorgung/Last und beide Signalpfade geeignet sind. Insbesondere ist
offen, ob sich die vorhandenen Module von außen getrennt auswählen lassen
oder ihre internen Auswahlleitungen zugänglich gemacht werden müssten.
Der GL4000-Umbau und dessen Pin-35-Bezeichnung dürfen nicht ungeprüft auf
den 6000SL übertragen werden. Hotkey beschreibt für den 6000SL im
[Prestige-Log](https://hackaday.io/project/166921/log/177600-prestige),
dass dessen Banking die Cartridge bei `0x0000` abbilden könne und für ein
CP/M-artiges System deshalb kein Chip-Select-Hack am Gerät nötig sei.
Das ist eine gute Grundlage für eine nichtinvasive Lösung und stärker als
eine bloße allgemeine Vermutung; der Log stützt sich dabei auf MAME und
berichtet **nicht**, dass ein kombinierter ROM/RAM-Doubler am 6000SL
bereits funktioniert. Insbesondere getrennte Auswahl und Schreibzugriff
müssen wir am realen Gerät noch nachweisen.

Zuerst Adapter und jedes Modul **einzeln** auf korrekte Kontakte,
Versorgung und Betrieb prüfen; dann vor gemeinsamer Verbindung
Selektions- und Schreibschutzkonzept anhand von Schaltplan, Messungen und
Zugriffszeiten erstellen. Für gleichzeitigen Betrieb ist ein
OneROM-Testprogramm erforderlich, das RAM über nachgewiesene Fenster
testet; Verdrängung des internen ROMs oder CP/M-Start bei `0x0000` ist für
den ersten ROM/RAM-Test **nicht erforderlich**. Vor jeglicher internen
Gerätemodifikation erst die Notwendigkeit belegen und gesondert entscheiden.

## Nächste Sitzung: Fotos der 6000SL-Platine

Der Nutzer hat am 1. Dezember Fotos beider Seiten seiner **GL6000SL-
Hauptplatine** hochgeladen. Die erste Sichtung:

- [Rückseite](IMG_20261201_172713.jpg): Die Platinenbeschriftung
  `35-12000-36` und die zum Modul gerichteten vergoldeten Kontakte sind
  sichtbar. Viele Durchkontaktierungen und SMD-Bauteile sind erkennbar;
  wegen Perspektive, Reflexionen und verdeckter Leiterbahnlagen lassen sich
  die Signale daraus nicht zuverlässig zuordnen.
- [Bauteilseite](IMG_20261201_173411.jpg): In der Nähe der Cartridge-Kante
  sitzt ein großer VTech-Baustein mit der Beschriftung `27-5894-01`. Diese
  Nummer entspricht dem im [MAME-Treiber](https://github.com/mamedev/mame/blob/master/src/mame/vtech/prestige.cpp)
  für den 6000SL eingetragenen System-ROM; das ist ein starkes Indiz für
  seine Funktion, aber noch kein Pinout. Ein kleinerer Baustein in der
  Platinenmitte scheint `UM62256EM-70LL` zu tragen: ein Kandidat für das
  interne SRAM; ein [Datenblattverzeichnis](https://www.datasheetarchive.com/?q=um62256)
  bezeichnet die verwandte UM62256A-Familie als 32K × 8 SRAM. Das passt
  zu Hotkeys 32-KiB-Arbeitsspeicher-Hinweis; genaue Beschriftung und
  passendes Datenblatt vor einer Pinzuordnung bestätigen.
  Der schwarze Verguss verdeckt einen integrierten Schaltkreis; seine
  Funktion und Anschlussbelegung sind nicht anhand des Fotos geklärt.
- [Weitere Übersicht](IMG_20261201_173414_1.jpg): Tastaturverbindung und
  weitere Anschlüsse sind sichtbar. Mehrere andere Aufnahmen sind durch
  Bewegung unscharf. Die beiden Seiten sind unterschiedlich ausgerichtet;
  die räumlich gegenüberliegenden Kontaktflächen sind nicht ohne
  Orientierungskontrolle dieselbe elektrische Verbindung.

Die Fotos liefern erstmals eine Grundlage direkt vom Gerät, aber noch kein
belastbares Cartridge-Pinout und keinen Nachweis für externe ROM/RAM-
Auswahl. Sinnvoll wären als Nächstes möglichst senkrechte, scharfe,
überlappende Detailaufnahmen beider Seiten der Cartridge-Kante und des
Bereichs bis zum ROM und zum Verguss sowie eine gut lesbare Nahaufnahme
des mutmaßlichen SRAM. Ein Größenmaßstab und die Kennzeichnung der
Ansichtsseite helfen; Flachbandkabel und Bauteile nicht gewaltsam
entfernen. Vor Arbeiten am offenen Gerät ausschalten, Netzteil und alle
Batterien einschließlich eventueller Pufferbatterien entfernen.

Beim Fortsetzen zuerst die neuen Fotos und ihre Ausrichtung prüfen, dann
Leiterbahnen vom Cartridge-Anschluss zu Bausteinen mit vorhandener
Super-Speicher-, OneROM-, Genio- und Hackaday-Dokumentation vergleichen.
Insbesondere Kontakte für Versorgung/Masse, `/RD`, `/WR`, Auswahl und
vermutete Adress-/Bankleitungen untersuchen. Kandidaten, Blickrichtung und
Bildbelege dokumentieren; Fotos und Zeichnungen anderer Modelle sind keine
Messung am 6000SL. Die bisherigen drei optischen SRAM-Kandidaten und die
auf Wunsch des Nutzers als Arbeitsannahme behandelte Masseverbindung bleiben
unbestätigt und müssen später nachgemessen werden.

Das Multimeter ist vorhanden, ein Logic Analyzer fehlt; serielle
Kommunikation über den Druckerport ist für die Fotoauswertung nicht
erforderlich. Erst nach überprüfter Zuordnung folgen Durchgangs- und
gegebenenfalls Signal-/Timingmessungen. Die Möglichkeit einer kombinierten
ROM/RAM/ESP-Cartridge bleibt bis dahin ein begründetes Konzept, kein
fertiger Schaltplan. Die lokal vom Nutzer bereitgestellten Imgur-Bilder
des PreComputer 1000 sind wegen ungeklärter Weiterveröffentlichungsrechte
nicht versioniert; ihre Originale sind im folgenden Abschnitt verlinkt.

## Weitere Vergleichsplatinen: PreComputer 1000 und Team Europe

### Team-Europe-ROM-Cartridge

Der [Team-Europe-Artikel von 2019](https://team-europe.blogspot.com/2019/03/vtech-precomputergenius-leader-1000.html)
zeigt eine selbst entworfene ROM-Cartridge mit Platz für **acht Spiele zu
je 64 KiB**; ausgewählt wird laut Artikel per DIP-Schalter. Die
Platinenbeschriftung nennt PreComputer 1000/2000 und Genius Leader
2000/2000 Plus/4000, **nicht** den 6000SL. Ein Foto zeigt die eingesteckte
Platine an einem Genius Leader 2000; daraus allein folgt kein dokumentierter
Funktionstest auf allen beschrifteten Modellen.

Die Fotos zeigen:

- einen gesockelten Flash-Baustein mit der Aufschrift `SST 39SF040
  70-4C-PH`, einen dreifachen DIP-Schalter, drei Widerstände, einen
  Kondensator und eine Platinenkanten-Buchse; laut Artikel sind es
  3 × 4,7 kΩ und 100 nF. Der [SST39SF040](https://www.microchip.com/en-us/product/sst39sf040)
  ist ein 512-KiB-Flash-ROM, passend zu acht Bereichen à 64 KiB.
- eine Rückseite mit zwei Reihen à 18 Lötstellen für den Steckverbinder
  und einen Schalter, der mit `GAME SELECT` bezeichnet ist;
- eine an die Kontur des Originalgehäuses angepasste Platine und ein
  Gehäuse mit Ausschnitt für den Schalter. Der Artikel sagt, dass die
  Platinenform möglichst nah am Original gehalten wurde.

Originalbilder: [Platine Rückseite](https://blogger.googleusercontent.com/img/b/R29vZ2xl/AVvXsEh4UfbqKIt-CCQgr33tsFtFCE4iJjAq5EEKhR-O1UOGxQy1ua9jRJLq6qEo-0_J3HqCdLxwBiG0HxjtRA-xT2OO_6y729rIil0pGwu73zOIrkPkZy07hukIBAYPOYwN-RJpgz83DcsBMy8/s1600/20190323_111628.jpg),
[Platine Vorderseite](https://blogger.googleusercontent.com/img/b/R29vZ2xl/AVvXsEgP2hlykDw74ewP_JmSiFMQLQrIveTqFPdP6uMH1CsE6ts6fyQIMgHqt0ovf8uJqQW2b3Ujgn2tkuqEmNxSXgACl-17qvnCW6TtZAx__oACisVVEBek9qYiWNufvwrfQP8IDaYB9geIc_M/s1600/20190323_111618.jpg),
[am Gerät](https://blogger.googleusercontent.com/img/b/R29vZ2xl/AVvXsEgKWd98viwkg7iGXBETvhMGz3MJRGCHpRxCq6DwxEqpjsJo_NDgUJmryb6bQ4pe-G3fL6TV9r_PsrKPLh4WYACFEeQxoOm0PArInko5A52rtgIF465DbWFLA1n-arfmgfTS0-i6pQeQasQ/s1600/20190323_111652.jpg),
[im Gehäuse](https://blogger.googleusercontent.com/img/b/R29vZ2xl/AVvXsEgW7Sl7oavQ-x08klfnKd6Se66gKMk_Pe8V1ERT_b8jfPOS-h3jDl3Eyq2F-gYJIo5IesZBfoChKiPTBOpeFPYwoYqP4l46_l2_vo3q6wN11jHFl8FtrVEtSVJXGl1RePW5-jTNzt5CteI/s1600/20190323_111715.jpg),
[Gehäuse mit Schalter](https://blogger.googleusercontent.com/img/b/R29vZ2xl/AVvXsEirN_MwqUDHBehx-pNbJRabSf-4ItqbCtAJPXSZhv2scc5TZRJqv57H3AUq4SW6PZ6e9pj6YT0sjrjI4jMX90DJ2x4dHfP1K6ZZu9Nk-3hRc5tjA1RDYTEEkfug0m1q3ZKeCyjGXLS4ZAI/s1600/20190323_111744.jpg).
Die Fotos wurden zur Analyse angesehen, aber mangels geklärter
Weiterveröffentlichungsrechte nicht ins Repository kopiert.

**Einordnung für unsere Multicart:** Das Beispiel zeigt die mechanische
Form einer selbst gebauten Flash-Cartridge und eine manuelle Auswahl
mehrerer ROM-Inhalte. Hier meint „Multicartridge“ mehrere Spiele auf
Flash-ROM, nicht unsere Kombination aus ROM, SRAM und WLAN. Die drei
Schalterstellungen sind als Auswahlbits plausibel, aber ihre genaue
Verdrahtung, die Busfreigabe und das Verhalten beim Umschalten sind aus dem
Artikel und den Fotos nicht sicher bestimmt. Manuelle Spielauswahl ist
auch nicht gleichbedeutend mit softwaregesteuerter Bankumschaltung.
Das Bild liefert weder eine bestätigte GL6000SL-Pinbelegung noch einen
Nachweis, dass ROM, RAM und ESP gleichzeitig verwendbar sind. Weder
Steckermaße noch eine bestellbare Steckertypnummer sind angegeben; für
unsere Buchsenfrage bleibt `CTL1200-36` auf dem vorhandenen Original ein
Anhaltspunkt, kein verifiziertes Kaufteil.

### Reddit: PreComputer 1000 Reverse Engineering

Der
[Reddit-Beitrag zum PreComputer 1000](https://www.reddit.com/r/Z80/comments/hnbrux/precomputer_1000_reverse_engineering/)
war wegen Zugriffssperren nicht direkt auslesbar; der Nutzer hat den Text
und die vier Album-Links nachgereicht. Die Imgur-Seiten lieferten jeweils
ein Vorschaubild, dessen Originaldatei geöffnet werden konnte. **Weitere
Bilder innerhalb der Alben wurden damit nicht vollständig erfasst.**
Die folgenden Angaben sind die Interpretation des ursprünglichen Autors
und unsere Bildauswertung, keine eigenen Messungen.

| Quelle | Angesehenes Originalbild | Inhalt |
| --- | --- | --- |
| [Leiterbahnanalyse](https://imgur.com/a/XonrHcm) | [Platinenunterseite](https://i.imgur.com/hkBM8Dl.jpeg), [Bauteilseite](https://i.imgur.com/ihyIsLA.jpeg) | Unterseite mit farbig nachgezeichneten Leiterbahnen; spiegelverkehrtes Foto der Bauteilseite. |
| [Adresslogik](https://imgur.com/a/x4KA2Bj) | [Wahrheitstabelle](https://i.imgur.com/FjZ0Dsr.jpeg) | Handschriftliche Dekodierung von A14/A15 und Bezüge zu Logikbausteinen. |
| [Cartridge-Port](https://imgur.com/a/4HVS4qq) | [Steckerbelegung](https://i.imgur.com/V3hngpU.jpeg) | Handschriftliche zweireihige Portskizze mit Einbaulage, Signal- und IC-Pin-Namen. |
| [Teilschaltplan](https://imgur.com/a/ztzb4nX) | [Schaltplanskizze](https://i.imgur.com/UgvAGHQ.jpeg) | Unvollständige handgezeichnete Übersicht mit Z80, RAM, Tastaturpuffer und Adressdekoder. |

Der Nutzer hat die beiden Platinenbilder später lokal bereitgestellt;
sie sind bytegleich mit den verlinkten Imgur-Dateien. Ihre Weiterveröffent-
lichungsrechte sind nicht geklärt, daher bleiben sie unversioniert.
Laut zugehörigem Reddit-Text zeigen sie eine **PreComputer-1000-Platine**,
nicht unsere 6000SL-Platine.

#### Beobachtungen und Vergleich

- Die Bauteilseite ist **horizontal gespiegelt**: Beschriftungen sind
  rückwärts zu lesen. Die Aufnahmen zeigen nach Platinenform, Bohrungen,
  Anschlusslage und übereinstimmender Kennzeichnung `701217 D` offenbar
  Vorder- und Rückseite derselben Platinenrevision. Sichtbar sind ein
  Z80, ein Speicherbaustein und separate Logik-ICs, darunter `HEF4556BP`,
  `HEF4011BP`, `HEF4508BP` und `PC74HC157P`. Das passt zu den im
  Reddit-Text erwähnten Bausteinfamilien; weder Bauteilbeschriftungen noch
  die farbigen Markierungen beweisen allein deren elektrische Verbindung.
  Vor jedem Vergleich der Kontaktpositionen die Spiegelung und den
  Blickwinkel ausdrücklich berücksichtigen.
- Laut Reddit-Text gehen CPU-A14 und A15 zum `HF4556`-Decoder `U8`.
  Dessen Ausgänge führen laut Autor über weitere Logik unter anderem zum
  Tastatureingang, zu einem Latch und zum Cartridge-Port. Der Text nennt
  insbesondere den Pfad `O3B → 4011 → Cartridge-Pin 2`; die Portskizze
  beschriftet die zweite Position oben ebenfalls mit einem `4011`-Ausgang.
  Der Text lässt die Funktion eines anderen Decoder-Ausgangs ausdrücklich
  offen. Dies ist ein Hinweis auf geräteinterne Adressdekodierung, aber kein
  belegtes Bankregister oder fertiges 6000SL-Steuersignal.
- Der Autor nennt als Cartridge-ROM einen Toshiba `TC531000CP` mit
  **128 KiB** und vermutet denselben Typ für das interne ROM. Er berichtet
  außerdem von einem Dump und einer automatisch erzeugten Disassemblierung.
  Die Dateien wurden hier nicht heruntergeladen oder auf Inhalt und Rechte
  geprüft. ROM-Typ, Größe und Dumps beweisen weder die Verdrahtung noch die
  Auswahl der höheren ROM-Adressbits am 6000SL.
- In der Portskizze stehen oben u. a. `WR`, `D2`, `D1`, `D0`, `A0`,
  `A1`, `A10`, `A11`, `A9`, `A8`, `A13` und `GND`; unten stehen u. a.
  `VCC`, `RD`, `D3`–`D7` und `A2`–`A7`, `A12`. **Unter der
  noch zu bestätigenden Annahme**, dass die obere Reihe von links nach
  rechts den Rev-D-Kontakten 1–18 und die untere den Kontakten 36–19
  entspricht, stimmen diese Beschriftungen positionsweise weitgehend mit
  dem unten dokumentierten Hackaday-Entwurf überein. Das ist ein
  interessantes Vergleichsindiz, aber kein Durchgangstest und kein
  verifiziertes Pinout des GL6000SL.
- **Wichtig:** An den Positionen, die so Rev-D 12, 17 und 19 entsprächen,
  nennt die PreComputer-Skizze Ausgänge `3Y`, `1Y`, `2Y` eines `74157`;
  Rev D nennt sie `A16`, `A14`, `A15`. Ausgangssignale eines Multiplexers
  dürfen nicht ohne Nachweis mit direkten CPU-Adressleitungen gleichgesetzt
  werden. Ebenso steht in der Skizze an der mutmaßlichen Position 35
  `4011 Y1`, während Rev D dort `/RST` benennt; in der Skizze steht an der
  mutmaßlichen Position 32 `RAM CE`, während Rev D `GND` nennt. Ob diese
  jeweils elektrisch identisch sind, anders funktionieren oder die
  Ansichten doch anders zugeordnet werden müssen, bleibt offen.
- Der Autor beschreibt den Plan selbst als **unvollständig**. Für unsere
  nächsten Tests sind gerade die möglichen Unterschiede bei 32 und 35
  sowie die drei `74157`-Ausgänge interessant: erst Ausrichtung und
  Durchgang bei ausgeschalteten Geräten prüfen, dann Auswahlsignale,
  Bankwechsel und Timing unter kontrollierten Bedingungen messen. Nichts
  davon ungeprüft zur Verdrahtung der Multicart verwenden.

### ROM-Ausleseprojekt: festgelegte obere Adressleitung

Der Nutzer hat zusätzlich einen englischen Abschnitt über ein Arduino-Mega-
Ausleseshield für PreComputer 1000/2000, Mister X und Genius Leader 2000
samt drei Bildern übermittelt. Die URL der zugehörigen Artikelseite liegt
uns bislang nicht vor. Der Abschnitt behauptet, die Module enthielten
jeweils einen 128-KiB-ROM mit zwei 64-KiB-Inhalten; dessen höchstes
Adressbit sei fest mit GND oder VCC verbunden und wähle damit einen Inhalt
aus. Der nachfolgende Leaded-Solder-Artikel belegt diese Auswahl für
einzelne Exemplare, beschreibt aber **auch ein anders konfiguriertes
128-KiB-Modul**. Die pauschale Behauptung gilt daher nicht für alle
Cartridges. Bei 128 KiB × 8 wäre das höchste Bit rechnerisch `A16`.

Der Abschnitt beschreibt einen zeitweiligen Umbau, um diese Adressleitung
für das **externe Ausleseshield** zugänglich zu machen. Seine
Schalterstellungen sind als `VOLT 5`, `BITS 8`, `ROM-Size 8` und
`V.Smile-CS1/CS2 L` angegeben; sie betreffen dieses Auslesegerät, nicht
Einstellungen des 6000SL. Auf dem Shield-Foto ist `8mb` als Beschriftung
einer ROM-Size-Schalterposition zu erkennen: Das ist keine Angabe, dass
das abgebildete Cartridge-ROM 8 MiB oder 8 KiB groß sei.

Ansehbare Originalbilder:
[Shield und Modul](https://blogger.googleusercontent.com/img/b/R29vZ2xl/AVvXsEh7hetUFsLtkTby645kkDDQBSfGkpMpRn4zXeFIUmxAeAgdB9YeY80GfHVnoxeAXRvHtFXr26TpRpRM0uqMeBtuc0CcYQWS5G4wCGIhpmfnGbOAbFmJJAnZKYbXcsHppdD5481cZQDmxBQt2dCch3IZaGxlNB2is1Lis7nIj4OmiURMdRSlCtPPGGw-/s878/20230114_113859.jpg),
[markierte Cartridge-Platine](https://blogger.googleusercontent.com/img/b/R29vZ2xl/AVvXsEhSQkLwG3rJsn32W20-dTnzDPFNrDPjWjNlDm8fmWWBFydw6tOrWIoI9pIr3CW78uL47pfI5MX9YSCF2A_8vYNoYA70EMie3WUy9KiKovxf75FrptewVtZxxl01ugPmzLrE_BtUhAGzkayrAHYI7CpD8hOkyr89_aJpyaE3ZuszUmKBvRW7EehFUYHo/s924/20230114_114030.jpg)
und [Platine am Shield](https://blogger.googleusercontent.com/img/b/R29vZ2xl/AVvXsEin2eho3NuxfKu8FDccfq0WzUito84Yjcm398QTlq5piFvHg9gXiUQnC8QG6AtUkp93U3VpsRodMcxIDO_afYgTxViZG1NnwXp1zFXiPOlkmYmmrLDiF0AweuDEJtY1CRqwQnyvmFX0yKCxlZgDIp2OsOo9jLHNuLGIHqHxFms8G_UuRXewByk91ydf/s1200/20230114_114651.jpg).
Die Fotos sind mangels geklärter Weiterveröffentlichungsrechte nur
verlinkt.

Auf der abgebildeten Platine ist `701243C` zu erkennen, ebenso auf dem
[Foto der bereits umgebauten OneROM-Opfercartridge](onerom_offen_unten.jpg).
Das ist ein interessantes Indiz für eine verwandte Platine; die weitere
Kennzeichnung und Bestückung sowie die beiden Platinenansichten sind nicht
vollständig abgeglichen. Der OneROM-Umbau kann die ursprünglichen
Verbindungen geändert haben.

**Folge für das Multicart-Konzept:** Weder die physische ROM-Größe noch
die Möglichkeit, ein Adressbit am externen Ausleser anzusteuern, beweisen,
dass der 6000SL dieses Bit selbst erzeugt oder softwaregesteuert umschalten
kann. Die im Konzept angenommenen frei wählbaren Seitenbits bleiben offen.
Am vorhandenen OneROM und am Gerätestecker müssen zunächst Verdrahtung,
Signalverlauf und Bankwechsel separat geprüft werden.

Den im Text beschriebenen Umbau **nicht** ungeprüft auf die OneROM-
Cartridge übertragen. Vor jeder Änderung bei ausgeschalteter, von allen
Spannungsquellen getrennter Hardware beide Seiten und den tatsächlichen
Schaltplan überprüfen; insbesondere VCC und GND niemals miteinander
verbinden und keine Adressleitung gleichzeitig gegen einen aktiv treibenden
Ausgang festlegen. Der Originaltext weist ausdrücklich auf Kurzschluss-
und Beschädigungsgefahr hin.

### Leaded Solder: ROM-Cartridge und PreComputer-1000-Port

Der Artikel [Presentcomputer 1000](https://www.leadedsolder.com/2021/11/02/vtech-precomputer-1000.html)
untersucht ein PreComputer-1000-Gerät und mehrere Originalmodule. Auf dem
[Modulfoto](https://www.leadedsolder.com/assets/vtech-precomputer-inside-cartridge-component-side.jpg)
stehen `701243C` auf der Platine und `TC531000AP-L301` auf dem VTech-ROM;
die [Rückseite](https://www.leadedsolder.com/assets/vtech-precomputer-inside-cartridge-solder-side.jpg)
und eine [ROM-Cartridge-Pinzeichnung](https://www.leadedsolder.com/assets/vtech-precomputer-cartridge-slot-pinout-rom.png)
sind ebenfalls abgebildet. Die Platinenkennung stimmt mit der auf unserer
OneROM-Opfercartridge sichtbaren Kennung überein, beweist aber keine nach
dem Umbau unveränderte Verdrahtung.

- Der Autor beschreibt einen 128-KiB-Masken-ROM und die Bestückungsoptionen
  `J2` für A16 vom Cartridge-Anschluss, `J6` für A16 hoch und `J7` für A16
  niedrig. Bei mehreren untersuchten Modulen berichtet er nach Umsetzen
  des Jumpers tatsächlich einen anderen Spieltitel. Er fand aber auch ein
  „Precomputer Speller“-Modul mit `J2`, dessen volle 1-Mbit-ROM-Größe laut
  Artikel genutzt wird. **Nicht alle Module enthalten also zwangsläufig
  zwei fest ausgewählte 64-KiB-Spiele.**
- Die ROM-Zeichnung zeigt die vom Autor ermittelten ROM-Verbindungen,
  darunter eine über `JP2` anschließbare A16-Leitung an Kontakt 12. Viele
  weitere Kontakte sind in dieser Zeichnung nicht angeschlossen. Das
  belegt die jeweilige **Modulverdrahtung**, nicht die Signalfunktion oder
  softwaregesteuerte Nutzbarkeit jedes Kontakts am 6000SL.
- Der Artikelautor konnte beim PreComputer 1000 keine direkte Z80-`WR`-
  Verbindung zum Port feststellen und lässt ein indirektes Schreibsignal
  ausdrücklich offen. Das steht in Spannung zur oben dokumentierten
  Reddit-Skizze, die an der mutmaßlichen Position 5 `WR` nennt: mögliche
  Unterschiede in Exemplar, Nummerierung oder Auswertung sind ungeklärt.
  Der Artikel verweist außerdem auf einen PreComputer-2000-Boardscan mit
  `WR` an Position 5; der dortige PDF-Link war bei dieser Untersuchung
  nicht erreichbar. **Keine der Angaben löst die Funktion am 6000SL.**
- Auf dem Originalstecker steht `FOXCONN`, darunter `EB11861` und `8805`;
  der Artikel selbst ist sich bei der Lesung der Kennung unsicher. Ein
  Herstellerdatenblatt oder eine passende Bestellnummer ist damit nicht
  identifiziert. Ein [TC531000-zu-27C010-Adapterentwurf](https://github.com/barbeque/tc531000-tl866-adapter)
  ist verlinkt; er ist für das Auslesen des ROM-Chips gedacht und kein
  fertiges Multicart-Interface.

Für den GL6000SL bleiben Auswahlsignal, `/WR`, Adress-/Bankleitungen und
deren Timing vor einem ROM/RAM-Aufbau zu messen. Die Nutzererfahrung mit
dem originalen Super-Speicher belegt dessen Speichern und Laden am 6000SL,
aber nicht, wie `WR` oder andere Steuersignale dort geführt werden.

### PCBWay: 32-KiB-Super-Speicher-Nachbau

Christopher Belchers
[32K Super Memory Expander](https://www.pcbway.com/project/shareproject/32K_Super_Memory_Expander_for_the_VTech_Precomputer_2000_Genius_Leader_2000_314819d6.html)
ist laut Beschreibung ein Nachbau des batteriegepufferten SRAM-Moduls für
PreComputer 2000 und Genius Leader 2000, zum Speichern und Laden im
eingebauten BASIC. Der Autor schreibt ausdrücklich, dass sein Nachbau am
**PreComputer 1000 nicht funktionierte** und die Kompatibilität mit
anderen Geräten nicht garantiert ist. Das ist ein konkretes Gegenbeispiel
zur Annahme, dass ein ähnlicher Steckverbinder allein volle Kompatibilität
bedeutet. Ein Test dieses Nachbaus am GL6000SL wird nicht genannt; die
positive 6000SL-Erfahrung des Nutzers betrifft sein **Originalmodul**.

Die Projekt-Stückliste nennt einen `KM62256`-SRAM, 10-µF-Elko,
`1N5819`-Diode, 10-kΩ-Widerstand, 100-nF-Abblockkondensator und
CR2032-Halter. Auf dem Foto des Nutzer-Originals ist ebenfalls ein
`KM62256` zu erkennen, dort eine CR2025 eingelegt. Die Einzelwerte und
Verdrahtung des Nachbaus nicht ungeprüft auf das Original übertragen.
Ein batteriebetriebener RAM-Nachbau ist weiterhin **kein** Nachweis für
gleichzeitigen ROM- und ESP-Betrieb.

Für unsere Steckerfrage besonders wichtig: Die Stückliste nennt einen
**36-poligen rechtwinkligen Platinenkanten-Steckverbinder, 2,54-mm-Raster**
und verlinkt [ein Händlerangebot](https://www.aliexpress.us/item/3256803460752665.html).
Das Angebot war bei der Prüfung nicht auslesbar; konkrete Variante,
Datenblatt, Verfügbarkeit, Nut/Kodierung, Slotdicke und Passform am
6000SL sind daher **nicht verifiziert**. Die beiden
[Projektbilder](https://pcbwayfile.s3.us-west-2.amazonaws.com/web/25/01/18/235705431ba032b12f1024f37a08a92d38ffbd13a8672.png)
und [bestückte Platine](https://pcbwayfile.s3.us-west-2.amazonaws.com/web/25/01/18/2357445830528ad3d8204431b9aa25f9f86afa7468888.jpeg)
zeigen den Aufbau und zwei Reihen mit je 18 Lötstellen; sie reichen nicht
für eine sichere elektrische Netzliste.

Die Seite bietet eine **unbestückte Platine** zur Bestellung an. Ein
öffentlich lesbarer Schaltplan oder herunterladbare Gerberdateien wurden
nicht gefunden; die Seitenlogik meldet, dass der Autor den Dateidownload
nicht erlaubt. Die Seite kennzeichnet das Projekt als
[CC BY-NC](https://creativecommons.org/licenses/by-nc/4.0/); vor
Weiterverwendung insbesondere die nichtkommerzielle Einschränkung und
die Namensnennung beachten. Projektbilder und Design wurden nicht ins
Repository kopiert.

### Thingiverse-Bild: Genius Leader 2000

Der Nutzer hat einen Screenshot einer
[Thingiverse-Bilddatei](https://resize.thingiverse.com/?url=https://cdn.thingiverse.com/renders/8a/b6/d7/e7/bf/957c0bcc9410c27fcef712b341d71b0b.png&w=1024&h=1024&fit=inside&n=-1)
bereitgestellt; der direkte Abruf der Bilddatei war hier gesperrt. Die
Abbildung ist mit **„V-Tech Genius Leader 2000“** überschrieben und zeigt
eine Platinenansicht mit farbig nachgezeichneten Leiterbahnen sowie
Markierungen für CPU, Speicher, Cartridge, Tastatur und Display. Sie ist
in der Bilderliste von
[hotkeys Thingiverse-Projekt](https://www.thingiverse.com/thing:3108809)
enthalten, das auch auf das bereits untersuchte Hackaday-Projekt verweist.

Sie ist eine zusätzliche Vergleichsquelle für den 2000er, **kein Foto des
GL6000SL**. Die kleinen Kontaktbeschriftungen und Leiterbahnzuordnungen sind
im bereitgestellten Screenshot nicht zuverlässig genug lesbar, um daraus
eine Pin-Tabelle oder eine elektrische Verbindung abzuleiten. Auch
Farbgebung und Korrektheit der eingezeichneten Netze sind nicht unabhängig
geprüft. Ein hochauflösendes Original und ein späterer Abgleich mit dem
Genio-Projekt und den Messungen am 6000SL wären nützlich.
Der vom Nutzer bereitgestellte [Screenshot](<Screenshot 2026-12-01 145333.png>)
zeigt einen Bildschirmzuschnitt der Abbildung. Quelle: „V-Tech Genius
Leader Debugging Cartridge and PCB“ von
[hotkey](https://www.thingiverse.com/hotkey/designs), auf der
[Projektseite](https://www.thingiverse.com/thing:3108809) unter
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) veröffentlicht;
die Screenshot-Darstellung ist gegenüber dem Original zugeschnitten.

## Was die beiden Genio-Projekte liefern

### Hardware- und Firmwareforschung: vtech-genio2000

Untersucht wurde
[kresp0/vtech-genio2000](https://github.com/kresp0/vtech-genio2000/tree/85d45b3c5fa1c5858021c58f48600e9034e781f1)
auf Stand `85d45b3c`. Der spanische Genio 2000 ist ein Verwandter der
GL4000-Familie, **nicht** der GL6000SL. Die Dokumentation unterscheidet
Hardwaremessung, Firmwareanalyse, Emulation und Hypothese. Gerade diese
Unterscheidung, die Testcartridges, Fotos und Messmethoden sind für die
6000er-Untersuchung wertvoll.

| Thema | Genio 2000 | Bedeutung für den GL6000SL |
| --- | --- | --- |
| Cartridge | 36 Kontakte; nach Board-Netzliste/Messungen u. a. A0–A16, D0–D7, `/RD`, `/WR`; Autostart `55 AA 59 45` auf echter Hardware | Gleiche Signatur findet sich im 6000er-CRT0, **aber die Genio-Pinbelegung und elektrische Kompatibilität sind nicht für den 6000er bewiesen**. |
| RAM-Cartridge | „Super Memoria“: 32 KiB SRAM, batteriegepuffert; Schreibzugriffe und zwei 16-KiB-Seiten auf einem Genio gemessen | Der Nutzer hat seinen Super-Speicher am 6000SL bereits zum Speichern und Laden mit eingebautem BASIC und Textverarbeitung benutzt. Format, Erkennung und Bankselektion sind trotzdem nicht automatisch übertragbar. |
| Banken | Genio-Fenster `8000–BFFF`, Auswahl über Port `0x03`; beim getesteten EEPROM-Board und beim Super-Memoria-Modul beeinflussen **unterschiedliche Selektorbits** die zweite Seite | Boardverdrahtung und Maschine gemeinsam betrachten. Bankbits nicht aus der Imagegröße oder einem anderen Cartridge-Typ ableiten. |
| Anzeige/Tastatur | 20×4-Zeichen-LCD und andere Matrix-/I/O-Ports | GL6000SL-Grafik- und Tastaturtreiber statt Genio-Treiber verwenden. |

Quellen:
[Cartridge-Interface und Hardwaremessungen](https://github.com/kresp0/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/docs/firmware/CARTRIDGE_INTERFACE.md),
[Super Memoria](https://github.com/kresp0/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/docs/firmware/SUPER_MEMORIA.md),
[Hardwareübersicht](https://github.com/kresp0/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/docs/hardware/HARDWARE.md),
[I/O-Ports](https://github.com/kresp0/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/docs/hardware/IO_PORTS.md)
und [Hardwaretests](https://github.com/kresp0/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/docs/firmware/HW_RESULTS_20261110.md).
Das Projekt enthält außerdem Testprogramme, einen Texteditor und
Dateisystemwerkzeuge. Das dortige SMFS ist **nicht** das Dateiformat der
Genio-Originalfirmware; auch eine Dateiformatkompatibilität zum 6000er ist
nicht belegt.

#### Neuer kombinierter Cartridge-Prototyp

Im [Issue kresp0/vtech-genio2000#1](https://github.com/kresp0/vtech-genio2000/issues/1)
berichtet der Projektautor am 1. Dezember 2026 über einen laufenden
Prototyp für ROM, RAM, RTC, seriell und möglicherweise WLAN. Er verwendet
ein Waveshare RP2350B-Plus-W und wartet noch auf einen Transceiver; ob
RAM und WLAN funktionieren, ist laut ihm offen. Seine zwei im Issue
verlinkten Fotos zeigen einen Lochrasteraufbau mit Kartenbuchse,
Mikrocontrollerboard, weiterem Modul, Knopfzelle und Verdrahtung.
Aus den Fotos allein ergibt sich kein vollständiger Schaltplan.

Der Nutzer hat im Issue nach Transceiver und Pinbelegung gefragt und
berichtet, ein RTC-Modul und ein RP2350B-Plus-W bestellt zu haben. Eine
Antwort des Projektautors darauf lag bei der Sichtung am 3. Dezember noch
nicht vor. Bernhard Slawik meldete inzwischen im Issue, dass seine eigenen
Experimente mit RP2350 und TI TXS0108-Pegelwandlern nicht funktionierten;
Ursache und Übertragbarkeit seines konkreten Aufbaus sind nicht angegeben.
Den TXS0108 deshalb nicht als nachgewiesene Buslösung voraussetzen.
Die Nutzung eines RP2350 auch bei OneROM ist ein guter Ausgangspunkt,
beweist aber nicht, dass die Reaktion auf Lese- und Schreibzyklen unter
gleichzeitiger WLAN-Last schnell genug ist. Versorgung, Pegel,
Busfreigabe und Timing müssen für den tatsächlichen Aufbau geprüft werden.
Der Prototyp ist für den Genio gedacht: Seine Pinbelegung, Auswahl- und
Banklogik nicht ungeprüft auf den 6000SL übertragen. Erst nach
veröffentlichtem Schaltplan/Firmware und Messungen über eine Anpassung
entscheiden; vorerst keine konkrete Verdrahtung oder Transceiverwahl aus
den Fotos ableiten.

Das am 2. Dezember aktualisierte Hauptrepository dokumentiert insbesondere
den [Cartridge-Dump und Genio-Banking](https://github.com/kresp0/vtech-genio2000/blob/12516c27af/docs/firmware/HW_RESULTS_20261202.md);
bei der Prüfung am 3. Dezember war dort kein veröffentlichter
Multicart-Schaltplan oder entsprechende Firmware auffindbar. Diese
Dumper-Ergebnisse sind nicht mit einem getesteten WLAN-Prototyp zu
verwechseln.

**Ansatz mit RP2350B-Plus-W:** Ein Board mit WLAN-Anbindung könnte ROM,
hostbeschreibbaren flüchtigen RAM, RTC-Anbindung und einen
WLAN-Kommunikationsdienst koordinieren. Gegenüber OneROM plus externem
SRAM plus ESP reduziert das möglicherweise separate Baugruppen, verlagert
aber Busantwort, SRAM-Schreibzyklen und WLAN-Koexistenz in eine
anspruchsvollere Firmware. PIO/DMA oder andere echtzeitfähige Buslogik,
definierte Ausgabe-/Schreibfreigaben, ein geeigneter Transceiver,
geprüfte 3,3-V-Pegel und die Versorgung mit WLAN-Stromspitzen sind
entscheidend. Das ist eine mögliche Architektur, keine Zusage, dass der
RP2350 sämtliche Aufgaben in einem getesteten Aufbau gleichzeitig
erfüllt. On-Chip-RAM ist ohne gesonderte Pufferung flüchtig; eine RTC
mit eigener Batterie macht diesen RAM nicht automatisch dauerhaft.
Ein separater SRAM bleibt eine mögliche Alternative, falls das Timing
oder die Datenerhaltung es erfordert. Die bestehenden OneROM- und
Super-Speicher-Module bleiben für unabhängige Vergleiche erhalten.

**OneROM-ROM-Teil als Ausgangspunkt für Waveshare:** OneROM Fire verwendet
laut [Firmwarebeschreibung](https://github.com/piersfinlayson/one-rom/tree/d9f7740a3afa8cb18aa3789f14807f74c9309629#how-the-firmware-works)
PIO und DMA für die ROM-Ausgabe; Prozessoren können parallel Plugins
ausführen. Eine Anpassung an das Waveshare-Board ist daher ein plausibler
Forschungsansatz, aber keine fertige Unterstützung für unseren Aufbau.
Die [Fire-28-A-Stückliste](https://github.com/piersfinlayson/one-rom/blob/d9f7740a3afa8cb18aa3789f14807f74c9309629/hardware/pcb/verified/fire-28-a/fab/fire-28-usb-a-bom.csv)
enthält RP2350, Spannungsregler, Flash, USB-Schutz, Quarz und weitere
Versorgungsbauteile, aber keinen separaten Bus-Transceiver-IC. Die genaue
Revision des vorhandenen OneROM ist weiterhin nicht bestätigt. Das
Waveshare-Board hat eigene Stromversorgung und Peripheriebeschaltung und
ist nicht automatisch elektrisch oder softwareseitig gleich verdrahtet.

OneROM beschreibt viele RP2350-GPIOs als 5-V-tolerant bei versorgtem
Baustein; die ADC-fähigen Pins sind ausdrücklich ausgenommen. Es warnt
auch vor Überschreitung der Grenzwerte beim Einschalten. Das ist keine
Freigabe für direkte Verdrahtung: Für das konkrete RP2350B-Board müssen
Pinbelegung, belegte WLAN-/Flash-Pins, Spannungstoleranz, Ausgänge,
Host-Eingangsschwellen, Einschalt-/Ausschaltverhalten und Timing
gesondert geprüft werden. Softwareseitig müssen GPIO-Zuordnung und
Anforderungen der PIO/DMA-Routinen zu den wirklich freien Pins passen;
ein 28-Pin-Fire-Image ist kein garantiert lauffertiges Waveshare-Image.
RAM-Schreiblogik und WLAN-Zugriffe sind damit noch nicht implementiert.
Die [OneROM-Lizenzen](https://github.com/piersfinlayson/one-rom/blob/d9f7740a3afa8cb18aa3789f14807f74c9309629/LICENSE.md)
nennen MIT für Software und CERN-OHL-W-2.0 für Hardware; bei Übernahme
und Veröffentlichung jeweilige Bedingungen beachten.

#### ROM-Dumper und bedingtes Bankkonzept

Der [Genio-2000-ROM-Dumper](https://github.com/kresp0/vtech-genio2000-rom-dumper/tree/99db5f49ed798b205073a70fba7ac2e80bc40e89)
liefert eine dokumentierte Cartridge-Untersuchung und Programme, die auf
einem echten spanischen Genio 2000 internes ROM, externe ROM-Cartridges
und den Super-Memoria-SRAM **lesend** sichern. Ein 64-KiB-Cartridge-Dump
wurde mit dem separat ausgelesenen physischen EPROM bytegleich verglichen;
32 KiB Super Memoria wurden ebenfalls geprüft. Der Dumper ist aber noch
keine ROM/RAM-Cartridge und schreibt oder restauriert den SRAM nicht.

Seine [36-Kontakt-Tabelle](https://github.com/kresp0/vtech-genio2000-rom-dumper/blob/99db5f49ed798b205073a70fba7ac2e80bc40e89/hardware/PINOUT_36.md)
übernimmt überwiegend Hotkeys Rev-D-Netzliste; der Autor hat **sieben**
Verbindungen an seiner Originalcartridge gemessen, nicht sämtliche
Signale am Genio oder 6000SL. Beispielsweise sind Kontaktnummern `12`,
`16`, `17`, `18`, `19`, `20` und `34` mit ROM-Sockelpins abgeglichen.
`/WR` an Kontakt `5`, `/RD` an `33` und die hohen Adressleitungen als
Bankleitungen bleiben in diesem Zusammenhang von der Netzliste bzw.
Modellannahmen abhängig. Kontakt `35` ist dort zwar `/RST` benannt, seine
tatsächliche Funktion aber ausdrücklich unbekannt.

**Gedankenexperiment bei gleicher Pinbelegung und geeigneten Bankbits:**
Wenn der 6000SL die Leitungen A14, A15 und A16 tatsächlich unabhängig
geeignet zur Cartridge ausgibt, könnte etwa A16 einen Bereich für ROM
und einen für SRAM unterscheiden: bei A16=0 bis zu 64 KiB ROM; bei
A16=1 und A15=0 bis zu 32 KiB SRAM, dessen A14 dann die 16-KiB-Hälfte
auswählt. A16=1 und A15=1 bliebe zunächst ungenutzt. Das wäre eine
physische Cartridge-Adressaufteilung, keine nachgewiesene Zuordnung zu
CPU-Fenstern oder Registerwerten. Gegenseitige Chip-Freigaben,
Schreibschutz und Stromversorgung wären gesondert auszuarbeiten; dieses
Beispiel ist kein Schaltplan und keine Zusage, dass der 6000SL die
erforderlichen Zustände erzeugt.

Der Genio-Dumper läuft nach Umkopieren im internen RAM und liest über
Genio-Port `0x03`; Anzeige, Tastatur, Druckerport und Banking sind
gerätespezifisch. Der 6000SL benötigt eine eigene Portierung und vorher
separat bestätigte Speicherfenster, Register und Schnittstellenpegel;
die Genio-Binaries nicht einfach auf dem 6000SL ausführen. Die vom
Dumper verwendete Cartridge-Wechselprozedur bei eingeschaltetem Gerät ist
auch laut Autor elektrisch nicht abgesichert und kann Geräte oder
batteriegepufferte Daten gefährden: für unsere Versuche nicht übernehmen.
Für die ersten Messungen Gerät, Netzteil und alle Batterien einschließlich
Pufferbatterien trennen; Sockel-/Kontaktorientierung kontrollieren und
zunächst die sieben belegten Vergleichsverbindungen stromlos prüfen.
Beim Entfernen einer SRAM-Pufferbatterie können gespeicherte Daten verloren
gehen; wichtige Daten vorher sichern.

### „PV-Link“: wahrscheinlich das vorhandene PC-Link

Im Genio-Projekt findet sich kein Projekt namens PV-Link, wohl aber
[pc-link](https://github.com/kresp0/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/examples/pc-link/README.md).
Falls „PV-Link“ dieses meint: Es ist eine **PC↔Genio-Verbindung über den
Druckerport**, kein Zugriff auf den Cartridge-Bus. Eine eigene, hier nicht
identifizierte PV-Link-Hardware wäre gesondert zu prüfen.

PC-Link ist als Diagnosevorbild interessant: Die Genio-Cartridge empfängt
über BUSY, antwortet über DATA0 und testet Leitung, Timing, Pakete, Echo
und Fehlerraten. Das Protokoll nutzt Sequenznummer, CRC-16, Antwort und
Timeout/Retry. Auf **einem Genio** wurden bis 76.800 Baud stabil getestet;
höhere Raten sind experimentell. Das ist **keine Baudraten-Zusage für den
GL6000SL**: Dessen Portbelegung, Polarität, CPU-Timing und Treiber weichen
ab und müssen separat gemessen werden. Das Verfahren kann bei der
Untersuchung von Pegeln, Datenverlust, Timing und Rückspeisung helfen, aber
es offenbart weder automatisch die Cartridge-Pins noch den internen Speicher.
Siehe auch die [Genio-Druckerportmessungen](https://github.com/kresp0/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/docs/hardware/PRINTER_PORT.md).

Für die Wunsch-Cartridge ließen sich Paketformat und Testmethodik sinngemäß
verwenden; der physische Transport über Cart-Register und die GL6000SL-Seite
müssen neu entwickelt werden. Der bestehende Wemos-Store spricht **nicht**
dieses PC-Link-Paketprotokoll.

### eBASIC: leistungsfähiger Kern, andere Hardware

Untersucht wurde
[kresp0/ebasic](https://github.com/kresp0/ebasic/tree/404a5152d1a4744d9a7b96374c2fc10c6a9cc493)
auf Stand `404a5152`. Das Projekt verwendet den Z80-Assembler-Interpreter
[BBCZ80](https://github.com/rtrussell/BBCZ80) von R. T. Russell und ergänzt
eine Genio-spezifische Betriebssystemschicht. Das fertige Image ist ein
32-KiB-Modul mit zwei 16-KiB-Seiten im Fenster `0x8000`; Umschaltung und
RAM-Trampoline sind Genio-spezifisch. Der Standard-Build weist dort 5.501
Bytes für Programme **und Variablen** aus, die experimentelle
Super-Memoria-Variante 4.413 Bytes. Die beiden ROM-Seiten sind insbesondere
in letzterer nahezu voll. Diese Zahlen sind keine Speicherbudget-Zusage
für eine 6000er-Portierung.

| Fähigkeit | eBASIC / Genio | VGL BASIC / GL6000SL |
| --- | --- | --- |
| Sprache | Integer, 40-Bit-Gleitkomma, Strings, Arrays, Prozeduren/Funktionen, `INKEY`, Inline-Z80-Assembler | 26 Integer-Variablen, bewusst kleiner Funktionsumfang, keine String-/Array-Variablen |
| Anzeige | Editor für 20×4 Zeichen; Grafikfenster 20×16 Pixel über LCD-Sonderzeichen | 240×100-Pixel-Framebuffer, Text, Zeichenfunktionen und acht 8×8-Software-Sprites |
| Speicherung | Standardimage ohne Dateisystem; experimentelles SMFS mit separater Super-Memoria-Karte | Zwei flüchtige 2-KiB-Puffer; `CSAVE`/`CLOAD` zum externen Gerät, noch ohne bestätigten Hardwaretest |
| Hardware | Genio-Ports, Genio-Firmware-Interrupt und -RAM-Adressen | Eigene 6000er-Treiber und Banking; `KEY()` und OFF-Abfrage bereits vorhanden |

Eine Portierung sollte den BBCZ80-Kern und seine Betriebssystem-Einstiege
isolieren und dann **LCD/Texteditor, Tastatur, OFF, Sound/Zeit,
Bankwechsel, Dateizugriff und RAM-Layout** ersetzen. Die vorhandenen
VGLDK-Routinen und Sprite-Algorithmen sind Ausgangspunkte, aber C↔Assembler-
Aufrufkonventionen, Speicherbesitz und Interpreter-Erweiterungspunkte müssen
explizit angepasst werden. Sprites sind Softwareblits, keine belegte
6000er-Hardware-Spriteeinheit. eBASIC-Grafik verwendet eine andere
Koordinatenkonvention und ein viel kleineres Fenster; Semantik,
Clipping, Wertebereiche und Zusammenspiel mit Text sind neu festzulegen.
Vor einem Wechsel des Interpreters Kompatibilität von bestehenden
VGL-BASIC-Programmen und deren Sprite-/Tastenbefehlen testen: ähnliche
BASIC-Syntax bedeutet keine Binär- oder Sprachkompatibilität.

Für einen ersten Vergleich: gleicher einfacher Arithmetik-/Schleifentest,
Zeileneditor, `INKEY`/`KEY()`, OFF, Pixel/8×8-Sprite und Save/Load;
jeweils Codegröße pro Bank, Daten-/Stackbedarf und echte Reaktion messen.
Danach entscheiden zwischen **VGL BASIC erweitern**, **BBCZ80 portieren
und VGL-Funktionen ergänzen** oder getrennten Images. Der aktuelle Stand ist
noch kein Grund, eine der Optionen als bereits funktionierend auszugeben.

Die [eBASIC-README](https://github.com/kresp0/ebasic/blob/404a5152d1a4744d9a7b96374c2fc10c6a9cc493/README.md)
enthält widersprüchliche Angaben: Einerseits steht dort, nichts von EBASIC
sei auf echter Hardware gelaufen; andererseits berichtet sie konkrete
Hardwareerfahrungen mit der SM-Variante und häufige Hänger beim Modulwechsel.
Belastbar ist damit: umfangreiche MAME-Tests werden beschrieben, der genaue
Hardware-Teststand muss beim Autor geklärt werden; **kein GL6000SL-Test ist
belegt**. Ein Modulwechsel im eingeschalteten Zustand ist kein empfohlener
Test und laut Quelle nicht als sicher nachgewiesen.

**Lizenzen:** Eigene eBASIC-Dateien stehen laut README unter
[0BSD](https://github.com/kresp0/ebasic/blob/404a5152d1a4744d9a7b96374c2fc10c6a9cc493/LICENSE),
BBCZ80 unter
[zlib](https://github.com/kresp0/ebasic/blob/404a5152d1a4744d9a7b96374c2fc10c6a9cc493/bbcz80/licence.txt);
Herkunft, Lizenzhinweise und Kennzeichnung von Änderungen erhalten. Das
VGLDK-Repository enthält [GPLv3](../LICENSE). Vor Verteilung einer
Kombination alle betroffenen Dateien und Bedingungen prüfen. Der Name
„BBC BASIC“ ist laut eBASIC-Quelle nicht ohne Weiteres auf abgeleitete Werke
übertragbar; ein eigener Projektname ist sinnvoll.

## OneROM: ROM ja, RAM nur mit zusätzlichem Nachweis

[OneROM](https://onerom.org/) emuliert ROM-/EPROM-/EEPROM-Typen. Die aktuelle
[Fire-Familie](https://github.com/piersfinlayson/one-rom#hardware) verwendet
RP2350 und bietet 24-, 28-, 32- und 40-Pin-Varianten. ROM-Daten liegen zur
Ausgabe im internen SRAM und werden per PIO/DMA über den Bus bereitgestellt.
Das ist **internes Arbeits-RAM des OneROM**, nicht automatisch ein vom Z80
beschreibbarer RAM-Chip. Ein ROM-Image lässt sich per USB aktualisieren;
`poke live` verändert den laufenden Inhalt, dessen Änderungen laut
[CLI-Dokumentation](https://github.com/piersfinlayson/one-rom/blob/main/docs/CLI-MANUAL.md)
nicht automatisch einen Neustart überdauern.

**Wichtige Dokumentationsgrenze:** Die OneROM-README nennt auch „some SRAM“,
die [Chip-Tabelle](https://github.com/piersfinlayson/one-rom/blob/main/docs/CHIP-TYPES.md)
listet 6116 als unterstützt und 62256 als nicht unterstützt; gleichzeitig
nennen CLI-Dokumentation und
[Changelog](https://github.com/piersfinlayson/one-rom/blob/main/CHANGELOG.md)
Einschränkungen für die aktuelle Firmware, und ein
[offenes RAM-Mode-Issue](https://github.com/piersfinlayson/one-rom/issues/340)
beschreibt einen deaktivierten älteren Ansatz und noch ausstehende Arbeiten.
Die Quellen sind also nicht eindeutig genug für eine pauschale Aussage über
**alle** Versionen. Für die gewünschte Kombination „ROM plus vom GL
beschreibbares RAM auf einem OneROM“ ist im hier untersuchten aktuellen
Stand **keine einsatzbereite, für GL6000SL belegte Lösung nachgewiesen**.
Empfehlung: OneROM für ROM vorsehen und für nutzbares RAM zunächst einen
separaten SRAM-Baustein mit sauberer Selektion planen. Host-Beschreibbarkeit
einer konkreten späteren OneROM-Version separat nachweisen; ohne
Schreibsignal am Steckplatz hilft auch diese nicht.

**62256 und mögliche Multicart-Architektur:** Der Super-Speicher enthält
einen `KM62256BLG-10`, also 32 KiB SRAM. OneROM führt den passenden
62256-Typ mit 28 Pins und `/WE` an Pin 27 in seiner
[Chipdefinition](https://github.com/piersfinlayson/one-rom/blob/main/rust/config/json/chip-types.json);
laut [Changelog](https://github.com/piersfinlayson/one-rom/blob/main/CHANGELOG.md)
wird er im aktuellen Stand aber noch nicht als RAM bedient. Eine Definition
ist kein funktionierender Ersatz; auch Timing, Versorgung und
Batteriepufferung des konkreten Aufbaus wären zu prüfen.

Als Alternative könnte ein RP2350 ROM und WLAN-Dienste bereitstellen und
ein echter SRAM den beschreibbaren Speicher übernehmen. Der 6000SL bleibt
dabei Bus-Master; eine geeignete Auswahllogik müsste ROM, SRAM und
gegebenenfalls WLAN-Register eindeutig auswählen und Buskonflikte
verhindern. Der SRAM könnte seine Zugriffe direkt erhalten, ohne dass
der RP2350 jedes Byte weiterleitet. Adressbereiche, Banksteuerung, Pegel,
Timing und Stromversorgung sind für den 6000SL noch nicht nachgewiesen.
Ein batteriegepufferter SRAM könnte Daten erhalten; RP2350-Arbeits-RAM
ist dagegen flüchtig. Eine Hintergrundsicherung in Flash wäre eine
denkbare Alternative, muss aber Timing und begrenzte Schreibzyklen
berücksichtigen und kann beim Ausschalten ungesicherte Änderungen verlieren.

### RBCP: Kommunikation über ROM-Lesezugriffe

Das [ROM Bus Control Protocol, RBCP](https://github.com/piersfinlayson/rom-bus-control-protocol/blob/main/spec/rbcp.md)
überträgt Befehle vom Host als bestimmte Folgen von ROM-**Leseadressen**.
Das Gerät erkennt diese Adressen und stellt Antworten im ROM-Datenbereich
für weitere Lesezugriffe bereit. Dazu ist keine separate Schreibleitung
nötig. OneROM implementiert es mit dem
[Host-Control-Plugin](https://github.com/piersfinlayson/one-rom/blob/main/plugins/user/host-control/README.md).
Referenz-Hostcode existiert unter anderem für 6502 und 68000, aber eine
fertige GL6000SL-/Z80-Lösung ist hier nicht bekannt.

Ein möglicher erster Test wäre ein eigenes 6000SL-Cartridgeprogramm, das
eine RBCP-Sitzung startet, die Gerätekennung abfragt und anzeigt. Zuvor
müssen konkrete OneROM-Hardware, Firmware- und Plugin-Kompatibilität,
Adressabbildung, Bankauswahl und Timing geprüft werden; der Test am realen
6000SL steht aus. Die derzeit funktionierende ROM-Konfiguration sollte
vor einer Firmwareänderung gesichert werden.

Das Plugin dokumentiert außerdem Datenübertragung über Pipes und OneROM-USB:
Host-Ausgaben laufen über den Logkanal und können sich mit OneROM-Logs
vermischen; die USB- und Plugin-Konfiguration muss passen. Das könnte
später ein alternativer PC-Übertragungsweg für den Dumper sein, ist aber
noch nicht portiert oder getestet. Ein WLAN-Dienst wäre eine mögliche eigene
Erweiterung, weder RBCP noch das Plugin liefern automatisch WLAN.
RBCP ersetzt auch keinen transparent beschreibbaren Super-Speicher: Es
erfordert speziell dafür geschriebene Hostsoftware und ist kein Nachweis,
dass vorhandene RAM-Software unverändert funktioniert.

Für einen Prototyp ist ein zum tatsächlich verwendeten ROM-Chip passender
OneROM-Typ und eine passende Konfiguration für Adressleitungen, Chip-Select,
Polarität und ROM-Banken zu wählen. Ein AT28C256-Image allein beweist
keine passende OneROM-Steckerbelegung. Manche Kombinationen benötigen
Zusatzleitungen oder abweichende Versorgung:
[Kompatibilität](https://github.com/piersfinlayson/one-rom/blob/main/docs/COMPATIBILITY.md),
[Pegel und Einschalten](https://github.com/piersfinlayson/one-rom/blob/main/docs/VOLTAGE-LEVELS.md).
Buslast, Einschaltverhalten und Antwortzeit müssen am 6000er gemessen werden;
ein OneROM-Header oder Plugin ist noch keine fertige ESP-WLAN-Schnittstelle.

### One ROM Lab als Testwerkzeug

[One ROM Lab](https://github.com/piersfinlayson/one-rom/blob/main/rust/lab/README.md)
ist eine alternative Firmware für ein One ROM Fire. Sie steuert einen
extern angeschlossenen ROM-Chip und kann diesen auslesen, wiederholt auf
stabile Daten prüfen und seine Datenbus-Freigabe bei Abwahl testen. Die
Ausgabe erfolgt über eine USB-Seriellkonsole; ein zweites One ROM kann
ebenfalls als Prüfling dienen. Mit einem geeigneten Aufbau könnte das
beim Prüfen eines ausgebauten Cartridge-ROMs oder des OneROM helfen.

Lab ist **kein passiver Logic Analyzer**, erfasst keine laufenden
6000SL-Cartridge-Zugriffe und ermittelt nicht automatisch die 36-polige
Belegung. Auch ist es keine fertige ROM/RAM/WLAN-Firmware. Beim
Flashen ersetzt Lab die normale OneROM-Firmware; zum Spielen/Booten muss
die geeignete normale Firmware wiederhergestellt werden. Vorher
Boardvariante, Firmware, Konfiguration und Images sichern und den
Rückweg prüfen. Auf dem Foto scheint das vorhandene Board zur Fire-Familie
zu gehören; die exakte Variante und Lab-Unterstützung sind noch zu
bestätigen.

Der vorhandene ZIF-Sockel ist als **OneROM-Einsatz in der Cartridge**
verdrahtet und kein automatisch geeigneter Prüfsockel für Lab. Zum Lesen
wäre ein separater, nach Datenblatt passender Sockel/Adapter mit geklärter
Pinbelegung, Versorgung, Pegeln und Chip-Select nötig. Lab treibt
Leitungen aktiv: keine Testverdrahtung am eingeschalteten oder mit
Stromquellen verbundenen 6000SL. Signalpegel, Versorgung und Rückspeisung
vor jeglicher Verbindung prüfen. Nur falls das ursprüngliche Cartridge-ROM
noch vorhanden ist, kommt dessen Auslesen infrage.

## Ausgangsbasis im VGLDK

Das [GL6000SL-CRT0](../include/arch/gl6000sl/cart_crt0.s) legt den Einstieg
bei `0x8000` an und beginnt mit `55 AA 59 45` für den Autostart. Es springt
über `vgldk_init()` nach `main()`. Der
[LCD-Treiber](../include/arch/gl6000sl/lcd.h) verwendet 240 × 100 Pixel,
1 Bit pro Pixel, und standardmäßig einen Framebuffer ab `0xE000`
(3.000 Bytes). Die Tastatur läuft über den
[GL6000SL-Treiber](../include/arch/gl6000sl/keyboard.h). Die OFF-Taste muss
die Anwendung selbst erkennen und dann
[`poweroff()`](../include/arch/gl6000sl/system.h) aufrufen; das Abschalten
wurde an einem echten GL6000SL bestätigt
([Notizen](2026-11-28_gl6000sl_poweroff_session.md)).

[VGL BASIC](../examples/basic/basic.c) speichert Zeilen als Klartext: je
2.048 Bytes für Programm und flüchtiges `SAVE`-Backup. `KEY()` fragt
nichtblockierend ab; acht 8×8-Software-Sprites und Zeichenbefehle nutzen den
Framebuffer. Es gibt 26 vorzeichenbehaftete 16-Bit-Variablen, aber keine
String- oder Array-Variablen. Details und Befehle stehen in der
[BASIC-Anleitung](../examples/basic/README.md). Der
[Makefile](../examples/basic/Makefile) erzeugt ein 32-KiB-Cartridge-Image.
**Die Größe der Image-Datei ist nicht automatisch ein durchgehend nutzbares
32-KiB-CPU-Fenster.** Linker-Map, tatsächlich ausgeführte Adressen und
Bank-Umschaltung müssen zusammen geprüft werden.

Größere Programmpuffer wurden bereits erfolglos ausprobiert; insbesondere
zwei auf 4 KiB vergrößerte Puffer drängten Daten zu nahe an LCD/Stack.
Auch frühere Tokenisierungs- und LIST-Experimente scheiterten auf Hardware
([BASIC-Sitzungsnotizen](2026-09-22_basic_interpreter_session.md)).
Für mehr Speicher daher nicht einfach `PROGRAM_SIZE` erhöhen: erst
Linker-Map, Stack-Höchststand, LCD und Bankbelegung vermessen und anschließend
gezielt zusätzlichen Speicher einbinden.

## Speicher und Banking: Modell statt Schaltplan

Das [VGLDK-Systemheader](../include/arch/gl6000sl/system.h) und der
[MAME-Prestige-Treiber](https://github.com/mamedev/mame/blob/master/src/mame/vtech/prestige.cpp)
beschreiben ein bankgeschaltetes Z80-System. MAME ist ein nützliches Modell,
aber sein Quelltext nennt Banking und Cartridges selbst noch unvollständig.
Ein Prestige-PCB oder ein emulierter Kartentyp beweist weder das Pinout noch
die Betriebsbedingungen des konkreten deutschen GL6000SL.

| CPU-Fenster | MAME-Modell / VGLDK-Notizen |
| --- | --- |
| `0000–3FFF` | 16 KiB, interne ROM-Bank; Bankregister `0x50` |
| `4000–7FFF` | 16 KiB, ROM-/Cartridge-Bank; `0x51` |
| `8000–BFFF` | 16 KiB, ROM-/Cartridge-Bank; `0x52`; hier liegt der Cartridge-Einstieg |
| `C000–DFFF` | 8 KiB RAM-Fenster; `0x53` |
| `E000–FFFF` | 8 KiB RAM-Fenster; `0x54`, darunter der verwendete LCD-Framebuffer |

`0x55` steuert im MAME-Modell u. a. die Kartenauswahl; sein RAM-Modus
behandelt ausgewählte Cartridge-Fenster als schreibbar. Es gibt dort eine
ROM-/RAM-Cartridge-Auswahl und Hinweise auf eine originale 32-KiB-RAM-Karte.
**Das ist ein starkes Indiz für weitere Untersuchungen, kein Beweis**, dass
eine kombinierte ROM-/RAM-Karte gleichzeitig funktioniert oder welche
Schreibsignale tatsächlich am GL6000SL-Stecker anliegen.
Die [Standalone-Initialisierung](../include/arch/gl6000sl/standalone_crt0.s)
enthält ein experimentell ermitteltes Banking-Beispiel; Werte und Ablauf
nicht ungeprüft auf eine neue Karte übertragen.

Besonders wichtig: Ein laufender Interpreter darf sich beim Umschalten nicht
den eigenen Code, Rücksprungadresse oder benötigte Daten ausblenden. Mögliche
Lösungen sind getrennte CPU-Fenster oder kleine Umschaltroutinen in
unabhängigem RAM; beides ist erst zu entwerfen und zu testen. Auch ein großer
physischer SRAM-Chip erzeugt nicht automatisch einen großen, flachen
BASIC-Adressraum. Für Programme über mehrere Banken braucht BASIC explizite
Bankverwaltung bzw. Kopierpuffer; normale 16-Bit-Zeiger bleiben auf das
gerade eingeblendete Fenster beschränkt.

## WLAN: Cartridge-Port bevorzugt, Parallelport als Referenz

### Über den Cartridge-Port: Vorschlag, noch nicht nachgewiesen

```text
GL6000SL-Cartridge-Anschluss
       |
       +-- Adress-/Steuerdekodierung und getrennte Chip-Selects
       |       +-- OneROM / ROM: Start und BASIC-Code
       |       +-- SRAM: schneller, flüchtiger Arbeitsspeicher
       |       +-- Register/FIFO: Status, Daten, Kommandos
       |
       +-- geeignete Bustreiber/Pegelwandlung -- ESP32 oder ESP8266
                                                  |
                                             WLAN + Flash
```

Diese Darstellung ist funktional, **keine Pinbelegung**. Vor dem Schaltplan
müssen insbesondere verfügbare Adressleitungen, Datenbus, Lese- und
Schreibstrobe, Chip-Select, Bankbits, Reset, Versorgung und Timing gemessen
werden. Ein `/WAIT`-Signal und die Möglichkeit, I/O-Adressen zu dekodieren,
sind nicht vorausgesetzt. Nur wenn Schreibzyklen den Stecker erreichen, kann
ein SRAM oder ein schreibbares Datenregister direkt bedient werden.

Ein ESP soll WLAN, Weboberfläche und dauerhafte Dateien bedienen; der Z80
fragt ein **schnelles, gepuffertes und deterministisches** Hardware-Interface
ab. Bus-Lesezyklen dürfen nicht davon abhängen, dass WLAN-Firmware oder ein
ESP-Interrupt innerhalb einer angenommenen Z80-Zykluszeit reagieren. Deshalb
zunächst Register/Latches/FIFO und Statusbits, gegebenenfalls CPLD oder
dedizierter Buscontroller, nach gemessenem Timing dimensionieren. Ohne
nachgewiesenen Wait-Mechanismus müssen Lesedaten rechtzeitig bereitliegen.
Das Protokoll sollte Busy/Ready, Längen, Timeout, Prüfsumme, Fehler und
Wiederholung unterstützen. ESP32 und ESP8266 sind **nicht 5-V-tolerant**;
Pegel, Richtung, Hi-Z bei Reset und ausgeschaltetem Gerät, Stromspitzen und
Rückspeisung sind vor Anschluss zu klären. Der ESP braucht eine passende
3,3-V-Versorgung; die Stromreserve des Cartridge-Anschlusses ist unbekannt.

Die vorhandenen [BusBuddy](../include/driver/busbuddy.h)- und
[Bus-Ficker](../include/driver/busficker.h)-Treiber zeigen ein mögliches
Memory-Mapped-I/O- und Frame-Konzept, berichten aber ausdrücklich von
unzuverlässigen Les-/Schreibsignalen. Der dortige `OUT (3)`-Bankwechsel und
`0xA000` sind **kein nachgewiesenes GL6000SL-Pinout oder -Registerdesign**.
Sie dienen als Ideenquelle, nicht als direkt übernehmbarer Treiber.

### Über den Parallelport: vorhandener Vergleichspfad

Der [Wemos BASIC Store](../examples/basic/esp_basic_store/README.md) bietet
ESP8266-Firmware, Webeditor, WLAN und LittleFS-Slots; BASIC sendet bzw.
empfängt Text mit `CSAVE`/`CLOAD` über Soft-UART. Der ESP32-Pfad ist vorhanden,
aber für diese Wemos-Änderung weder kompiliert noch auf Hardware geprüft.
Das Protokoll hat keine Prüfsumme, kein ACK und keine Wiederholung;
`CLOAD` löscht das aktuelle Programm vor dem Empfang. Die
[Anschluss- und Testhinweise](2026-11-29_wemos_basic_session.md) erläutern
Pegelwandler, getrennte Versorgung, mögliche Rückspeisung und die noch
ausstehenden Tests. Das Webinterface hat keine Anmeldung; nur in einem
vertrauenswürdigen Netz betreiben.

Der Parallelport ist damit ein nützlicher **Test- und Fallbackpfad**, jedoch
keine fertige Lösung für die gewünschte freie parallele Schnittstelle.
Eine Cartridge muss ein eigenes physisches Interface und einen angepassten
BASIC-Treiber erhalten; dieselbe ESP-Firmware funktioniert nicht automatisch
an einem Memory-Mapped-Register.

## Empfohlener Versuchsplan und Entscheidungspunkte

1. **Bestandsaufnahme ohne Modifikation:** exaktes GL6000SL-Modell, vorhandene
   Cartridge(s), Steckermechanik und Stromversorgung dokumentieren. Mit
   Durchgangsprüfer und geeigneten Messmitteln Pinbelegung, Masse, Spannung
   und mögliche Stecker-Kodierung klären; Spiegelung der Steckerseiten
   beachten. Keine Fremdspannung an unbekannte Pins anlegen.
2. **Bekanntes ROM als Referenz:** mit einem bekannten VGLDK-Cartridge-Image
   Boot, Header und Lesesignale bei ausgeschaltetem/eingeschaltetem Gerät
   verfolgen. Bei 16-KiB-Grenzen prüfen, welche physischen Adress- und
   Bankleitungen wirklich wechseln. Anschluss stromlos herstellen.
3. **RAM separat beweisen:** Signale und Zugriffszeiten messen; erst dann
   SRAM mit eindeutigem Chip-Select und definiertem Schreibschutz aufbauen.
   Unterschiedliche Testmuster, Adress-Aliasing, Bankwechsel, Reset und
   Wiederanlauf prüfen. Batteriegepuffertes SRAM wäre eine weitere Option,
   benötigt aber gesondertes Schutz-/Stromkonzept und ist nicht automatisch
   dauerhaft.
4. **ROM und RAM kombinieren:** nachweisen, dass beim Boot der ROM-Header
   sichtbar ist, die CPU Code sicher weiter ausführen kann und RAM-Schreiben
   weder ROM noch andere Fenster beeinflusst. Buskonflikte und Hi-Z bei
   Reset/Power-off testen. Falls das nicht gelingt, ist OneROM + SRAM auf
   derselben Platine zwar mechanisch möglich, aber funktional noch offen.
5. **ESP-Interface ergänzen:** zunächst ohne WLAN deterministisch Register,
   FIFO, Ping, Timeouts und viele wiederholte Übertragungen testen; danach
   WLAN und persistente Dateien hinzufügen. Ggf. separate Versorgung wählen,
   bis das Strombudget des GL vermessen ist.
6. **BASIC-Entscheidung anhand von Messungen:** VGL BASIC und eBASIC mit
   identischen Programmen vergleichen; ROM-/RAM-Bedarf, Datentypen,
   Geschwindigkeit, Editor, Fehler und Lizenzen prüfen. Erst danach
   Interpreter wählen und Grafik, Tastatur, OFF, Speicher und Netzwerk
   portieren. Schließlich echte Programme, Stromzyklen, Fehlübertragungen,
   fehlendes WLAN und Datenverlustfälle auf Hardware testen.

Vor einem PCB-Entwurf bleiben als Mindestfragen: Ist `/WR` verfügbar? Welche
Cart-Bankbits und Chip-Selects liegen tatsächlich an? Gibt es einen sicheren
separaten ROM- und RAM-Bereich? Wie schnell muss das Interface antworten?
Welche Spannungen und wie viel Strom liefert der Steckplatz? Wie wird beim
Reset/Power-off Bus- und Rückspeisekonflikt verhindert? Wie viel Platz bietet
das Gehäuse? Bis zu belastbaren Messungen sind Bauteilauswahl und konkrete
Verdrahtung offen.

## Fortsetzung: vorhandene Hardware und Messvorbereitung

Stand der Unterhaltung vom 30. November 2026:

- Vorhanden sind ein GL6000SL, eine **originale RAM-Cartridge**, eine
  Opfercartridge mit OneROM, auf der bereits eigener Code auf dem 6000SL
  läuft, und ein Multimeter. Ein Logic Analyzer ist noch nicht vorhanden.
  Der zunächst als vorhanden genannte USB-Seriell-Adapter ist laut späterer
  Korrektur des Nutzers doch nicht vorhanden.
- Ziel bleibt eine kombinierte Cartridge mit ROM, vom Z80 beschreibbarem RAM
  und WLAN, möglichst ohne dauerhaft belegten Parallelport. Ihre Machbarkeit
  und konkrete Schaltung sind noch nicht nachgewiesen.
- Die originale RAM-Cartridge ist ein besonders gutes Vergleichsstück:
  Fotos von Cartridge und Platine liegen inzwischen vor; siehe den folgenden
  Abschnitt. Fotos der 6000SL-Hauptplatine und des Parallelports fehlen noch.
  Die Kontaktseiten und Blickrichtung eindeutig kennzeichnen. Vor Eingriffen
  gegebenenfalls vorhandene Daten sichern; eine Stützbatterie könnte sie
  erhalten.
- Erst stromlos, ohne Netzteil und Gerätebatterien, Durchgangsprüfungen und
  Leiterbahnverfolgung planen. Keine Fremdspannung an unbekannte Kontakte
  legen; Messungen unter Spannung erst nach sicherer Identifikation und
  geeignetem Messaufbau. Keine Cartridge im eingeschalteten Zustand wechseln.
  Ein Durchgang allein identifiziert die logische Funktion noch nicht.
- OneROM-Testprogramm und originale RAM-Cartridge können bei nur einem
  Steckplatz nicht ohne Weiteres gleichzeitig betrieben werden. Die
  RAM-Cartridge kann zunächst separat mit der Originalsoftware und durch
  Messungen untersucht werden. Ein möglicher Zwischenadapter oder gemeinsame
  ROM-/RAM-Hardware erfordert später einen eigenen Entwurf; nichts unter
  Spannung umstecken.

### Logic Analyzer und Parallelport

Für den Cartridge-Bus sind **16 Kanäle** komfortabler als acht, weil Daten-,
Adress- und Steuersignale gleichzeitig beobachtet werden sollen. Auch 16
Kanäle erfassen nicht zwingend alle Leitungen gleichzeitig; gegebenenfalls
mehrere reproduzierbar getriggerte Messungen durchführen. Eine konkrete Option
ist der [DSLogic Plus](https://www.dreamsourcelab.com/product/dslogic-series/):
Der Hersteller nennt 16 Kanäle, bis zu 400 MS/s und Z80-Dekodierung. Die
Höchstwerte gelten nicht automatisch gleichzeitig für alle Kanäle und
Betriebsarten. Vor dem Kauf Datenblatt, Software/PC-Kompatibilität,
Tastköpfe und insbesondere zulässige Eingangsspannungen und Schaltschwellen
für die noch zu messenden GL-Pegel prüfen. 50–100 MS/s bei ausreichend
Kanälen ist ein sinnvolles erstes Ziel, aber keine Garantie für genaue
Timingmessungen. Ein Analyzer misst digital; ein Oszilloskop ist bei
unbekannten Flanken und Signalqualität ergänzend hilfreich. Passende
Messklemmen und ein sicher zugänglicher Messpunkt oder ein späterer
Breakout sind ebenso wichtig wie das Gerät selbst.

Der Parallelport ist für die Untersuchung **optional**, kann aber
Diagnosedaten an einen PC übertragen: OneROM-Testprogramm sendet per
Software-UART, USB-Seriell-Adapter empfängt, PC speichert eine Textdatei,
die anschließend zur Auswertung geteilt wird. Kleine Ergebnisse können
alternativ auf dem Display erscheinen und fotografiert werden. Der
[Softserial-Treiber](../include/arch/gl6000sl/softserial.h) und
[BASIC-Seriellhinweise](../examples/basic/README.md) sind Ausgangspunkte,
aber konkrete Pinbelegung, Timing und Pegel müssen am eigenen Gerät geprüft
werden. Ein gewöhnliches USB-Druckerkabel ersetzt einen TTL-Seriell-Adapter
nicht automatisch. Für die spätere Verdrahtung können ein passender
DB25-Breakout und gegebenenfalls eine geeignete Pegelwandlung nötig sein;
Adaptertyp und elektrische Eigenschaften zuerst klären. Keine unbekannten
oder unverträglichen Pegel direkt verbinden, Versorgung und mögliche
Rückspeisung beachten.

### Lokales VS Code statt Codespace

Mit **lokal installiertem VS Code** und lokal geklontem Repository laufen
Terminalbefehle auf dem eigenen PC. Ein dort angeschlossener und vom
Betriebssystem erkannter USB-Seriell-Adapter kann dann grundsätzlich über
den lokalen Port (z. B. `COM3` oder `/dev/ttyUSB0`) angesprochen werden:
mit passenden Treibern, Berechtigungen und nur einem aktiven Portbenutzer.
Copilot kann geeignete lokale Befehle vorschlagen bzw. mit den verfügbaren
Berechtigungen ausführen; automatischer oder unbegrenzter Hardwarezugriff
ist dadurch nicht garantiert.

Wird dagegen VS Code Desktop **mit einem Codespace verbunden**, laufen die
Workspace-Terminalbefehle weiterhin im entfernten Codespace; der lokale
USB-Port ist dort nicht automatisch sichtbar. Alternativ lokal erfassen und
die Datei in die Sitzung hochladen. Für die nächste Sitzung Betriebssystem,
gegebenenfalls einen geeigneten USB-Seriell-Adapter und den Messaufbau
festlegen.

## Fotoauswertung und Arbeitsannahme für die Fortsetzung

Stand: Unterhaltung vom 30. November 2026, nach Upload der Fotos. **Die
folgende Massezuordnung ist nicht gemessen.** Der Nutzer konnte noch nicht
messen und möchte zunächst unter der Annahme weiterarbeiten, dass sie
zutrifft. Diese Annahme ist später ausdrücklich nachzumessen; sie darf nicht
als Hardwarebestätigung oder als Grundlage für eine Versorgung/Verdrahtung
gelten.

### Was bereits bekannt ist

- **Erfahrung des Nutzers:** Sein originaler Super-Speicher wurde am 6000SL
  mit dem eingebauten BASIC und der eingebauten Textverarbeitung zum
  Speichern und Laden benutzt. Damit sind Lesen und Schreiben mit dieser
  Kombination praktisch belegt, nicht aber die Pinbelegung, die volle
  Kapazität, die für eigene Programme nötigen Bankregister oder der
  gleichzeitige Betrieb mit ROM.
- **Foto:** Das [Etikett](superspeicher_zu_oben.jpg) nennt Genius LEADER
  2000/2000 Plus. Der Nutzer berichtet, dass das Modul auch am 6000SL
  funktioniert; dies ist ein starkes Indiz für kompatible, vom Modul benutzte
  Anschlüsse, aber kein Beleg für sämtliche Kontakte oder Bankregister.
- **Foto und Bauteilbezeichnung:** Auf der
  [Super-Speicher-Platine](superspeicher_offen_unten2.jpg) ist
  `KM62256BLG-10` zu lesen. Der
  [Bauteileintrag](https://www.datasheetarchive.com/?q=km62256blg-10)
  bezeichnet ihn als 32K × 8 SRAM, also physisch 32 KiB. Ob und wie ein
  eigenes 6000SL-Programm alle Zellen erreicht, bleibt zu testen. Im
  Genio-Modul ist laut Projekt ein anderer 32K × 8 SRAM verbaut.
- **Foto:** Die Cartridge-Platine zeigt zwei Reihen mit je 18
  Stecker-Lötpunkten. Auf der [anderen Seite](super_speicher_offen_oben.jpg)
  sind weitere Bauteile und die Kabel zum Batteriefach sichtbar. Laut
  [Rückseitenetikett](superspeicher_zu_unten.jpg) ist eine CR2025 vorgesehen.
  Der Nutzer bestätigte eine eingelegte Batterie; die Daten sind laut Nutzer
  unwichtig bzw. bereits gesichert.
- **Foto und Nutzererfahrung:** Das geopferte
  [Schreibmaschinenkurs-Modul mit OneROM im ZIF-Sockel](onerom_zu_oben.jpg)
  führt bereits eigenen Code am 6000SL aus. Die
  [Verdrahtung und Lötpunkte](onreom_offen_unten2.jpg) dienen als zweite
  Referenz. Die sichtbaren Drähte allein beweisen weder die vollständige
  Kontaktbelegung noch eine RAM-Unterstützung des OneROM.

### Einzelne Hypothese: Masse

Bezug ist das Foto [superspeicher_offen_unten2.jpg](superspeicher_offen_unten2.jpg):
Stecker oben, SRAM-Chip unten. In der dem Chip näheren der beiden
Stecker-Lötpunktreihen erscheint der **fünfte Lötpunkt von links** optisch
mit dem linken Anschluss der oberen SRAM-Pinreihe verbunden. Beim
angenommenen üblichen 28-Pin-SRAM-Pinout wäre dies Pin 14 (GND); die
Punktmarkierung am Chip dient dabei als Orientierungshilfe, ist aber vor
einer Messung nochmals gegen das konkrete Datenblatt zu prüfen.

Die `36`-Markierung am linken Ende dieser Reihe legt bei absteigender
Nummerierung Steckerkontakt **32** für den fünften Lötpunkt nahe. Das
[Genio-Cartridge-Interface](https://github.com/flow1986/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/docs/firmware/CARTRIDGE_INTERFACE.md)
nennt ebenfalls Kontakt 32 als GND. Übereinstimmung von
Kontaktzählrichtung, sichtbarer Leiterbahn und SRAM-Pin ist **nur eine
Arbeitshypothese**, kein Durchgangstest. Der Nutzer hat diese Verbindung
**nicht gemessen**. Die Foto-Zählung ist außerdem nicht automatisch
gleichzusetzen mit der Blickrichtung auf den Gerätestecker.

Später prüfen: Cartridge vom Gerät trennen; Batterie erst entfernen, wenn
Datenverlust akzeptiert ist, und verbleibende Spannung prüfen. Dann im
Durchgangsmodus genau den beschriebenen Lötpunkt gegen den identifizierten
SRAM-GND-Pin prüfen und das Ergebnis mit Fotoorientierung dokumentieren.
Keine benachbarten Pins mit der Messspitze überbrücken. Vorher kein
Widerstands-/Durchgangstest an der noch batterieversorgten Platine.

### Weitere Fotokandidaten ohne Messung

Eine vergrößerte Betrachtung beider Platinenfotos
([1](superspeicher_offen_unten1.jpg),
[2](superspeicher_offen_unten2.jpg)) legt außerdem folgende Leiterbahnen
nahe. Orientierung: Stecker oben, Chip unten; die **chipnähere** der beiden
Stecker-Lötpunktreihen von links ab 1 zählen. Die Chipnummerierung setzt
voraus, dass die sichtbare Punktmarkierung oben rechts Pin 1 markiert und
oben von rechts nach links bis Pin 14 gezählt wird.

| Stecker-Lötpunkt, chipnähere Reihe | Vermuteter SRAM-Pin | Übliche Funktion | Status |
| --- | --- | --- | --- |
| 5. von links | 14 | GND | Fotoannahme, nicht gemessen |
| 6. von links | 13 | Daten I/O2 | Fotoannahme, nicht gemessen |
| 7. von links | 12 | Daten I/O1 | Fotoannahme, nicht gemessen |

Die Funktionszuordnung ist ein Abgleich mit einem
[62256-Bibliothekssymbol](https://github.com/krzys9876/ZX_Spectrum_diy/blob/master/Kicad5/Memory_RAM.lib),
nicht die Prüfung des konkreten Samsung-Datenblatts. I/O1 und I/O2 sind
**SRAM-Pinbezeichnungen**; damit ist noch nicht nachgewiesen, dass sie den
gleichnamigen CPU-Datenbits entsprechen. Die mutmaßliche Zuordnung von
Kontakt 32 zum fünften Lötpunkt setzt darüber hinaus die noch unbestätigte
Steckernummerierung voraus. Diese Tabelle ist eine Messliste, kein
Anschlussplan. Später jeden Eintrag einzeln mit Spannungsfreiheit und
Durchgangsprüfung kontrollieren; insbesondere nicht aus optischer Nähe auf
eine elektrische Verbindung schließen.

### Vergleich mit Genio und nächster Schritt

Das Genio-Projekt nennt für seinen 36-poligen Anschluss unter anderem
Kontakt 5 `/WR`, 33 `/RD`, 18 und 32 GND, 34 Versorgung und 35 vermutlich
Reset. Diese Angaben stammen aus dessen Board-Netzliste und einzelnen
Messungen; sie sind **keine verifizierte 6000SL-Pinbelegung**. Auf dem
Genio wurde die Super Memoria als zwei 16-KiB-Seiten getestet, mit
Bankwahl über Port `0x03`. Auf dem 6000SL nicht ungeprüft diesen Port oder
diese Bankwerte verwenden.

Als nächstes die übrigen sichtbaren Leiterbahnen des RAM-Chips und des
OneROM-Sockels mit konkretem Chipdatenblatt und eindeutiger Fotoorientierung
als **unbestätigte Kandidaten** aufnehmen, anschließend stromlos durchmessen.
Insbesondere `/WE`, `/OE`, Chip-Select, Adressleitungen, Datenleitungen und
Versorgung getrennt betrachten; Schaltungen mit Dioden/Widerständen nicht
allein aus einem Durchgangssignal interpretieren. Die Masseannahme ist nur
Ausgangspunkt, keine Erlaubnis, sie schon elektrisch zu verwenden.

Der Genio-[Super-Memoria-Test](https://github.com/flow1986/vtech-genio2000/tree/85d45b3c5fa1c5858021c58f48600e9034e781f1/examples/supermem-test)
ist eine Vorlage für spätere Dumps, Prüfsummen und Banktests über den
Druckerport; er ist wegen anderer Hardware nicht direkt für den 6000SL
geeignet. Sein Hot-Swap-Verfahren nicht ungeprüft übernehmen. Für
Diagnoseausgaben am PC muss erst ein geeigneter USB-TTL-Adapter beschafft
und nach gemessenen Pegeln angeschlossen werden.

## Hackaday- und Genio-Abgleich: PCB und vollständige Rev-D-Netzliste

### Fotovergleich der beiden Super-Speicher

Das [Foto des deutschen Moduls](superspeicher_offen_unten2.jpg) und das
[Genio-Super-Memoria-Foto](https://github.com/flow1986/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/photos/cartridge/03_super_memoria_open.jpg)
zeigen dieselbe Platinenkennzeichnung **`35 1531 00 701657 A`**, denselben
grundlegenden Leiterbahnverlauf und je einen 28-poligen SRAM. Das deutsche
Foto ist gegenüber dem Genio-Foto um 180 Grad gedreht. Bestückt sind
unterschiedliche SRAM-Typen: Samsung `KM62256BLG-10` beziehungsweise laut
Genio-Projekt Sharp `LH52256AN-70LL`. Die
[andere Seite des Genio-Moduls](https://github.com/flow1986/vtech-genio2000/blob/85d45b3c5fa1c5858021c58f48600e9034e781f1/photos/cartridge/04_super_memoria_board.jpg)
zeigt wie das [deutsche Foto](super_speicher_offen_oben.jpg) den Stecker,
die Batterieverkabelung und wenige weitere Bauteile.

Das ist ein deutlich stärkerer optischer Zusammenhang als nur ein ähnlich
aussehender Stecker: Die Fotos sprechen für dieselbe Platinenrevision. Der
Nutzer hat das deutsche Modul am 6000SL benutzt; das Genio-Projekt hat
Schreiben und zwei RAM-Seiten an seinem Genio gemessen. **Das ist noch kein
Durchgangstest an unserem Exemplar** und belegt weder identisches Banking
noch alle Kontaktfunktionen am 6000SL.

### Vollständige Steckernetz-Namen aus HotKeys Rev D

In den [Hackaday-Projektdateien](https://hackaday.io/project/166921-v-tech-genius-leader-precomputer-hacking)
liegt das [Rev-D-KiCad/Gerber-Archiv](https://cdn.hackaday.io/files/1669217141548064/VTechCartridge_RevD_20190731_KiCAD-Gerber.zip).
Die folgende Tabelle wurde aus `VTechCartridge.net`, Stecker `J9`, abgelesen;
das Footprint `VTech.pretty/EDGEPLUG_2x18.kicad_mod` enthält die
Kontakt-Nummerierung. Die Namen sind **die des Rev-D-Entwurfs**, kein
gemessenes Pinout des GL6000SL. `/` kennzeichnet im Entwurf aktiv-low
benannte Signale; `X` steht für nicht geklärte Funktionen.

| Kontakt | Rev-D-Netz | Kontakt | Rev-D-Netz |
| --- | --- | --- | --- |
| 1 | X1 | 19 | A15 |
| 2 | X2 | 20 | A12 |
| 3 | /X3 | 21 | A7 |
| 4 | X4 | 22 | A6 |
| 5 | /WR | 23 | A5 |
| 6 | D2 | 24 | A4 |
| 7 | D1 | 25 | A3 |
| 8 | D0 | 26 | A2 |
| 9 | A0 | 27 | D7 |
| 10 | A1 | 28 | D6 |
| 11 | A10 | 29 | D5 |
| 12 | A16 | 30 | D4 |
| 13 | A11 | 31 | D3 |
| 14 | A9 | 32 | GND |
| 15 | A8 | 33 | /RD |
| 16 | A13 | 34 | +5 V |
| 17 | A14 | 35 | /RST, Funktion offen |
| 18 | GND | 36 | X36 |

Kontakt 35 heißt in der Netzliste `/~V_RST`; im
[CP/M-Hackaday-Log](https://hackaday.io/project/166921/log/170580-cpm-on-vgl-issues-and-solutions-updated)
nennt der Autor ihn hingegen Cartridge-`~CS`. Die Funktion und Polarität am
6000SL sind daher **nicht geklärt**. Nicht als Reset oder Chip-Select
fest verdrahten, bevor Aufbau und Signale untersucht wurden. Dasselbe gilt
für die unbekannten Kontakte und die tatsächliche Versorgungsspannung.
Insbesondere stimmen Steckersicht und Lötpunktansicht nicht automatisch
überein.

Vergleich zur Fototabelle oben: Wenn die angenommene Zählrichtung stimmt,
entsprechen die chipnahen Lötpunkte 5, 6 und 7 den Kontakten 32, 31 und 30.
Rev D nennt diese GND, D3 und D4; für unser SRAM wurden optisch GND, I/O2
und I/O1 vermutet. Unterschiedliche Nummern von Host-Datenleitungen und
SRAM-I/O-Pins sind bei einem isolierten RAM-Chip grundsätzlich möglich,
da seine Datenbits nicht zwingend gleich nummeriert angeschlossen sein
müssen. Das Foto allein beweist weder diese Vertauschung noch die
Verbindungen; Nummerierung, Chip-Pinout und Durchgang einzeln überprüfen.

### Was die Hackaday-Logs zur Machbarkeit beitragen

- [Road to Genius](https://hackaday.io/project/166921/log/166532-2017-road-to-genius)
  beschreibt den 2×18-Stecker und einen anhand eines Super-Speichers
  untersuchten Bus. Die Cartridge trägt die Buchse; die Hauptplatine den
  Platinenkontakt. Die Aussage, dass viele Modelle dasselbe Steckerkonzept
  nutzen, ist hilfreich, ersetzt aber keine 6000SL-Messung.
- Der [BusF###er-Log](https://hackaday.io/project/166921/log/166534-busfer-cartridge-friends-and-dos)
  berichtet über Rev-C-Cartridges mit Boot-ROM und speicherabgebildeten
  Ein-/Ausgangsregistern. Das ist ein praktisches Vorbild für ein
  gepuffertes ESP-Interface, **kein Nachweis für WLAN oder diese Schaltung
  am 6000SL**. Rev D aus dem Archiv ist ein Entwicklungsentwurf, nicht
  automatisch ein geprüfter Nachbauplan.
- Der [CP/M-Log](https://hackaday.io/project/166921/log/170580-cpm-on-vgl-issues-and-solutions-updated)
  beschreibt ROM und Super-Speicher an einem Bus-Doubler sowie späteres
  Booten aus SRAM. Dazu wurde ein **GL4000 intern modifiziert**. Das zeigt
  ein funktionierendes verwandtes Experiment, nicht ein unverändertes
  6000SL-ROM/RAM-Modul. Im
  [CP/M-encore-Log](https://hackaday.io/project/166921/log/222510-cpm-encore)
  wird eine kombinierte ROM/RAM-Cartridge als nächster Schritt vorgeschlagen,
  nicht als fertiges Produkt vorgestellt.
- Der [Prestige-Log](https://hackaday.io/project/166921/log/177600-prestige)
  betrachtet das 6000SL-Banking anhand des MAME-Treibers: Laut Autor lässt
  sich die Cartridge bei `0x0000` abbilden, sodass für ein CP/M-artiges
  System kein Chip-Select-Hardwarehack am Gerät nötig sei. Das ist ein Ansatz für
  weitere Prüfung, aber keine verifizierte Anleitung für gleichzeitiges
  ROM und RAM.
- Der [Sierra-AGI-Log](https://hackaday.io/project/166921-v-tech-genius-leader-precomputer-hacking/log/233674-sierra-agi-games-on-vtech)
  nennt **GL6006SL/GL7007SL**, während die zugehörigen
  [AGI-Notizen](../examples/agi/2do_vtech_AGI.txt) und
  [VAGI-Quelltexte](../examples/agi/vagi.c) ausdrücklich **6000SL/7007SL**
  nennen; das [Build-Skript](../examples/agi/vagi_make.py) wählt standardmäßig
  das MAME-Ziel `gl6000sl`. Die vorherige strikte Abgrenzung des AGI-Projekts
  vom 6000SL war daher nicht gerechtfertigt. Ob `6006SL` im Log eine
  alternative Bezeichnung oder ein Schreibfehler für `6000SL` ist, ist
  damit allein aber nicht bewiesen.
  Die Engine liegt laut Log im unteren System-ROM-Bereich, die Spieldaten
  in einem großen externen Cartridge-ROM. Die Engine wird in zwei
  32-KiB-Segmente geteilt und umgeschaltet. Das ist ein relevantes Vorbild
  für Software-Banking, aber kein Nachweis für externes Cartridge-RAM.
  Das Build-Skript erzeugt unter anderem ein künstliches System-ROM für
  MAME; weder daraus noch aus dem Log geht eindeutig hervor, wie diese
  System-ROM-Konfiguration auf realer Hardware umgesetzt wurde.

Die AGI-Notizen beschreiben 32 KiB internen RAM einschließlich 3000 Bytes
VRAM und rund 29 KiB verbleibenden RAM. Sie nennen für `0xC000–0xDFFF`
8-KiB-Banken über Port `0x53`, wobei der Autor dort ausdrücklich
`GL7007SL (and GL6000SL?)` schreibt. Für das Cartridge-ROM nennen sie unter
anderem Port `0x55` zur Fensterauswahl und `0x51` zur Bankauswahl bei
`0x4000–0x7FFF`. Ein Satz nennt inkonsistent `N*0x2000`, während die
konkreten Folgebeispiele `0x4000`-Schritte zeigen. Das sind wertvolle
Testansätze, keine unkritisch zu übernehmenden Befehle: Die Notizen warnen
auch vor Abstürzen und Abschalten bei anderen Registerwerten. Ob und wie
alle Angaben auf dem konkreten Gerät funktionieren, ist noch zu testen;
der Nutzer berichtet bereits über erfolgreiche Arbeit mit der originalen
Speicher-Cartridge, was separat von internem RAM zu betrachten ist.

### Interner RAM und Testcartridge

Der Nutzer möchte Spielstände über OFF und erneutes Einschalten erhalten.
Eigene Programme verwenden bereits internes RAM; ein gegen Firmware, Stack
und Bildschirm abgegrenzter persistenter Bereich ist bisher aber nicht
nachgewiesen. Das MAME-Prestige-Modell verwendet standardmäßig 32 KiB RAM;
die dortigen Hinweise auf eine NVRAM-Batterie betreffen einen verwandten
Prestige Elite und beweisen die Pufferung des konkreten 6000SL nicht.

Dafür entstand die experimentelle
[RAM-Testcartridge](../examples/ram_test_gl6000sl/README.md): Sie testet
die vermuteten Bankauswahlen `0–3` an Port `53`, zunächst anhand von
16-Byte-Markierungen. Ein optionaler Volltest schreibt und liest in jeder
anhand der Markierungen erkannten unterschiedlichen Bank alle 8192 Bytes
mit mehreren Mustern. Der Volltest läuft aus dem ROM ohne Stackzugriffe,
weil er auch den laufenden Arbeitsspeicher überschreibt; anschließend werden
Stack und Anzeige neu initialisiert. Ein getrennter OFF/ON-Vergleich prüft
nur die 16 Markierungsbytes, nicht die persistente Größe der gesamten Bank.

Die Cartridge wurde in acht Z80-Modelltests geprüft, **noch nicht auf dem
6000SL**. Die Bankanzahl und Summe bestandener Banktests sind keine Zusage
für die tatsächlich frei nutzbare oder batteriegepufferte Kapazität;
teilweise Spiegelungen und Firmware-Nutzung bleiben offen. Cartridge-Start
und besonders Volltest können interne Daten zerstören: Vorher sichern und
die Warnungen und den Ablauf in der README beachten. Der Nutzer erklärte
für diesen Test Datenverlust nach Sicherung für akzeptabel.

**Arbeitsmodell, kein Schaltplan:** Boot-ROM/OneROM und SRAM müssten über
getrennte, eindeutig dekodierte Freigaben abwechselnd oder in verschiedenen
Fenstern ansprechbar sein. Wenn ein Bankwechsel den laufenden ROM-Code
ausblendet, könnte eine kleine Routine im internen RAM umschalten und
zurückkehren. Ein ESP würde über separate schnelle Register/Puffer und
geprüfte 3,3-V-Pegel angebunden, statt zeitkritische Buslesezugriffe direkt
aus WLAN-Firmware zu beantworten. Ob die nötigen Selektionssignale,
Bankwechsel, Timings und Versorgungsreserven auf dem echten 6000SL
ausreichen, ist weiterhin offen.

## Konkretes Multicart-Konzept: erster Prototyp

**Ziel:** Eine Cartridge für den GL6000SL mit startfähigem ROM, 32 KiB
zusätzlichem SRAM und einem ESP32 für WLAN und Dateispeicherung. Der
Druckerport bleibt im späteren Betrieb frei. Dieses Konzept ist ein
**Entwurf mit expliziten Annahmen**, kein geprüfter Schaltplan, keine
Pin-zu-Pin-Verdrahtung und noch kein Fertigungsauftrag.

### Aufbau und Voraussetzungen

```text
GL6000SL-Cartridge-Bus
  Adressen, Daten, Lesen, Schreiben, Cart-Auswahl
        |
        +-- Busdekodierung und gegenseitige Verriegelung
        |       +-- ROM / vorhandenes OneROM: Programm und Start
        |       +-- 32 KiB SRAM: BASIC-Programm / Arbeitsdaten
        |       +-- Register und Handshake: je 1 Byte pro Richtung
        |                                      |
        |                         Pegelwandlung / Entkopplung
        |                                      |
        |                                    ESP32
        |                              WLAN + Flash-Dateien
        |
        +-- definierter Reset / Schreibschutz / Versorgungsüberwachung
```

Bauteilklassen für den ersten Entwurf:

1. **ROM:** zunächst das bereits verwendete OneROM im passenden Sockel,
   mit einem für diese Platine passenden Image und Betriebsmodus. Ein
   herkömmliches Parallel-ROM wäre später eine Alternative. Die
   Kompatibilität der konkreten OneROM-Version zu allen vorgesehenen
   Chip-Select-, Adress- und Versorgungssignalen ist gesondert zu prüfen.
2. **RAM:** ein 32K × 8 SRAM; dieses Konzept ist zunächst flüchtig.
   Batterieerhalt wie beim Original ist eine spätere Erweiterung und braucht
   ein separates Schutz- und Stromversorgungskonzept.
3. **Dekodierung/Interface:** schnelle kombinatorische Logik und
   Register/Statuslogik, beispielsweise mit geeigneten Logikbausteinen oder
   programmierbarer Logik. Auswahl, Einschaltzustand und Verzögerung müssen
   zu den gemessenen GL-Pegeln und Bus-Timings passen.
4. **Netzwerk:** ESP32 mit ausreichend geeigneten GPIOs, separater
   3,3-V-Versorgung und stromstoßfestem Regler. Der ESP bearbeitet Befehle
   asynchron und hält die für den Z80 lesbaren Registerwerte stabil.

Vorausgesetzt wird, dass am 6000SL die für diesen Entwurf nötigen Cart-
Adress-, Daten-, Lese-, Schreib- und Auswahlsignale identifiziert und
nutzbar sind. Besonders die Funktion von Kontakt 35 ist offen. Die
Rev-D-Namen und die unten verwendeten Bankwerte sind **nicht** automatisch
die Signale oder Registerwerte des realen 6000SL.

### Konkreter logischer Adressplan

Als **erste zu testende Hypothese** werde ein 16-KiB-Cartridge-Fenster
verwendet. `P2:P1:P0` bezeichnet drei tatsächlich am Cart-Port
nachzuweisende, unabhängig wählbare physische Seitenbits; die Zuordnung zu
CPU-Bankregistern und zu den Rev-D-Namen A14–A16 ist noch nicht bekannt.
`O` ist der 14-Bit-Offset innerhalb der Seite.

| Seitenbits `P2:P1:P0` | Bereich auf der Cartridge | Verhalten |
| --- | --- | --- |
| `000` | ROM-Seite 0, 16 KiB | Boot-Header `55 AA 59 45`, Startcode und Programm |
| `001` | ROM-Seite 1, 16 KiB | weiterer Programmcode/Daten |
| `010` | SRAM-Seite 0, 16 KiB | SRAM-Offsets `0000–3FFF` |
| `011` | SRAM-Seite 1, 16 KiB | SRAM-Offsets `4000–7FFF` |
| `100` | ESP-Registerseite | vier Register bei `O=0000–0003` |
| `101–111` | reserviert | keine Komponente darf den Datenbus treiben |

SRAM-Adressbit 14 würde bei dieser **Beispielbelegung** aus `P0` kommen;
`O` versorgt die übrigen SRAM-Adressbits. Die Register werden nur bei den
exakten Offsets dekodiert, nicht als Antwort auf beliebige Adressen in
dieser Seite. Ein 32-KiB-Image allein beweist weder, dass beide ROM-Seiten
so erreichbar sind, noch dass das existierende VGL BASIC ohne Relink und
Anpassung funktioniert.

Die Dekodierung muss ROM, SRAM und Register **gegenseitig ausschließen**,
nur bei gültiger Cartridge-Auswahl und passendem Lese- oder Schreibzyklus
aktivieren und bei Reset/Power-off hochohmig halten. SRAM-Schreiben wird
zusätzlich bis zum stabilen Einschalten gesperrt. Wie Auswahl, `/RD` und
`/WR` tatsächlich kombiniert werden, ist erst anhand der gemessenen
Signale und Datenblätter festzulegen. Datenbus-Treiber dürfen niemals
gleichzeitig aktiviert sein. Ob die vorhandenen Bankleitungen auch beim
Schreiben und für die Registerseite nutzbar sind, ist ein zentraler
Entscheidungspunkt.

Falls nicht alle drei Seitenbits erreichbar sind, ist **nicht automatisch
das ganze Projekt gescheitert**: Eine kleinere Seitenaufteilung oder ein
eigenes Bankregister kann möglich sein. Ein solches Register setzt aber
seinerseits eine zuverlässig dekodierbare Schreibadresse voraus und ist
ein gesondert zu prüfender Alternativentwurf.

### ESP-Schnittstelle: Register und Ablauf

Der ESP hängt nicht direkt als zeitkritischer Datenlieferant am Z80-Bus.
Ein schnelles Eingangslatch hält das vom Z80 gesendete Byte; ein
Ausgangslatch hält ein vom ESP bereitgestelltes Byte. Separat geführte
Handshake- und Statussignale regeln die Übergabe. Die Latches müssen ihre
Werte während eines gesamten Host-Lesezyklus stabil halten; konkrete
Bauteile, Signalflanken und Synchronisation sind erst nach Timingmessungen
auszuwählen.

| Offset auf Seite `100` | Richtung aus Z80-Sicht | Funktion |
| --- | --- | --- |
| `0000` | schreiben | `TX_DATA`: ein Byte an ESP übergeben |
| `0001` | lesen | `STATUS`: Bit 0 `TX_EMPTY`, Bit 1 `RX_FULL`, Bit 2 `ESP_READY`, Bit 3 `ERROR` |
| `0002` | lesen | `RX_DATA`: bereitgestelltes Byte lesen; Lesen allein löscht es nicht |
| `0003` | schreiben | `RX_ACK`: nach verarbeitetem Byte Empfang freigeben; Schreibwert zunächst `01` |

1. Nach definiertem Reset sind `TX_EMPTY=1`, `RX_FULL=0`,
   `ESP_READY=0`; erst nach ESP-Initialisierung wird `ESP_READY=1`.
2. Der Z80 schreibt `TX_DATA` nur bei `TX_EMPTY=1`. Die Logik hält das Byte
   fest und setzt `TX_EMPTY=0`; erst nach bestätigter Übernahme durch den
   ESP wird es wieder `1`. Ein Schreibzugriff bei `TX_EMPTY=0` ist ein
   Protokollfehler und darf das ausstehende Byte nicht überschreiben.
3. Der ESP legt ein Byte stabil ins Ausgangslatch und signalisiert
   `RX_FULL=1`. Der Z80 liest es und schreibt anschließend `RX_ACK=01`.
   Erst nach Abschluss dieser Quittierung darf der ESP das nächste Byte
   bereitstellen. Lesen bei `RX_FULL=0` liefert keinen gültigen Nutzwert.
4. Statusübergänge und Quittungen müssen in Hardware synchronisiert bzw.
   als vollständiger Handshake ausgeführt werden, sodass kein Byte verloren
   geht, wenn beide Seiten gleichzeitig aktiv sind. `ERROR` zeigt
   Überlauf/Interfacefehler an; Reset bzw. ein später zu definierendes
   Wiederanlaufverfahren setzt den Zustand zurück. Timeouts gehören in die
   Software und dürfen nie als erfolgreiche Übertragung ausgegeben werden.

Auf dieser Byte-Schnittstelle liegt ein **neues** Paketprotokoll mit
Befehlskennung, Länge, Sequenznummer, CRC, Antwort, Timeout und begrenzter
Wiederholung. Zuerst genügt `PING` und ein Byte-Echo. Für Dateizugriff
später Slots lesen/schreiben; beim Laden Daten erst vollständig prüfen,
bevor das bestehende BASIC-Programm ersetzt wird. Das bisherige
Parallelport-`CSAVE`/`CLOAD` und der Wemos-Store können als Vorlage für
Oberfläche und Anwendung dienen, sprechen aber nicht automatisch dieses
Registerinterface.

### Start, Speicherverwaltung und Strom

- **Start:** Nach Power-on bleibt nur der Boot-ROM-Pfad aktiv; RAM-Schreiben
  ist gesperrt und die ESP-Ausgänge sind entkoppelt. Der GL startet aus
  ROM-Seite 0. Das Programm initialisiert Anzeige und Bankverwaltung und
  prüft den Interface-Status; BASIC muss auch ohne WLAN/ESP startbar bleiben.
- **Bankwechsel:** Falls das laufende ROM-Fenster beim RAM-Zugriff
  verschwindet, wird eine kurze Umschalt- und Kopierroutine vorher in
  unabhängigem internem RAM abgelegt. Stack, Interrupts und Rücksprung
  dürfen nicht in der ausgeblendeten Bank liegen. Alternativ sind getrennte
  Fenster möglich, falls tatsächlich unterstützt. Dieser Ablauf muss zuerst
  auf einem gezielten Testprogramm nachgewiesen werden.
- **BASIC:** Die 32 KiB SRAM werden nicht automatisch zu einem flachen
  32-KiB-BASIC-Puffer. Zunächst kleine bankweise Kopieroperationen über
  einen internen Puffer implementieren und testen; Interpreter und
  Zeilenverwaltung müssen den externen Speicher danach explizit nutzen.
  Flash im ESP dient dauerhaften Dateien, nicht als synchroner Ersatz für
  SRAM.
- **Versorgung:** Zunächst separaten, ausreichend dimensionierten 3,3-V-
  Regler für den ESP und ggf. eigene externe Versorgung vorsehen. Ob der
  Cartridge-Port den ESP sicher speisen kann, ist offen. Kein ESP-Pin darf
  unbekannte oder möglicherweise 5-V-Logik direkt sehen. Pegelwandler,
  gemeinsame Referenz, Einschaltreihenfolge, Hi-Z und Schutz gegen
  Rückspeisung bei jeder Kombination der ausgeschalteten/ eingeschalteten
  Versorgungen sind Teil des späteren Schaltplans. USB und externe
  Versorgung nicht ungeprüft parallel betreiben.

### Umsetzung in überprüfbaren Stufen

1. **Analyse und Messung:** Steckerausrichtung und Versorgung, reale
   Cart-Auswahl, `/RD`, `/WR`, Adressen/Seitenbits und Timings dokumentieren.
   Die vorhandene SRAM-Cartridge und das OneROM liefern Vergleichspunkte;
   keines der Fotos ersetzt den Durchgangs- und Signaltest.
2. **ROM + SRAM:** erst den ROM-Start unverändert nachweisen. Dann einen
   Prototyp mit gesperrtem SRAM-Schreiben starten und anschließend per
   Testprogramm Muster, Adress-Aliasing, beide SRAM-Seiten, Bankwechsel und
   unveränderten ROM-Inhalt kontrollieren. Für verschiedene Fenster oder
   eine RAM-Trampolinroutine getrennte Tests vorsehen. Keine Originaldaten
   überschreiben und kein Hot-Swapping.
3. **Register ohne WLAN:** ESP oder Testcontroller mit eigener Versorgung
   anschließen; `PING`, jedes Byte `00–FF` in beide Richtungen und mindestens
   100 wiederholte Sequenzen mit Sequenznummer/CRC prüfen. Zusätzlich
   abwesenden bzw. neu gestarteten ESP, Timeouts und Reset/Power-off
   testen; keine verlorenen oder als erfolgreich gemeldeten fehlerhaften
   Pakete akzeptieren.
4. **WLAN und BASIC:** Web-/Dateidienst ergänzen, dann Speicherverwaltung
   und sichere Save/Load-Transaktionen in BASIC einbinden. Stromzyklen,
   WLAN-Ausfall und Unterbrechung beim Speichern testen. Die vorhandene
   Weboberfläche hat keine Anmeldung und ist zunächst nur für ein
   vertrauenswürdiges Netz geeignet.

Erst nach diesen Nachweisen folgt ein konkreter Schaltplan mit ausgewählten
Bauteilen und schließlich eine Platine. Bei fehlender eindeutiger
Cartridge-Auswahl, unzureichendem Timing oder fehlender Versorgung muss die
Architektur angepasst werden; das Konzept behauptet diese Voraussetzungen
nicht als bereits erfüllt.

## eBASIC6000: Fortsetzung und Stand vom 3. Dezember 2026

### Ziel und bestätigter Stand

Die Portierung liegt in [ebasic6000/](../ebasic6000/) und verwendet das
Genio-eBASIC von Santiago Crespo mit dem BBCZ80-Interpreter von Richard T.
Russell. Herkunft, Lizenzhinweise und die tatsächlich unterstützten Befehle
stehen in der [eBASIC6000-README](../ebasic6000/README.md).

Der Nutzer bestätigte: **Eine frühere Version lief auf seinem echten
6000SL mit seiner umgebauten OneROM-Cartridge.** Dabei wurden manchmal
Zeichen doppelt eingegeben. Die späteren Änderungen an Entprellung,
Editor, Grafik, Spielsteuerung und eingebautem Beispiel sind bislang nur
im Modell geprüft, nicht auf dem Gerät. ESP-Speicherung ist auf Wunsch
vorerst zurückgestellt. Es handelt sich weiterhin um eine experimentelle
Cartridge, nicht um eine vollständig implementierte BASIC-Umgebung.

Der frühere Zwischenstand wurde als `477626a` gepusht. Die hier beschriebenen
neueren Änderungen sind zum Zeitpunkt dieser Notiz noch nicht committed
oder gepusht; für eine spätere Sitzung auf einem anderen Rechner müssen sie
zuvor ausdrücklich versioniert und übertragen werden. Die beiden
unversionierten Bilder `hkBM8Dl.jpeg` und `ihyIsLA.jpeg` sind keine
eBASIC-Arbeitsdateien und bleiben unangetastet.

### Entwurf und Begründung

- **Interpreter statt Neuschreibung:** Der bestehende BBCZ80-Kern wurde mit
  seinen Genio-Quellen beibehalten; eine eigene 6000SL-Plattformschicht
  ersetzt Geräte- und Betriebssystemaufrufe. So bleiben die Interpreter-
  Funktionen und deren Syntax möglichst nah am Original. Die Genio-Folien-
  Hotkeys werden nicht übernommen: BASIC-Befehle werden eingetippt.
- **Zwei ROM-Seiten:** Das Image enthält zwei 16-KiB-Seiten im Fenster
  `8000–BFFF`. [port1.s](../ebasic6000/port1.s) enthält Startcode,
  Interpreter und OS-Einstiegspunkte; [port2.s](../ebasic6000/port2.s)
  verbindet die zweite Seite mit dem SDCC-C-Code und sichert Register.
  Das Bankregister `0x52` schaltet mit `0x20` bzw. `0x21`. Die aus
  [bank.s](../ebasic6000/bank.s) nach `0xDA80` kopierten RAM-Trampoline
  wechseln die Seite, ohne selbst aus dem ausgeblendeten ROM zu laufen.
  Die Implementierung setzt das passende Cartridge-Fenster und deaktivierte
  Interrupts voraus und verändert Port `0x55` nicht. `0xDA80` bleibt eine
  vorläufige Annahme. Der Boot-Header ist `55 AA 59 45`.
- **Speicher:** Der Interpreter-RAM beginnt bei `0xC000`, der BASIC-
  Programmplatz bei `0xC300`; `HIMEM`/Stackgrenze ist `0xD000`. Die
  Plattformvariablen beginnen bei `0xD000`, Break-Flag und Vorladeflag
  liegen bei `0xD800` und `0xD801`. Die Layouttests kontrollieren die
  erlaubten Linkerbereiche. Das Cartridge-Image ist 32.768 Bytes groß:
  erste Seite ab Dateioffset `0`, zweite ab `0x4000`, Lücken mit `FF`.
- **Anzeige und Editor:** [platform.c](../ebasic6000/platform.c) nutzt die
  vorhandenen GL6000SL-Treiber mit 8×8-Schrift und verwaltet einen
  invertierten Eingabecursor. Links/Rechts, Einfügen, Rücktaste,
  Shift+Einfg und seitliches Scrollen sind implementiert; ein Rückruf
  bestehender Programmzeilen fehlt. Außerhalb von Strings wandelt der
  Editor Buchstaben für den Interpreter in Großbuchstaben um.
- **Entprellung:** Der optionale Hook im gemeinsamen
  [keyboard.h](../include/arch/gl6000sl/keyboard.h) bestätigt einen
  erkannten Release mit drei verzögerten Matrixmessungen. Die Verzögerung
  ist eine CPU-Schleife, nicht auf der realen Hardware kalibriert. Sie muss
  gegen Doppelzeichen und bei schnellem Tippen getestet werden. OFF wird
  ausdrücklich abgefragt und schaltet über die Plattformroutine ab.
- **Grafik und Sprites:** `PLOT`, `MOVE`, `DRAW`, `LINE` und `CLG` zeichnen
  in den 240×100-Framebuffer; Ursprung oben links. Adapter binden den
  Interpreter-Parser an Plattformfunktionen an und melden ungültige
  Parameter. Acht 8×8-Software-Sprites werden über `*DEFSP`, `*DRASP`
  und `*MOVSP` gesteuert; für BASIC-Variablen bildet `OSCLI` einen String.
  Beim Verschieben wird der alte Bereich gelöscht, überdeckter Hintergrund
  aber nicht restauriert. Weitere Grafikmodi, Sound und etliche Dienste
  fehlen noch und geben, wo angebunden, einen Fehler aus.

### Spielsteuerung und geladenes Beispiel

`GET` und `INKEY(0)` liefern Tastendruckereignisse: Ein gehaltenes
Pfeil-Ereignis wiederholt sich dort nicht automatisch. Für Spielschleifen
wurde deshalb eine zusätzliche direkte Matrix-Zustandsabfrage eingebaut:
`INKEY(-136)` für Links, `-137` für Rechts, `-138` für Unten und `-139`
für Oben. Ergebnis ist jeweils `1` solange gedrückt, sonst `0`. Andere
negative Werte sind nicht implementiert. Die vier Zustände können getrennt
abgefragt werden; die echte Tastaturmatrix und gleichzeitige Eingaben sind
noch zu testen. Die Geschwindigkeit hängt momentan von der BASIC-Schleife
ab und hat keine kalibrierte Zeitbasis.

Das [Beispiel](../ebasic6000/demo.bas) definiert ein 8×8-Quadrat und bewegt
es bei gehaltenen Pfeiltasten pixelweise; auch diagonale Bewegung ist
vorgesehen. Beim Boot speist die Plattform die Quellzeilen einmal in den
normalen BASIC-Zeileneingang ein. Damit liegen sie im flüchtigen
Programm-RAM und lassen sich unmittelbar mit `LIST` anzeigen und mit `RUN`
starten. `NEW` löscht das RAM-Programm; beim nächsten Kaltstart wird das
Beispiel erneut geladen. Es gibt noch kein dauerhaftes Speichern.

### Build, Zeitstempel und Tests

`make -C ebasic6000 image` erzeugt neben dem bestehenden Standardnamen
`out/ebasic6000-onerom-32k.bin` eine identische Datei mit UTC-Buildzeit im
Namen, nach dem Muster `ebasic6000-onerom-32k-JJJJMMTT-HHMMSS-ffffffZ.bin`.
Der Name wird am Buildende ausgegeben. Die Mikrosekunden unterscheiden
auch schnell aufeinanderfolgende Builds; existierende Ausgaben werden nicht
absichtlich überschrieben. Das Datum und die Uhrzeit bis zur Sekunde stehen
zusätzlich als `BUILD ... UTC` im Image und auf der Startanzeige. Der Nutzer
hat ausdrücklich klargestellt, dass der Zeitstempel **im BIN-Dateinamen**
stehen soll, nicht nur in der BIN. Seit dem 4. Dezember bleiben beim Build
nur die drei neuesten zeitgestempelten BINs erhalten; sie können neben der
Standard-BIN mit Git versioniert werden.

Der Build nutzt SDCC/Z80-Assembler/Linker, GCC, Make und Python. Die
Modelltests benötigen zusätzlich `z80==1.2.0`; zum Stand dieser Sitzung
liefen:

```sh
make -B -C ebasic6000 check check-bank check-port
```

Bestanden haben der Sprite-Hosttest, drei Banktests, zwei Layouttests und
15 Porttests. Die Tests booten das erzeugte Image im Z80-Modell und prüfen
unter anderem `LIST`/`RUN` des automatisch geladenen Beispiels, gehaltene
und losgelassene Tasten, diagonale Bewegung, Escape, Framebuffer und
Bankwechsel. Sie prüfen außerdem, dass die zeitgestempelte BIN mit der
Standard-BIN übereinstimmt. SDCC meldet die bereits vorhandene Warnung in
`lcd.h:332`. Das CPU-Modell beweist weder elektrische Verträglichkeit noch
die korrekte physische OneROM-Verdrahtung oder das Timing.

### Nächster Gerätetest

1. Vor dem Umprogrammieren bisher funktionierenden OneROM-Inhalt und
   Einstellungen sichern. Cartridge nur bei ausgeschaltetem 6000SL
   einsetzen oder entfernen. Die zeitgestempelte 32-KiB-BIN als ROM-Inhalt
   laden, nicht als OneROM-Firmware oder UF2.
2. Nach dem Start angezeigte UTC-Zeit und Dateinamen abgleichen. `LIST`
   muss das Beispiel zeigen, `RUN` das Quadrat zeichnen; Pfeiltasten
   halten, loslassen und Kombinationen testen, mit ESC beenden.
3. Mehrfach `LIST` und `RUN` ausführen und `PRINT 2+3` testen. Das übt
   wiederholte Wechsel zwischen Interpreter- und Plattformseite auf dem
   tatsächlichen Aufbau; ein Erfolg belegt nicht sämtliche Bank- und
   Timingfälle.
4. Doppelzeichen, schnelles Tippen, Cursor, Grafik und OFF prüfen. Bei
   Problemen Buildzeit, Eingaben und beobachtetes Verhalten festhalten;
   ggf. Entprellzeit und Bewegungsgeschwindigkeit nach Hardwareergebnis
   nachjustieren.
5. ESP-Speicherung später separat angehen: Der bisherige Wemos-Store
   erwartet textuelles VGL BASIC, während BBCZ80 tokenisierte Programme
   verwendet. Ein kompatibles Dateiformat oder ein neuer, sicherer
   Übertragungsweg mit Fehlermeldungen und Schutz vorhandener Programme
   muss zuerst entworfen und getestet werden.

### Weitere Editor- und LIST-Verbesserungen

Auf Nutzerwunsch wiederholen Rücktaste und Shift+Einfg beim Halten im
Editor nach einer Verzögerung. Die bisherigen Tastendruckereignisse und
`GET`/`INKEY(0)` wurden nicht allgemein auf Wiederholung umgestellt.
Wiederhol- und Entprellgeschwindigkeit sind noch auf echter Hardware zu
prüfen.

Die vorhandene deutsche Tastaturtabelle liefert nun auch ä, ö, ü und die
Shift-Varianten Ä, Ö, Ü an den Editor; die 8×8-CP437-Schrift ist vollständig
eingebunden. Modifikatortasten werden bei einer gemeinsamen Matrixmessung
vor den anderen Tasten berücksichtigt. BASIC-Strings und `REM`/`DATA` mit
Umlauten sowie `LIST` wurden im Modell geprüft. Dazu passt
[prepare_main.py](../ebasic6000/prepare_main.py) beim Build eine Kopie des
BBCZ80-Hauptmoduls an, damit `LIST` die erweiterten Zeichen in Kommentar-
und Datenzeilen nicht als Interpreter-Tokens ausgibt. Die Dateien unter
`upstream/` bleiben unverändert. Alt-/Symbol-Spezialbelegungen sind nur
teilweise bekannt und nicht insgesamt als funktionierend bestätigt.

`LIST /P` zeigt das gesamte Programm seitenweise mit elf Ausgabezeilen und
einer Hinweiszeile; eine Taste setzt fort, ESC bricht ab. Lange umbrochene
Zeilen sind eingeschlossen. `LIST` und Bereichsangaben ohne `/P` bleiben
unverändert. Die neue Schrift erforderte die Verlegung des Page-2-
Laufzeitbereichs `_CODE` nach `0xBC00`; der Layouttest prüft die Grenze
des `_P2`-Bereichs nun bei `0xBC00`.

### Kleinere Schrift und Taste rechts neben 0

Nach Rückmeldung des Nutzers wurde die eBASIC6000-Konsole auf dieselbe
4×6-Schrift wie VGLDK BASIC umgestellt: 60 Spalten und 16 Zeilen. Cursor,
`TAB` und seitenweises `LIST /P` wurden angepasst; eine Seite zeigt bis zu
15 Textzeilen plus Hinweiszeile. Die generische LCD-Glyphenroutine
berechnet den Überlauf nun vorzeichenbehaftet, damit schmale Zeichen keine
benachbarten Bytes unnötig beschreiben.

Der Nutzer berichtete, dass Shift+3 nichts ausgab und die Taste rechts
neben 0 immer `'` lieferte. Die Tastaturtabelle weist ihr nun `ß` zu,
Shift+ß ergibt `?`, Symbol+ß ergibt `\`, und Shift+3 ergibt `#`. `ß` wird
wie die anderen deutschen Zeichen als CP437 verarbeitet. Die Funktionen
sind im Z80-Modell getestet; Schrift, Tasten und Geschwindigkeit müssen
noch am 6000SL geprüft werden.

### Hardware-Rückmeldung und Feststelltaste

Am 4. Dezember berichtete der Nutzer, dass wiederholtes `LIST` und `RUN`
mit dazwischen eingegebenem `PRINT "HELLO WORLD"` auf dem 6000SL funktionierte.
Dies ist ein positives Indiz für die dabei benutzten Bankwechsel auf seinem
OneROM-Aufbau, aber kein vollständiger Timing- oder Bankingnachweis.

Der Nutzer beobachtete außerdem, dass die Feststelltaste `C` eingab. Die
GL6000SL-Tastaturbehandlung schaltet nun stattdessen einen Caps-Lock-Zustand
bei einem neuen Tastendruck um: Buchstaben und Umlaute werden groß, mit
zusätzlichem Shift klein; Ziffern und Sonderzeichen bleiben unverändert.
Nochmaliges Drücken oder Initialisieren schaltet ihn aus. Die Leuchte wird
nicht angesteuert, da deren Steuerung nicht bestätigt ist. Das Verhalten
wurde im Modell einschließlich gehaltener Taste und Shift-Kombinationen
geprüft, noch nicht auf dem Gerät. Eine praktische Testliste steht in der
[README](../ebasic6000/README.md#bankwechsel-am-gerät-prüfen).

### Hardwaretests bestanden und Shooter-Beispiel

Am 4. Dezember bestätigte der Nutzer, dass alle vier README-Tests auf dem
6000SL wie erwartet funktionieren und auch die OFF-Taste funktioniert.

Das vorinstallierte BASIC-Beispiel wurde durch einen kleinen horizontalen
Shooter ersetzt: Spieler, ein Schuss und zwei Gegner sind 8×8-Sprites.
Pfeiltasten bewegen das Schiff, die Leertaste schießt; gehaltene Leertaste
wiederholt den Schuss, sobald der vorherige weg ist. Treffer zählen Punkte
und setzen den jeweiligen Gegner rechts zurück; eine Berührung beendet das
Spiel. Das Programm löscht zunächst alle alten Spritepositionen und zeichnet
danach alle neu, weil die Sprite-Routine keinen Hintergrund restauriert.
Kollisionen verwenden Rechtecke; der Schuss prüft auch den zurückgelegten
Weg, damit er Gegner nicht zwischen zwei Schritten überspringt.

Für Bewegung und Schießen gleichzeitig wurde `INKEY(-32)` als direkte
Leertasten-Zustandsabfrage ergänzt, entsprechend den Pfeilabfragen. Das
Z80-Modell prüft das geladene Programm, gehaltene und kombinierte Tasten,
Treffer, Punktzahl, Kollision, erneutes `RUN` und ESC. Geschwindigkeit,
Darstellung und gleichzeitige Eingaben des neuen Spiels sind noch auf echter
Hardware zu prüfen; der Interpreter und die Zeichnung bestimmen das Tempo.

### Shooter-Optimierung nach Hardwaretest

Der Nutzer bestätigte, dass der Shooter auf dem 6000SL läuft, meldete aber
sehr langsame Bewegung und stark flackernde Sprites. Die erste BASIC-Version
löschte jedes Sprite vor der gesamten Spiellogik und zeichnete es danach
mit mehrfachen `STR$`-/`OSCLI`-Aufrufen erneut. Die angezeigte Bildlücke
und der Aufwand waren daher vermeidbar; ein falsch eingestellter CPU-Takt
wurde nicht festgestellt.

Die Sprite-Routine schreibt jetzt zeilenweise bis zu zwei Framebuffer-Bytes
statt einzelner Pixel und schneidet weiterhin korrekt an den Bildschirmrändern
ab. Das neue `SPRFRAME`-Kommando liest Spritepositionen aus einem zuvor von
BASIC reservierten RAM-Bereich, validiert die Eingabe und aktualisiert die
Szene in einem nativen Aufruf. Es löscht nur alte Positionen veränderter
Sprites und zeichnet anschließend alle sichtbaren Sprites wieder, damit
Überlappungen erhalten bleiben. Das ist kein allgemeiner Hintergrundpuffer:
Überdeckte Hintergrundpixel werden nicht restauriert. `CLS` vergisst den
vorherigen Szenenzustand. Die Nutzung und Einschränkungen stehen in der
[README](../ebasic6000/README.md#sprites).

Das Shooter-Beispiel nutzt Integer-Variablen, einen einmalig aufgebauten
Kommandostring und einen einzigen `SPRFRAME`-Aufruf pro Spielschritt.
Beim Tastatur-Matrixscan werden leere Zeilen nun ohne unnötige Schleife über
acht einzelne Bits übersprungen; Reihenfolge und Behandlung gedrückter Tasten
bleiben gleich. Das ist besonders wichtig, weil der Interpreter während
des Spiels häufig auf ESC und andere Eingaben prüft.

Im Z80-Modell benötigten 20 Schritte durchschnittlich:

| Eingabe | Vorher | Optimiert |
|---|---:|---:|
| keine | 2.174.293 Takte | 546.859 Takte |
| Rechts halten | 3.495.734 Takte | 832.708 Takte |
| Leertaste halten | 4.024.235 Takte | 842.895 Takte |

Dies sind keine gemessenen FPS-Werte auf dem Gerät; Flackern, Spielbarkeit,
Bewegung und Timing müssen dort erneut geprüft werden. Der Modelltest
begrenzt die durchschnittlichen Takte auch mit gedrückten Tasten und prüft
das Spiel einschließlich Treffern, Neustart und ESC. Zusätzlich testen Host-
und Z80-Tests Clipping, Spriteüberlappung und ungültige `SPRFRAME`-Parameter.

Der Nutzer bestätigte anschließend, dass die optimierte Version auf seinem
6000SL sehr gut läuft. Bei gedrückter Taste wird sie etwas langsamer, was
für ihn aber vertretbar ist.

### Vergleich mit nativer C-Cartridge

Unter [examples/shooter_gl6000sl](../examples/shooter_gl6000sl/README.md)
liegt dasselbe Shooter-Spiel als native Cartridge mit derselben
Sprite-Zeichenroutine und ohne künstliche Verzögerung. Im Z80-Modell
stimmten die Spritepositionen und Punktzahlen für getestete Abläufe mit dem
BASIC-Original überein; über 20 Schritte ergaben sich etwa 7,2× ohne Taste
und 9,5× mit gehaltener rechter Pfeiltaste. Das sind Modellwerte, keine
allgemeinen oder auf dem Gerät gemessenen Geschwindigkeitsfaktoren.

Der Nutzer testete die C-Cartridge auf seinem 6000SL und berichtete, dass sie
erheblich schneller läuft und die Sprites dabei verschwommen erscheinen.
Eine genaue Zeitmessung auf dem Gerät wurde nicht mitgeteilt.

### Vormerken: Cartridge-ROM über 32 KiB

Für eine spätere Sitzung sollen größere Cartridge-Images untersucht werden,
beispielsweise 64 KiB mit vier 16-KiB-Banken oder 128 KiB mit acht.
Die bisherige eBASIC-Cartridge verwendet und testet nur zwei 16-KiB-Banken.
Weitere Banken, die höheren Adressleitungen und deren Verbindung zum konkreten
OneROM sind noch nicht nachgewiesen; die Kapazität des OneROM allein belegt
die Nutzbarkeit am Cartridge-Port nicht.

Vor einem größeren eBASIC-Build OneROM-Ausführung und -Konfiguration sowie
die tatsächliche Verdrahtung prüfen. Anschließend eine separate Test-BIN
mit unterscheidbaren Bankdaten und sicherer Rückkehr nach einem Bankwechsel
entwerfen und auf dem Gerät prüfen, einschließlich möglicher Spiegelungen.
Erst nach erfolgreichem Test das eBASIC-Banking und den Linker für weitere
Seiten erweitern. Keine unbekannten Bankregisterwerte blind ausprobieren;
funktionierenden ROM-Inhalt und OneROM-Einstellungen vorher sichern und die
Cartridge nur bei ausgeschaltetem Gerät wechseln.

Für den vom Nutzer verfügbaren OneROM-Typ 27C512 wurde inzwischen die
eigenständige [64-KiB-Testcartridge](../examples/27c512_test_cart/README.md)
gebaut. Sie prüft nach dem Start zuerst die bereits verwendeten Bankwerte
`20` und `21`; erst bei bestandener Basisprüfung und nach ENTER liest sie
auch `22` und `23`. Ein kurzes RAM-Trampolin stellt nach jeder Stichprobe
Bank `20` wieder her, ohne Port `55` zu verändern. Zwei verschiedene
Markierungen je Bank erkennen auch die Spiegelung der oberen 32 KiB;
die Rohdaten werden angezeigt. Der Z80-Modelltest deckt vier Seiten,
Spiegelung, ungültige Markierungen, nicht vorhandene obere Seiten und OFF
ab. Der Nutzer meldete am 4. Dezember auf seinem 6000SL mit OneROM und
27C512-Einstellung **„4 BANKEN ERKANNT“**. Die vier Seiten sind damit
anhand der Markierungen unterscheidbar; der Test beweist weder den
vollständigen Inhalt noch das Timing aller 64 KiB. eBASIC selbst verwendet
weiterhin nur zwei Banken und muss für die zusätzlichen Seiten angepasst
werden.

Für acht 16-KiB-Banken wären 128 KiB erforderlich. Die
[OneROM-Kompatibilitätsliste](https://github.com/piersfinlayson/one-rom/blob/main/docs/COMPATIBILITY.md)
führt für Fire-28-Varianten auch den 28-poligen Typ `231024` mit 128 KiB
auf; ob die konkrete Revision und Software des Nutzers ihn anbieten, ist
offen. Der Typ hat eine andere Pinbelegung als `27C512`: unter anderem ist
Pin 22 bei `231024` eine Adressleitung, nicht die gleiche Funktion wie
beim `27C512`. Daher nicht ungeprüft umstellen oder umverdrahten.
Zusätzliche Adressleitung, Stromversorgung, Chip-Select und die vorhandene
Cartridge-Verdrahtung müssten vor einem gesonderten 128-KiB-Test geprüft
werden. Acht Banken sind auf diesem 6000SL-Aufbau noch nicht nachgewiesen.

Beim Stand von Commit `5fd3d1e` waren im 32-KiB-Image laut Linker insgesamt
4.280 Bytes frei: 1.049 in Bank 1 und 3.231 in Bank 2, auf mehrere Bereiche
verteilt. Davon lagen zunächst 446 Bytes im bestehenden `_P2`-C-Codebereich;
für andere Lücken kann eine Anpassung des Speicherlayouts nötig sein. ROM
für Interpreter und Funktionen ist vom RAM für BASIC-Programme, Variablen
und Stack zu unterscheiden.

## 2026-12-04: Genio-ROM-Dumper und 6000SL-Kompatibilität

Der Nutzer bestätigte: Sein OneROM sitzt in einem 1:1 anstelle des
ursprünglichen Cartridge-Chips angeschlossenen ZIF-Sockel. Der erfolgreiche
27C512-Test zeigt, dass dieser konkrete OneROM-Aufbau vier markierte
16-KiB-Seiten lesen kann. Daraus folgt weder die genaue Bezeichnung des
ursprünglichen Chips noch vollständige elektrische Kompatibilität mit
einem echten 27C256: Pin 1 hat bei diesem VPP, beim 27C512 A15.

Der Nutzer wünscht einen 6000SL-ROM-Dumper mit einer wiederverwendbaren
Genio-Kompatibilitätsschicht. Der
[Genio-Dumper](https://github.com/kresp0/vtech-genio2000-rom-dumper)
verwendet andere LCD-, Tastatur-, UART- und Banking-Ports und kann nicht
einfach als BIN übernommen werden. Seine externe Cartridge-Prozedur
wechselt Module bei laufendem Gerät; der Autor warnt selbst vor nicht
ausgeschlossener Beschädigung und SRAM-Datenverlust. Dieses Vorgehen
übernehmen wir nicht als sichere Standardprozedur.

Als **unvollständigen ersten Schritt**, nicht als vollständige Portierung,
enthält [rom_dumper_gl6000](../rom_dumper_gl6000/README.md) eine eigene
Basistest-Cartridge und einen PC-Empfänger: nur das beim Start sichtbare
CPU-Fenster `0000–3FFF`, ohne Bankregister-Schreibzugriff oder
Cartridge-Wechsel. 128-Byte-Blöcke werden zweimal gelesen und per CRC-16
geprüft; der PC speichert erst bei vollständigem, geprüftem Empfang.
Zwei unabhängige Durchläufe vergleichen. Der 4×20-Textadapter und die
OFF-Abfrage sind bewusst nur ein Anfang, kein HD44780- oder vollständiger
Genio-Keyboard-Emulator. Die bestehende serielle 6000SL-Ausgabe wird
verwendet; UART-Timing, elektrische Pegel und die Zuordnung des
Startfensters sind **auf der Hardware noch nicht bestätigt**. Z80-Modell-
und Empfängertests ersetzen diese Prüfungen nicht.

Fortsetzung: Pegel und Pinbelegung des vorhandenen USB-UART-Adapters
prüfen, den Basistest auf dem Gerät ausführen und zwei lokale Dumps
vergleichen. Erst nach dokumentierter Prüfung weiterer Bankregister und
ihres Rücksetzens einen vollständigen internen Dump entwickeln; die
externe ROM-/SRAM-Sicherung benötigt zusätzlich ein geprüftes Konzept
ohne ungesicherten Hot-Swap. Dumps bleiben lokal und werden nicht
veröffentlicht.
