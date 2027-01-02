# Leaderlomania 6000 – Spielregeln (Entwurf 3)

Stand 29.12.2026. Eine erste Umsetzung steckt in der
[Spiel-Testcart](README.md#spiel-testcart-eine-insel-gegen-die-ki) (eine
Testinsel, eine KI; dort auch die Vereinfachungen). Tabellen und offene
Einzelheiten müssen noch nach Spieltests abgestimmt werden.
Vorbild ist Gigalomania. Struktur (Epochen, Hauptwaffen,
Gebäudeschwellen, Bauzeit-Verhältnisse) stammt aus Gigalomania; Rezepte,
Stärkewerte und Zusatzwaffen sind eigene, noch nicht ausbalancierte
Vorschläge.

## 1. Spielziel und Karte

* 2–4 Parteien auf einer Insel mit 4 × 4 Feldern (Land oder Wasser).
* Eine Insel ist gewonnen, wenn alle gegnerischen Burgen und Menschen
  besiegt sind. Das Spielziel der Kampagne ist der Sieg auf allen Inseln;
  ein Bunker- oder anderes besonderes Endspiel entfällt.
* Jedes Burgfeld hat eigene Leute, Vorräte, Baupläne, Gebäude und Epoche.
  Zwischen Feldern wandern nur Leute und Waffen als Truppen.
* Bündnisse: siehe unten; mindestens zwei Seiten bleiben.

### Bündnisse

* Verbündete schaden einander nicht (weder Truppen noch Burgen). Bauen
  Truppen verbündeter Parteien auf demselben freien Feld, erhält die Partei
  mit den meisten Leuten die Burg.
* Jede Partei kann eine andere fragen oder ihr eigenes Bündnis verlassen.
  Bleibt nur noch eine Seite übrig, enden deren Bündnisse; gewinnen kann nur
  eine Partei.
* Der Computer entscheidet nach dem Kräfteverhältnis (Leute und Truppen)
  mit Zufall: Ist eine dritte Seite stärker als beide, sagt er mit 3/4 zu;
  ist der Anfragende am stärksten, nur mit 1/8; sonst mit 1/4 (leichte
  Gegner gegenüber dem Spieler mit 1/2).
* Nach einer Anfrage wartet der Spieler 40 Schritte, bis er dieselbe Partei
  wieder fragen darf; andere kann er sofort fragen. Der Computer wartet nach
  jeder Anfrage 40 Schritte (nach Anfragen an den Spieler 160). Der Spieler
  hat 60 Schritte zum Antworten.
* Der Computer verbündet sich gegen die stärkste Partei und verlässt
  gelegentlich ein Bündnis mit ihr. Leichte Gegner verbünden sich nicht
  gegen den Spieler.
* Gigalomania selbst entscheidet Anfragen überwiegend zufällig (etwa 1/3);
  das Kräfteverhältnis ist eine eigene Ergänzung.

### Schwierigkeitsgrad

Er wird im Hauptmenü gewählt und gilt für eine ganze Kampagne und für
Gefechte auf eigenen Karten. Er ändert nur den Computer, nicht die Regeln.
Der Wert wird im geöffneten Editor-Dokument gespeichert und beim nächsten
Start geladen; ohne Dokument kann er nicht dauerhaft gespeichert werden.

| | leicht | mittel | schwer |
|---|---|---|---|
| gute Entscheidung | 1 von 2 | 2 von 3 | immer |
| Leute je Bau/Forschung/Rohstoff/Fabrik | 2/2/2/2 | 4/3/3/3 | 6/4/4/5 |
| Leute, die zu Hause bleiben | 60 | 40 | 40 |
| Angriff ab Einheiten | 8 | 8 | 8 |
| erster Angriff ab Schritt | 700 | 600 | 600 |
| Besiedeln ab Schritt | 600 | 400 | 300 |

Mindestens eine Person bleibt in jeder eigenen Burg frei. Leichte Gegner
greifen den Spieler frühestens ab Schritt 700 an und bevorzugen andere Ziele.

## 2. Epochen

| Nr | Epoche | Zeit | Neu möglich |
|---|---|---|---|
| 1 | Steinzeit | 10000 v. Chr. | Burg, offene Rohstoffe |
| 2 | Bronzezeit | 2000 v. Chr. | Erz im Tagebau |
| 3 | Antike | Jahr 1 | – |
| 4 | Mittelalter | 900 | Mine |
| 5 | Spätmittelalter | 1400 | Fabrik (Pflicht für Waffen ab Epoche 5) |
| 6 | Industriezeit | 1850 | Labor |
| 7 | Weltkriege | 1914–1950 | Flugzeuge; Forschung braucht Labor |
| 8 | Atomzeit | 1980 | Atomrakete |

* Eine Insel hat eine **Startepoche S**. Jedes Feld kann höchstens **S + 2**
  erreichen (maximal 8). Damit gibt es pro Insel höchstens 9 Angriffswaffen,
  3 Verteidigungen und 3 Schilde. Gigalomania erlaubt S + 3; wir bleiben
  wegen des Displays bei S + 2.
* **Jedes Feld entwickelt sich einzeln.** Ein Feld steigt von E auf E + 1,
  sobald beide Bedingungen erfüllt sind:
  1. Mindestens **3 der 5 Baupläne** der Epoche E sind dort erforscht
     (3 Waffen, 1 Verteidigung, 1 Schild), darunter mindestens eine Waffe
     und mindestens eine Verteidigung oder ein Schild.
  2. Das in E neu verfügbare Gebäude steht: E = 4 Mine, E = 5 Fabrik,
     E = 6 oder 7 Labor. Für E = 1–3 ist keines nötig.
* Forschen kann ein Feld nur Baupläne bis zu seiner eigenen Epoche.

## 3. Rohstoffe

| Kürzel | Rohstoff | Abbau | Ab Epoche | Verwendung |
|---|---|---|---|---|
| HOLZ | Holz | automatisch, offen | 1 | Grundstoff |
| STEN | Stein | automatisch, offen | 1 | Grundstoff |
| KNOCH | Knochen | automatisch, offen | 1 | frühe Waffen |
| ERZ | Erz | Tagebau | 2 | Metallwaffen |
| KUPF | Kupfer | Tagebau | 2 | Metallwaffen |
| LEHM | Lehm | Tagebau | 1 | frühe Waffen |
| KOHLE | Kohle | Mine | 4 | Schmieden, Pulver |
| EISN | Eisen | Mine | 4 | Rüstung, Geschütze |
| OEL | Öl | Mine | 4 | Motoren, Flugzeuge |
| URAN | Uran | Mine | 4 | Atomzeit |
| SALZ | Salz | Mine | 4 | Rezepte |
| SCHWF | Schwefel | Mine | 4 | Rezepte |
| SILBR | Silber | Mine | 4 | Rezepte |
| GOLD | Gold | Mine | 4 | Rezepte |
| TITAN | Titan | Mine | 4 | Rezepte |
| KRIST | Kristall | Mine | 4 | Rezepte |

* Holz, Stein und Knochen werden bei entsprechendem Vorkommen automatisch gesammelt,
  ohne zugewiesene Leute. Die übrigen Rohstoffe benötigen zugewiesene Leute;
  ihre Fördermenge steigt mit deren Zahl. Fördergeschwindigkeit und
  Lagergrenzen sind noch festzulegen.
* Jedes Vorkommen ist **endlich** (1–250 Einheiten je Feld). Ist es leer,
  werden die dort arbeitenden Leute frei. Baupläne bleiben erhalten.
* Wie viel noch im Boden liegt, ist geheim und wird nicht angezeigt.
* Ist ein Vorkommen unter der eigenen Burg leer, meldet eine Ansage
  „Rohstoff erschöpft!“ und unten stehen Rohstoff und Feld.

### Geländearten

Jedes Landfeld hat die sechs offenen Rohstoffe und vier Minerale. Kohle
und Eisen kommen auf jedem Landfeld vor; die beiden weiteren Minerale hängen
vom Gelände ab:

| Gelände | Weitere Minerale |
|---|---|
| Wald | Salz, Schwefel |
| Ebene | Silber, Gold |
| Gebirge | Titan, Kristall |
| Wüste | Öl, Uran |
| Sumpf | Salz, Silber |

Die Anfangsmengen folgen den Geländerichtwerten, werden aber auf 80–120 %
variiert. Mit 20 % Wahrscheinlichkeit ersetzt ein geländetypisches
Alternativmineral das vierte Mineral eines Landfelds.

**Ziel für Karten und Rezepte:** Jedes Landfeld soll für jede auf seiner
Insel erreichbare Epoche mindestens zwei Angriffswaffen und entweder die
Verteidigung oder den Schild mit lokalen Rohstoffen erforschen und jeweils
mindestens einmal herstellen können. Gebäude und Rohstoff-Freischaltungen
müssen dafür erreichbar sein. So sind die drei Baupläne für den Aufstieg
grundsätzlich möglich, sofern die übrigen Aufstiegsbedingungen erfüllt sind.

Die Regeltests prüfen diese Mindestverfügbarkeit für alle Gelände und
Epochen bei passenden Gebäuden und vorhandenen Vorkommen. Durch Verbrauch
endlicher Vorräte kann ein späterer Aufstieg trotzdem blockiert werden.

**Vergleich mit Gigalomania:** Laut [Anleitung](https://gigalomania.sourceforge.net/#maingame)
unterscheiden sich Vorkommen je Sektor, und Entwürfe erscheinen nur bei
genügend verfügbaren Rohstoffen. Der
[Quelltext](https://github.com/fabiao/gigalomania/blob/47227833e5dc55e72639ceec4d6d250061de2b02/sector.cpp)
bindet den Epochenaufstieg an erforschte Entwürfe und berücksichtigt begrenzte
Vorräte. Das belegt keine Aufstiegsgarantie pro Feld; ob eine bestimmte
Originalkarte schon anfangs einen nicht weiter entwickelbaren Sektor hat,
ist damit nicht nachgewiesen. Die obige Mindestversorgung ist daher unser
eigenes Ziel, nicht als Originalregel belegt.

## 4. Forschung und Rezepte

* Jeder Bauplan hat **zwei Rezepte** (A und B) mit höchstens drei Rohstoffen.
* Ein Ziel ist nur erforschbar, wenn auf dem Feld für A oder B alle
  Rohstoffe **zugänglich** sind: im Lager, als offenes Vorkommen oder – bei
  Minen-Rohstoffen – als Vorkommen mit gebauter Mine.
* **Die Menüs zeigen nur, was gerade möglich ist.** Verborgene Vorkommen
  werden erst mit der Mine sichtbar; Forschung, Fabrik, Baupläne, Truppen,
  Verteidigung, Bau und Reparatur zeigen keine gesperrten Einträge.
* Vor Forschungsbeginn wählt `H` Rezept A oder B; `!` kennzeichnet ein
  aktuell nicht zugängliches Rezept. Das gewählte Rezept bleibt fest, auch
  wenn später ein Rohstoff ausgeht. Im Bauplanmenü kann der Plan mit
  zweimal `P` vergessen und neu erforscht werden; ein laufender
  Fertigungsauftrag für diesen Plan muss zuvor beendet werden.
* Kosten gelten **pro Stück**. Alle Rohstoffe werden gemeinsam abgebucht;
  fehlt einer, pausiert der Auftrag.
* Waffen der Epochen 1–4 entstehen ohne Fabrik: Beim Ausrüsten wird zuerst
  das Lager benutzt, sonst werden die Rohstoffe direkt bezahlt. Ab Epoche 5
  muss die Fabrik sie vorher herstellen. Gleiches gilt für Verteidigungen und
  Schilde.

## 5. Angriffswaffen

`★` = Waffe aus Gigalomania. „Mann“ = Leute je Stück. „Luft“ = erreicht jedes
Feld. `L` neben der Stärke im Spiel kennzeichnet die Fähigkeit, Flugzeuge
anzugreifen; sie verleiht Bodentruppen keine Flugbewegung.

| E | Name (Anzeige) | Stärke | Mann | Rezept A | Rezept B |
|---|---|---|---|---|---|
| 1 | STEIN ★ | 2 | 1 | 1 STEN + 1 KNOCH | 1 KNOCH + 1 LEHM |
| 1 | KEULE | 2 | 1 | 1 HOLZ | 1 KNOCH + 1 LEHM |
| 1 | SCHLEUDR | 3 | 1 | 1 KNOCH + 1 STEN | 1 HOLZ + 1 KNOCH |
| 2 | SCHWERT ★ | 4 | 1 | 2 ERZ | 1 ERZ + 1 KNOCH |
| 2 | AXT | 4 | 1 | 1 HOLZ + 1 KUPF | 1 HOLZ + 1 ERZ |
| 2 | STRWAGEN | 6 | 2 | 2 HOLZ + 1 ERZ | 2 HOLZ + 2 KNOCH |
| 3 | PIKE ★ | 6 | 1 | 1 HOLZ + 1 ERZ | 2 HOLZ + 1 STEN |
| 3 | REITER | 7 | 1 | 1 ERZ + 2 KNOCH | 2 HOLZ + 2 KNOCH |
| 3 | KATAPULT | 10 | 2 | 3 HOLZ + 1 ERZ | 2 HOLZ + 2 STEN + 1 KNOCH |
| 4 | LANGBOG ★ | 9 | 1 | 2 HOLZ + 1 KNOCH | 1 HOLZ + 1 EISN |
| 4 | RITTER | 12 | 1 | 2 EISN + 1 KOHLE + 1 SALZ | 3 ERZ + 1 KNOCH |
| 4 | RAMMBOCK | 14 | 2 | 3 HOLZ + 1 EISN | 3 HOLZ + 2 STEN |
| 5 | TRIBOCK ★ | 20 | 2 | 3 HOLZ + 1 EISN | 3 HOLZ + 2 STEN + 1 ERZ |
| 5 | MUSKETE | 16 | 1 | 1 EISN + 1 KOHLE + 1 SCHWF | 1 ERZ + 1 KOHLE + 1 HOLZ |
| 5 | KUERASS | 18 | 1 | 2 EISN + 1 SILBR | 2 EISN + 1 ERZ |
| 6 | KANONE ★ | 40 | 3 | 3 EISN + 1 GOLD | 3 ERZ + 2 KOHLE |
| 6 | DRAGONER | 25 | 1 | 1 EISN + 1 TITAN + 1 KNOCH | 1 ERZ + 2 KOHLE |
| 6 | GATLING | 34 | 2 | 2 EISN + 2 KOHLE | 2 ERZ + 1 EISN + 1 KOHLE |
| 7 | DOPPELD ★ Luft | 55 | 2 | 2 HOLZ + 1 EISN + 2 OEL | 2 ERZ + 2 OEL |
| 7 | HAUBITZE | 80 | 3 | 4 EISN + 2 KOHLE + 1 KRIST | 3 EISN + 2 ERZ + 2 KOHLE |
| 7 | PANZER | 70 | 3 | 4 EISN + 2 OEL | 4 EISN + 3 KOHLE |
| 8 | DUESENJ Luft | 120 | 1 | 2 EISN + 3 OEL | 2 ERZ + 2 EISN + 2 KOHLE |
| 8 | KPANZER | 130 | 3 | 4 EISN + 3 OEL | 4 EISN + 3 KOHLE |
| 8 | ATOM ★ Luft | – | 1 | 3 URAN + 3 EISN | 3 URAN + 2 ERZ + 2 KOHLE |

**Flugzeuge:** Es gibt genau zwei: den Doppeldecker aus dem 1. Weltkrieg
(DOPPELD) und zum Vergleich den ersten Düsenjäger (DUESENJ). Der Bomber aus
Gigalomania entfällt. Gatling (Epoche 6) und Kampfpanzer/KPANZER (Epoche 8)
können als Bodentruppen beide Flugzeugtypen mit ihrer normalen Stärke
angreifen. Beide Flugzeuge können ebenfalls Luftgegner angreifen. Bündnispartner
werden nicht angegriffen; keine dieser Einheiten hält eine Atomrakete auf.

**Atomrakete:** Wird sie auf ein Feld geschickt, fliegt genau eine Rakete;
andere Truppen bleiben zurück. Beim Start wird die Spielgeschwindigkeit
automatisch auf Stufe 1 gesetzt und das Zielfeld sichtbar markiert. Bis zum
Einschlag bleibt eine noch am Gerät zu erprobende Zeit, um Abwehr einzusetzen
oder Leute als Truppen auf ein anderes Feld beziehungsweise in eine andere
Burg zu bringen. Ohne erfolgreiche Abwehr vernichtet die Rakete dort Burg,
Gebäude, Leute und Truppen. Danach ist sie verbraucht. Mehrere gleichzeitig
fliegende Raketen und die Geschwindigkeitswahl währenddessen sind noch zu
regeln.

## 6. Verteidigungen und Schilde

Eine Verteidigung je Epoche; in der Burg steht als Zahl 1–3 die relative
Epoche (S, S + 1, S + 2). Schilde reparieren ein Gebäude und sind danach
verbraucht.

| E | Verteidigung ★ | Stärke | Rezept A | Rezept B |
|---|---|---|---|---|
| 1 | STOCK | 3 | 1 HOLZ + 1 KNOCH | 1 KNOCH + 1 LEHM |
| 2 | SPEER | 6 | 1 HOLZ + 1 ERZ | 1 HOLZ + 1 STEN |
| 3 | BOGEN | 10 | 2 HOLZ + 1 KNOCH | 1 HOLZ + 1 ERZ |
| 4 | OELKESSL | 16 | 2 EISN + 1 HOLZ | 2 ERZ + 2 HOLZ |
| 5 | ARMBRUST | 25 | 1 HOLZ + 1 EISN | 2 HOLZ + 1 ERZ |
| 6 | GEWEHR | 40 | 1 EISN + 1 KOHLE | 1 ERZ + 2 KOHLE |
| 7 | MG | 70 | 2 EISN + 1 KOHLE | 3 ERZ + 2 KOHLE |
| 8 | ABWEHR | 120 | 2 EISN + 2 OEL | 2 EISN + 2 KOHLE |

ABWEHR schützt auch gegen eine Atomrakete und wird dabei verbraucht. (In
Gigalomania schlägt die Atomabwehr zurück; das lassen wir weg.)

| Angriff aus der Luft | Verteidigungs-Epochen, die ihn bekämpfen können |
|---|---|
| Doppeldecker (Weltkrieg) | 6, 7, 8 |
| Düsenjäger | 7, 8 |
| Atomrakete | nur 8 |

Verteidigungen anderer Epochen können den jeweiligen Luftangriff nicht
bekämpfen. Die Zahlen sind **absolute Epochen**, nicht die positionsabhängige
Anzeige 1–3. `L` bei einem Verteidiger bedeutet mindestens Luftabwehr gegen
Doppeldecker; GEWEHR aus Epoche 6 trifft noch keine Düsenjäger. Flugzeuge
greifen auch Truppen außerhalb von Gebäuden an.

| E | Schild | Reparatur | Rezept A | Rezept B |
|---|---|---|---|---|
| 1 | SCHILD 1 | 10 | 2 HOLZ | 2 KNOCH |
| 2 | SCHILD 2 | 15 | 2 HOLZ + 1 ERZ | 2 HOLZ + 1 STEN |
| 3 | SCHILD 3 | 20 | 2 STEN + 1 ERZ | 3 STEN |
| 4 | SCHILD 4 | 25 | 2 STEN + 1 EISN | 3 STEN + 1 ERZ |
| 5 | SCHILD 5 | 30 | 2 EISN | 2 ERZ + 1 STEN |
| 6 | SCHILD 6 | 40 | 2 EISN + 1 KOHLE | 3 STEN + 2 KOHLE |
| 7 | SCHILD 7 | 50 | 3 EISN | 3 ERZ + 1 OEL |
| 8 | SCHILD 8 | 60 | 2 EISN + 1 URAN | 3 EISN + 1 ERZ |

## 7. Gebäude, Zeiten und Bevölkerung

| Gebäude | Ab Epoche | Bauzeit | Haltbarkeit | Zweck |
|---|---|---|---|---|
| Burg | 1 | 80 | 99 | Leute, Lager; Verlust = Feld verloren |
| Mine | 4 | 40 | 60 | Rohstoffe mit Abbau „Mine“ |
| Fabrik | 5 | 40 | 60 | Herstellung ab Epoche 5 |
| Labor | 6 | 40 | 60 | Forschung ab Epoche 7 |

| Bauplan-Epoche | Forschungszeit | Fertigungszeit je Stück |
|---|---|---|
| S | 50 | 15 |
| S + 1 | 100 | 30 |
| S + 2 | 200 | 45 |

* Zeiten sind Arbeitseinheiten: Jede zugewiesene Person erledigt pro
  Spielschritt eine. Die Länge eines Schritts wird am Gerät abgestimmt.
* Freie Leute vermehren sich: Ab 2 freien Leuten kommt alle 20 Schritte je
  angefangene 10 freie Leute 1 Person dazu, höchstens 999.
* Stirbt ein Gebäude, sterben die darin arbeitenden Leute (Mine: Bergleute,
  Fabrik: Arbeiter, Labor: Forscher).

## 8. Truppen und Kampf

* **Bewegung:** in die 8 Nachbarfelder, auch diagonal. Flugzeuge und
  Atomrakete erreichen jedes Landfeld. Wasser ist nie ein Ziel.
* Ziehen nimmt alle eigenen Truppen des Feldes mit. Liegt das Ziel nicht
  nebenan, fliegen nur die Flugzeuge; der Rest bleibt stehen.
* Kampf je Schritt: Die Stärkesumme einer Seite wird auf die Gegner verteilt;
  je Verlust fällt eine Einheit der schwächsten Art zuerst.
  Verteidigungen zählen nur für die eigene Burg.
* Ohne Gegnertruppen und Verteidiger greifen Truppen die Gebäude an.
* Auf freiem Feld bauen Truppen eine Burg (80 Arbeitseinheiten) und gehen
  danach hinein.
* Die neue Burg erhält die Epoche, aus der die meisten Leute der Truppen
  bewaffnet sind. Unbewaffnete zählen zur Startepoche S; bei Gleichstand gilt
  die höhere Epoche.
* Wird eine Burg zerstört, verschwinden auch Mine, Fabrik und Labor des
  Feldes. Gebäude können nicht übernommen werden.

## 9. Spielmodi und Speicherung

### Kampagne

* Acht Startepochen mit jeweils drei vordefinierten Inseln: insgesamt 24
  eigene Karten. Pro Startepoche erhält jede Partei 100 weitere Leute in
  ihren inselübergreifenden Vorrat.
* Für jede Insel wählen Spieler ihr Startfeld und die Zahl der eingesetzten
  Leute aus ihrem Vorrat. Nicht eingesetzte Leute bleiben im Vorrat; was
  nach den drei Inseln übrig ist, kommt zur Zuteilung der nächsten Epoche
  hinzu. Beispiel: 100 − 20 − 25 − 30 = 25; die nächste Epoche beginnt
  mit 125.
* Dasselbe Vorratsprinzip soll für jede KI-Partei gelten. In der Testcart
  richtet sich ihr Einsatz je Insel nach der Epoche und nach dir: Grundzahl
  20 + Epoche, also 21 in Epoche 1 bis 28 in Epoche 8. Setzt du mehr ein,
  bekommt jede KI-Partei die Hälfte des Überschusses dazu (Beispiel Epoche 1:
  du 51, KI je 36). Setzt du weniger ein, bleibt es bei der Grundzahl. Ein
  KI-Vorrat wird noch nicht geführt.
* Bevölkerung wächst alle 20 Schritte um 10 %. In der Kampagne wachsen die
  Computerparteien bei mehreren Gegnern langsamer: alle 35 Schritte bei zwei,
  alle 50 bei drei Gegnern. Editorinseln sind davon nicht betroffen.
* Vergleich: [Gigalomania](https://github.com/fabiao/gigalomania) gibt jeder
  KI fest 20 + 5 × Epochennummer, unabhängig vom Einsatz des Spielers.
* Überlebende einer Insel kommen nicht in den Vorrat zurück. Eine verlorene
  Insel wird mit unverändertem Vorrat wiederholt; gespeichert wird nur nach
  einem Sieg. Für jede weitere offene Insel der Epoche bleiben mindestens
  10 Leute im Vorrat.
* Die Inseln einer Epoche haben 1, 2 und 3 Gegner; die Reihenfolge ist frei.
* Pro Insel sind höchstens die Startepoche und die zwei folgenden Epochen
  erreichbar, begrenzt auf Epoche 8. Nach allen 24 Siegen ist die Kampagne
  gewonnen; kein Bunker-Endspiel.

### Editor

* Auf einem 4 × 4-Raster Land und Wasser selbst festlegen, Gegnerzahl und
  Startleute auswählen. Die Spielerpartei und KI-Gegner erhalten dieselbe
  gewählte Startzahl; jede Partei erhält ein eigenes auswählbares Startfeld.
* Die Testcart hat keinen eigenen Editorbildschirm: Inseln werden in der
  Textverarbeitung geschrieben (Startepoche, 4 × 4 Geländebuchstaben, Leute),
  siehe [README](README.md#inseln-für-den-editor-schreiben). Danach setzen die
  Parteien in ausgeloster Reihenfolge ihre Startfelder. Vorkommen und
  Kartenprüfung mit der Mindestversorgungsregel sind noch offen.

### Netzwerk

* Späterer Modus mit vier bis fünf Beispielinseln oder einer geladenen
  Editorinsel. Eine gewählte Startleutezahl gilt für alle Spieler.
* Im nächsten Menüentwurf sichtbar, aber ausdrücklich noch nicht benutzbar.
  Protokoll, Verbindung und Synchronisierung sind noch nicht implementiert.
  Spielzustand und Spieleraktionen so gestalten, dass lokale Eingaben und
  später Netzwerkeingaben dieselben Spielregeln verwenden können.

### Persistenz

Ein Kampagnenfortschritt und drei Editorinseln sollen speicher- und ladbar
sein. Vorgesehen ist das bereits erprobte Format der internen
Textverarbeitung; die Daten dürfen dort lesbar und manipulierbar sein.
Insbesondere Speicheraufteilung, Erkennung, Größen und Verhalten bei
beschädigten Daten sind noch festzulegen. Für die Spielplanung wird auf
Nutzerwunsch von persistentem Speicher ausgegangen.

**Noch kein garantiert sicherer Speicherbereich:** Die
[Editor-Textprobe](../ram_persistence_gl6000sl/README.md#sicherheit-und-grenzen)
war auf dem Gerät lesbar und persistent, solange das Dokument nicht gelöscht
wurde. Sie überschreibt jedoch den Editor-Hauptpuffer; Bankunabhängigkeit
und allgemeine Sicherheit sind nicht vollständig nachgewiesen. Speicherung
erst nach passender Prüfung und ausdrücklicher Warnung vor Datenverlust
implementieren; vorhandene Editor-Daten dürfen nicht still ersetzt werden.

### Sprachausgabe und Kampftöne

Feste, kurze Thorsten-Ansagen sind ein wesentliches Spielziel: Entwurf
fertig, unter Beschuss, Sektor erobert/verloren, zu wenig Rohstoffe,
Atomrakete gestartet, Turm kritisch, neue Technologiestufe, gewonnen,
nein und akzeptiert. Auf dem angezeigten Feld erklingen gelegentlich „Ugh“
oder „Ah“ bei Kämpfen gegen Truppen oder Verteidiger und „Klonk“ beim Angriff
auf ein ungeschütztes Gebäude. Ereignisansagen haben Vorrang. Bündnispartner
allein gelten nicht als Gegner. Die neue Zuordnung muss noch am Gerät geprüft
werden.

## 10. Folgen für die Gamecart

* **Bankwechsel zuerst:** In der ersten 16-KiB-Bank der UI-Cart sind nur
  noch 88 Bytes frei.
* UI-Anpassungen: neue Rohstoff- und Waffennamen, Schild je Epoche (15 statt
  13 Forschungsziele), diagonale Bewegung und Luftziele, Geländeart und
  Restvorkommen anzeigen, Epoche 1–8.
* Die Tabellen kommen als Daten in die Cart, damit sich Werte ohne
  Codeänderung abstimmen lassen.
* Nächster UI-Schritt: Startbildschirm mit Kampagne, Editor und deaktiviertem
  Netzwerkmenü sowie ein Insel-Editor; Spiel- und Speicherfunktionen sind
  nicht durch diesen Regelentwurf implementiert.

## Entschieden am 29.12.2026

1. Holz und Stein werden automatisch abgebaut; Knochen benötigen Leute.
2. Aufstieg mit 3 von 5 Bauplänen und dem passenden Gebäude.
3. Zwei Flugzeuge: Doppeldecker und erster Düsenjäger.
4. Eine neue Burg erhält die überwiegende Epoche der Truppen.
5. Keine Übernahme unzerstörter Gebäude.
