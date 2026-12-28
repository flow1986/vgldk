# Leaderlomania – Wirtschaftstest

Stand unmittelbar vor dem vorgesehenen Push vom 28.12.2026. Diese Datei
ergänzt die [vorherige Sicherung](2026-12-28-leaderlomania-spielprototyp.md).
Der Verlauf aus dem gelöschten Codespace und Teile des späteren Gesprächs
sind nur zusammengefasst zugänglich. Fehlende Wortlaute werden nicht erfunden.

## Aktueller Auftrag

Der Nutzer bestätigte, dass der vorige Prototyp läuft, aber zu weit vom
Original entfernt ist. Er wünschte freie Personen in der Burg, deren Zahl
das Bevölkerungswachstum beeinflusst, und eine flexible Zuteilung zu
Forschung, Rohstoffgewinnung und Truppen. Einige Rohstoffe, Forschungsziele
und Waffen sollen Gebäude voraussetzen. Bewaffnete Personen sollen auf
Felder ziehen, Burgen bauen, angreifen und verteidigen. Die Baugeschwindigkeit
soll von der Anzahl der Leute abhängen. Er stellte eine Anleitung des
Vorbilds bereit und bat um Anpassung der Oberfläche und ein neues Testspiel.

Aus dem zugänglichen früheren Verlauf: Die ältere Grafikcart lief laut Nutzer
flackerfrei auf dem Gerät. Die Stackmesscart zeigte nach vielen Eingaben
einschließlich Sprache eine Schreibspur von 74 Bytes. Dieser Wert ist kein
garantiertes Maximum und gilt nicht automatisch für spätere Cart-Versionen.

## Umgesetzter Stand

* [Neue 27C512-Spielcart](../examples/leaderlomania6000/out/leaderlomania-game-20261228-131541-112041Z.bin),
  65.536 Bytes, SHA-256
  `224ff269b0503e64b532b03a77d90a7df8ad544c12ae5e35b8b62f4cf0f7faa4`.
* [Anleitung mit Bedienung und Regeln](../examples/leaderlomania6000/README.md).
  Das vereinfachte Testmodell enthält freie Personen und einzelne
  Arbeitszuweisung, zwei Rohstoffarten, Mine/Fabrik/Labor, zeitabhängige
  Forschung, drei Waffentypen sowie Kampf und personenabhängigen Burgbau.
  Zeiten und Wachstum sind vorläufige Annahmen, keine Originalformeln.
* Noch nicht umgesetzt sind insbesondere Aufteilung einzelner Truppentypen,
  einzeln besetzbare Gebäude-Verteidigungsplätze und Auswahl älterer Waffen
  nach einer Weiterentwicklung. Die KI ist einfach; vollständige Grenzen
  stehen in der Anleitung.
* Host-Regeltests, UBSan, 13 Z80-Spieltests und sechs Z80-Stacktests bestanden;
  die bisherigen Demo- und Mess-Cart-Images blieben beim Nachbau identisch.
  `_CODE` belegt 16.350 Bytes ab `0x8020`, nur zwei Bytes bleiben in der
  ersten Bank. `_DATA` belegt 1.330 Bytes inklusive 768 Bytes Mess-Stack.
  Weitere 16-KiB-Banken erfordern Bankwechsel.
* **Gerätetest steht aus.** Vorher Gerätedaten und OneROM sichern, Cart nur
  bei ausgeschaltetem Gerät wechseln. Bedienbarkeit, Spieltempo, Flackern,
  Stabilität und Stackspur mit `D` prüfen. Sprachproben bleiben optional.

## Zugänglicher letzter Austausch

### Nutzer

> Ok, läuft aber ist mir zu weit vom orginal:
> Wie müssen noch einige sachen anpassen:
> Im Original ist im menu in der Mitte die Personenanzahl angezeigt, diese lassen sich in forschung, truppen und rohstoffe sammeln stufenlos einteilen. Neue leute gibts abhängig davon wieviele leute grad frei(also in der mitte) sind. Das ist irgendwie exponentiell, je mehr freie leute, je schneller vermehren sie sich. Das macht auch den reiz des spiels aus: entweder leute in der lassen damit sie sich schnell vermehren, oder leute in forschung und resourcen sammeln einteilen, damit man weiter kommt. Wie schnell forschung und resourcen steigen hangt auch von der anzahl der dort abgestellten personen ab.
> Resourcen: gibt es ein paar die sich so einsammeln lassen, andere brauchen bestimmte Gebäude.
> Forschung: gibt es auch ein paar die sich so (abhängig von verfügbaren Ressourcen) erforschen lassen. Andere brauchen bestimmte Ressourcen l, die sich nur mot extra Gebäude erforschen lassen.
>
> Truppen: einfache Waffentypen gehen einfach so ,abhängig der aktuell eingesammelten resourcen, andere brauchen ein bestimmtes Gebäude um sie zu bauen.
>
> Ich schau grad ob ich dir die Anleitung zum Spiel hochladen kann, dann hast du einen Überblick. oder du suchst selber im internet nach einer für dich lesbaren anleitung (das orginal Megalomania gabs für snes, amiga und megadrive

[PDF-Anhang und zugehöriger lokaler Dateipfad hier nicht kopiert.]

> https://archive.org/details/mega-lo-mania-pal
>
> Personen können also entweder in der burg und dort frei oder in der burg und bei resourcen oder Forschung abgestellt sein, oder mit Waffe auf feldern rumlaufen und dort bei leeren feldern ne burg bauen (je mehr leute, je schneller) bei feindlichen Burgen angreifen und bei eigenen burgen verteidigen..
>
> Vermutlich müssen wir für diese Implementierungen auch das user interface anpassen?
>
> versuche alles anzuwenden und ein neues testgame zu bauen

### Assistent

Der Assistent teilte zwischenzeitlich mit, dass die Bedienung vorbereitet
sei und die Spielregeln vor Integration und Test abgewartet würden.
