# Leaderlomania 6000 – Spielregeln (Entwurf 1)

Stand 29.12.2026. Vorschlag zum Abstimmen, noch nicht implementiert.
Vorbild sind Mega-Lo-Mania und Gigalomania. Struktur (Epochen, Hauptwaffen,
Gebäudeschwellen, Bauzeit-Verhältnisse) stammt aus Gigalomania; Rezepte,
Stärkewerte und Zusatzwaffen sind eigene, noch nicht ausbalancierte
Vorschläge.

## 1. Spielziel und Karte

* 2–4 Parteien auf einer Insel mit 4 × 4 Feldern (Land oder Wasser).
* Gewonnen hat, wer alle gegnerischen Burgen und Menschen vernichtet hat.
* Jedes Burgfeld hat eigene Leute, Vorräte, Baupläne, Gebäude und Epoche.
  Zwischen Feldern wandern nur Leute und Waffen als Truppen.
* Bündnisse wie in der vorhandenen Anzeige; mindestens zwei Seiten bleiben.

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

Die bisherigen Demo-Namen GOLD und KRST entfallen zugunsten von KNOCH
(Steinzeit) und URAN (Atomzeit).

| Kürzel | Rohstoff | Abbau | Ab Epoche | Verwendung |
|---|---|---|---|---|
| HOLZ | Holz | offen | 1 | Grundstoff |
| STEN | Stein | offen | 1 | Grundstoff |
| KNOCH | Knochen | offen | 1 | frühe Waffen |
| ERZ | Kupfer/Zinn | offen (Tagebau) | 2 | Metallwaffen |
| KOHLE | Kohle | Mine | 4 | Schmieden, Pulver |
| EISN | Eisen | Mine | 4 | Rüstung, Geschütze |
| OEL | Öl | Mine | 4 | Motoren, Flugzeuge |
| URAN | Uran | Mine | 4 | Atomzeit |

* Alle Rohstoffe werden durch zugewiesene Leute abgebaut; die Menge steigt
  mit der Zahl der Leute. (Im Original werden die einfachsten automatisch
  gesammelt.)
* Jedes Vorkommen ist **endlich** (1–250 Einheiten je Feld). Ist es leer,
  werden die dort arbeitenden Leute frei. Baupläne bleiben erhalten.

### Geländearten

Jedes Landfeld hat eine Geländeart und darauf 2–4 Vorkommen aus seiner
Zeile. `●` = häufig (100–250), `○` = selten (20–80), `–` = nie.

| Gelände | HOLZ | STEN | KNOCH | ERZ | KOHLE | EISN | OEL | URAN |
|---|---|---|---|---|---|---|---|---|
| Wald | ● | ○ | ● | – | ○ | – | – | – |
| Ebene | ○ | ○ | ● | – | – | ○ | ○ | – |
| Gebirge | ○ | ● | – | ● | ○ | ● | – | ○ |
| Wüste | – | ● | ○ | ○ | – | – | ● | ○ |
| Sumpf | ● | – | ○ | – | ● | ○ | ○ | – |

Inselregel: Auf jedem Startfeld muss für die Epoche S mindestens eine Waffe
und eine Verteidigung oder ein Schild herstellbar sein.

## 4. Forschung und Rezepte

* Jeder Bauplan hat **zwei Rezepte** (A und B) mit höchstens drei Rohstoffen.
* Ein Ziel ist nur erforschbar, wenn auf dem Feld für A oder B alle
  Rohstoffe noch vorhanden sind (Vorkommen oder Lager).
* Beim Abschluss gilt Rezept A, falls möglich, sonst B. Das Rezept bleibt
  dann für dieses Feld fest; Verwerfen gibt es nicht.
* Kosten gelten **pro Stück**. Alle Rohstoffe werden gemeinsam abgebucht;
  fehlt einer, pausiert der Auftrag.
* Waffen der Epochen 1–4 entstehen ohne Fabrik: Beim Ausrüsten wird zuerst
  das Lager benutzt, sonst werden die Rohstoffe direkt bezahlt. Ab Epoche 5
  muss die Fabrik sie vorher herstellen. Gleiches gilt für Verteidigungen und
  Schilde.

## 5. Angriffswaffen

`★` = Waffe aus Gigalomania. „Mann“ = Leute je Stück. „Luft“ = erreicht jedes
Feld.

| E | Name (Anzeige) | Stärke | Mann | Rezept A | Rezept B |
|---|---|---|---|---|---|
| 1 | STEIN ★ | 2 | 1 | 1 STEN | 1 KNOCH |
| 1 | KEULE | 2 | 1 | 1 HOLZ | 1 KNOCH |
| 1 | SCHLEUDR | 3 | 1 | 1 KNOCH + 1 STEN | 1 HOLZ + 1 STEN |
| 2 | SCHWERT ★ | 4 | 1 | 2 ERZ | 1 ERZ + 1 KNOCH |
| 2 | AXT | 4 | 1 | 1 HOLZ + 1 ERZ | 1 HOLZ + 2 STEN |
| 2 | STRWAGEN | 6 | 2 | 2 HOLZ + 1 ERZ | 2 HOLZ + 2 KNOCH |
| 3 | PIKE ★ | 6 | 1 | 1 HOLZ + 1 ERZ | 2 HOLZ + 1 STEN |
| 3 | REITER | 7 | 1 | 1 ERZ + 2 KNOCH | 2 HOLZ + 2 KNOCH |
| 3 | KATAPULT | 10 | 2 | 3 HOLZ + 1 ERZ | 2 HOLZ + 2 STEN + 1 KNOCH |
| 4 | LANGBOG ★ | 9 | 1 | 2 HOLZ + 1 KNOCH | 1 HOLZ + 1 EISN |
| 4 | RITTER | 12 | 1 | 2 EISN + 1 KOHLE | 3 ERZ + 1 KNOCH |
| 4 | RAMMBOCK | 14 | 2 | 3 HOLZ + 1 EISN | 3 HOLZ + 2 STEN |
| 5 | TRIBOCK ★ | 20 | 2 | 3 HOLZ + 1 EISN | 3 HOLZ + 2 STEN + 1 ERZ |
| 5 | MUSKETE | 16 | 1 | 1 EISN + 1 KOHLE | 1 ERZ + 1 KOHLE + 1 HOLZ |
| 5 | KUERASS | 18 | 1 | 2 EISN + 1 KNOCH | 2 EISN + 1 ERZ |
| 6 | KANONE ★ | 40 | 3 | 3 EISN + 1 KOHLE | 3 ERZ + 2 KOHLE |
| 6 | DRAGONER | 25 | 1 | 1 EISN + 1 KOHLE + 1 KNOCH | 1 ERZ + 2 KOHLE |
| 6 | GATLING | 34 | 2 | 2 EISN + 2 KOHLE | 2 ERZ + 1 EISN + 1 KOHLE |
| 7 | DOPPELD ★ Luft | 55 | 2 | 2 HOLZ + 1 EISN + 2 OEL | 2 ERZ + 2 OEL |
| 7 | BOMBER ★ Luft | 80 | 3 | 3 EISN + 3 OEL | 3 ERZ + 2 EISN + 3 OEL |
| 7 | PANZER | 70 | 3 | 4 EISN + 2 OEL | 4 EISN + 3 KOHLE |
| 8 | JET Luft | 120 | 1 | 2 EISN + 3 OEL | 2 ERZ + 3 OEL + 1 URAN |
| 8 | KPANZER | 130 | 3 | 4 EISN + 3 OEL | 4 EISN + 2 OEL + 1 URAN |
| 8 | ATOM ★ Luft | – | 1 | 3 URAN + 3 EISN | 3 URAN + 2 ERZ + 2 OEL |

**Atomrakete:** Wird sie auf ein Feld geschickt, fliegt genau eine Rakete;
andere Truppen bleiben zurück. Sie vernichtet dort Burg, Gebäude, Leute und
Truppen. Die Rakete ist danach verbraucht.

## 6. Verteidigungen und Schilde

Eine Verteidigung je Epoche; in der Burg steht als Zahl 1–3 die relative
Epoche (S, S + 1, S + 2). Schilde reparieren ein Gebäude und sind danach
verbraucht.

| E | Verteidigung ★ | Stärke | Rezept A | Rezept B |
|---|---|---|---|---|
| 1 | STOCK | 3 | 1 HOLZ | 1 KNOCH |
| 2 | SPEER | 6 | 1 HOLZ + 1 ERZ | 1 HOLZ + 1 STEN |
| 3 | BOGEN | 10 | 2 HOLZ + 1 KNOCH | 1 HOLZ + 1 ERZ |
| 4 | OELKESSL | 16 | 2 EISN + 1 HOLZ | 2 ERZ + 2 HOLZ |
| 5 | ARMBRUST | 25 | 1 HOLZ + 1 EISN | 2 HOLZ + 1 ERZ |
| 6 | GEWEHR | 40 | 1 EISN + 1 KOHLE | 1 ERZ + 2 KOHLE |
| 7 | MG | 70 | 2 EISN + 1 KOHLE | 3 ERZ + 2 KOHLE |
| 8 | ABWEHR | 120 | 2 EISN + 2 OEL | 2 EISN + 1 URAN |

ABWEHR schützt auch gegen eine Atomrakete und wird dabei verbraucht. (In
Gigalomania schlägt die Atomabwehr zurück; das lassen wir weg.)

| E | Schild | Reparatur | Rezept A | Rezept B |
|---|---|---|---|---|
| 1 | SCHILD 1 | 10 | 2 HOLZ | 2 KNOCH |
| 2 | SCHILD 2 | 15 | 2 HOLZ + 1 ERZ | 2 HOLZ + 1 STEN |
| 3 | SCHILD 3 | 20 | 2 STEN + 1 ERZ | 3 STEN |
| 4 | SCHILD 4 | 25 | 2 STEN + 1 EISN | 3 STEN + 1 ERZ |
| 5 | SCHILD 5 | 30 | 2 EISN | 2 ERZ + 1 STEN |
| 6 | SCHILD 6 | 40 | 2 EISN + 1 KOHLE | 3 STEN + 2 KOHLE |
| 7 | SCHILD 7 | 50 | 3 EISN | 3 ERZ + 1 OEL |
| 8 | SCHILD 8 | 60 | 2 EISN + 1 URAN | 3 EISN + 1 OEL |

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
  danach hinein. Die neue Burg beginnt mit der Epoche S.

## 9. Folgen für die Gamecart

* **Bankwechsel zuerst:** In der ersten 16-KiB-Bank der UI-Cart sind nur
  noch 88 Bytes frei.
* UI-Anpassungen: neue Rohstoff- und Waffennamen, Schild je Epoche (15 statt
  13 Forschungsziele), diagonale Bewegung und Luftziele, Geländeart und
  Restvorkommen anzeigen, Epoche 1–8.
* Die Tabellen kommen als Daten in die Cart, damit sich Werte ohne
  Codeänderung abstimmen lassen.

## Offene Entscheidungen

1. Sollen Holz, Stein und Knochen wie im Original ohne Leute gesammelt
   werden?
2. Passt „3 von 5 Bauplänen“ als Aufstiegsregel?
3. Passen die Zusatzwaffen (z. B. STRWAGEN, DRAGONER, KPANZER)?
4. Neue Burg auf erobertem Feld: Epoche S (Vorschlag) oder Epoche der Truppen?
