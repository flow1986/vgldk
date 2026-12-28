# Leaderlomania – UI-Entwurf und Waffenrückgabe

Stand unmittelbar vor dem vorgesehenen Push vom 28.12.2026. Diese Sicherung
ergänzt [den vorherigen Wirtschaftstest](2026-12-28-leaderlomania-wirtschaft.md).
Der Verlauf aus dem gelöschten Codespace und Teile des späteren Gesprächs
sind nur zusammengefasst zugänglich; fehlende Wortlaute werden nicht erfunden.

## Aktueller Stand für die Fortsetzung

* Der Schwerpunkt wurde auf Wunsch des Nutzers vom Spielprototyp zurück auf
  eine eigenständige UI-Cart mit Beispieldaten verlagert. Die vorherige,
  ebenfalls nicht auf dem Gerät getestete spielbare Menüversion bleibt
  erhalten.
* [UI-Testcart](../examples/leaderlomania6000/out/leaderlomania-ui-20261228-163442-195186Z.bin),
  65.536 Bytes, SHA-256
  `4fdde39f25a084a6075a4239072c39fe32f19866f86a3f46bab85a8225e37718`.
  [Anleitung und Grenzen](../examples/leaderlomania6000/README.md).
* Die Demo bietet zentrale Menüs, Beispiele für Bau und Forschung,
  zugeteilte Rohstoffarbeiter, neun Waffentypen sowie einzelne Bewegungen
  zwischen benachbarten Landfeldern. Bei Rückkehr in die einzige Beispielburg
  wird die Person frei und die Waffe typgetrennt eingelagert; sie kann erneut
  ohne erneute Rohstoffberechnung ausgegeben werden.
* `N` erzeugt ausschließlich Testvorrat. Planung, Wirtschaft, Kampf, KI,
  Sprache, Speicherung, weitere Burgen und Mehrparteienzustand sind keine
  simulierten Spielfunktionen. Ein Gerätetest der UI steht aus: Lesbarkeit,
  Bedienung, eventuelles Flackern und Stack-Schreibspur prüfen.
* Die UI benutzt aktuell nur Bank 0; die drei übrigen 16-KiB-Banken sind
  leer. Bankwechsel und sichere Rücksprünge einschließlich Interrupt- und
  Sprachzuständen sind noch nicht implementiert oder gerätetestet.
* UI-Hosttests, UBSan und zehn Z80-UI-Tests bestanden. Auch die Modelltests
  der älteren Grafik-, Mess- und Spielversion bestanden; deren vorhandene
  Images waren mit den jeweiligen Nachbauten bytegleich. Die neue UI-Cart
  stimmt mit dem gelinkten Programm überein, alle drei weiteren Banken sind
  mit `FF` gefüllt. `_CODE` belegt 7.554 Bytes und `_DATA` 941 Bytes
  einschließlich 768 Bytes reservierter Stack-Messbereich.

## Zugänglicher Austausch seit der letzten Sicherung

Zwischenzeitlich wurde eine spielbare Menüversion mit Personenverteilung
gebaut. Die Antworten des Assistenten und Einzelheiten des dazwischenliegenden
Verlaufs sind hier nicht vollständig im Wortlaut verfügbar.

### Nutzer

> gibts verschiedene rohstofftypen?

> haben wir (mit bank switching)noch paltz um später mehr zu implementieren?

> das userinterface gefällt mir so nicht. ich hätte es lieber so:
> man klickt bau an und kann dann mit + - oder so die leute zuweisen
> bei forschung klickt man forschung an (oder halt hotkey) und kann dann auch mit +- leute zuweisen
> usw
> vielleicht lässt sich das menu ja grafisch näher ans orginal bringen? mit übersicht wieviele leute grad was machen und wieviele leute in der basis sind und auf dem feld. sobald mann dann ins menu geht wird es groß in der mitte dargestellt und man kann leute zuweisen? eventuell mit untermenu usw?

> kann ich meine truppen vom feld zurück in die burg beordern?

> im orginal ist das so:
> ich baue truppen mit waffen, die schick ich auf ein feld. wenn ich die auf eins meiner burgfelder schicke, können sie entweder ins terrein zum verteiigen gehen, oder in die burg. wenn ich sie in die burg zurück beordere dann hab ich sie als freie mäner zur verfügung und das spiel merkt sich wieviele mit keulen oder so bewaffent waren. beim nächsten mal wenn ich truppen aufstelle ist dann die entsprechende anzahl an keulen schon vorhanden und braucht beim bau keine rohstoffe.war das verständlich?
>
> ich glaube wir gehen einen schritt zurück und verfeinert erstmal das user interface mit allen möglichkeiten, ehe wir ein spielbares test game bauen. berücksichtige auch das das spiel ja noch größer werden wird und wir nicht um bank switching rum kommen werden

> pushe dann noch wenn du das neue beispiel UI gebaut hast in dem wir alles testen können

### Assistent

> Die UI-Testcart ist gebaut. Ich prüfe jetzt noch die bisherigen Carts und ergänze die Anleitung samt Sicherung vor dem Push.
