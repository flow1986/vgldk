# Leaderlomania – Spielregeln und Gesprächsstand

Stand vor dem vorgesehenen Push vom 29.12.2026. Diese Sicherung ergänzt
[den bisherigen Stand](2026-12-29-leaderlomania-truppenrueckruf.md).
Ältere Gesprächsteile und der gelöschte Codespace sind nicht vollständig
zugänglich; fehlende Wortlaute werden nicht erfunden.

## Stand für die Fortsetzung

* Neu: [Regelentwurf mit Tabellen](../examples/leaderlomania6000/REGELN.md).
  Er ist noch nicht implementiert und noch nicht ausbalanciert.
* Offen sind die vier Entscheidungen am Ende des Entwurfs: Sammeln ohne
  Leute, Aufstiegsregel, Zusatzwaffen und Startepoche einer neuen Burg.
* Vor der Gamecart wird Bankwechsel benötigt (88 Bytes frei in der ersten
  Bank der UI-Cart).
* Keine neue Cart in diesem Schritt; die UI-Testcart ist unverändert.

## Zugänglicher Austausch seit der vorigen Sicherung

### Assistent

Die vorige Änderung (Sammelrückkehr auf `U`) wurde als `66fdda3` gepusht.

### Nutzer

> ok, bevor wir jetzt die gamecart bauen, sollten wir erstmal die regeln
> festlegen und vielleicht ein paar tabellen usw bauen. wir versuchen uns da
> so nah wie möglich und mit unserem jetzigem user interface am orginal zu
> halten
>
> Ziel: 8 Rohstoffe sinvoll verteilen, festlegen was offen und was mit mine
> abzubauen ist. Forschung dafür deklarierern, mehrere kombinationen für die
> glech ewaffe müssen möglich sein. nicht jedes terrain kann jede resouce
> haben. rohstoffe können auf einem feld ausgehen.
>
> epochen: ich hätte 7-8 epochen vorgeschlagen. zeitraum von steinzeit durch
> die wichtigsten epochen bis in die neuzeit.
>
> waffen: 2-3 waffen pro epoche, 1 verteidigung pro epoche. man kann
> gleichzeitig 9 waffen anzeigen wenn ichs richtig im kopf hab. wenn eine
> insel z.b in epoche 1 startet, kann sie sich maximal bis epoche 3
> weiterentwickeln usw halt dich bei den waffen ans orginal
>
> es entwickelt sich immer nur ein feld, abhängig von erforschten waffen,
> verteidigung, schild, gebäude, nicht die ganze insel => es kann also
> vorkommen das ein inselfeld noch epoche 1 und ein anderes epoche 2 oder 3
> ist.
>
> truppen können nur an angrrenzende und diagonal angrenzende felder geschickt
> werden. außer flugzeuge und atomraketen, die kommen überall hin.

### Assistent

Regelentwurf erstellt: 8 Epochen, Aufstieg je Feld bis Startepoche + 2, je
Epoche 3 Angriffswaffen, 1 Verteidigung und 1 Schild mit zwei Rezepten,
8 Rohstoffe (Holz, Stein, Knochen, Erz offen; Kohle, Eisen, Öl, Uran mit
Mine), 5 Geländearten mit endlichen Vorkommen, Bewegung in 8 Richtungen,
Luftwaffen und Atomrakete überallhin. Vier Entscheidungen wurden erfragt.

### Nutzer

> push
