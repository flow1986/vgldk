# Leaderlomania – Fertigungstasten und Gesprächsstand

Stand vor dem vorgesehenen Push vom 29.12.2026. Diese Sicherung ergänzt
[den bisherigen Stand](2026-12-29-leaderlomania-bauplan.md). Ältere
Gesprächsteile und der gelöschte Codespace sind nicht vollständig zugänglich;
fehlende Wortlaute werden nicht erfunden. Zwischenmeldungen und Werkzeugausgaben
sind nachfolgend zusammengefasst.

## Stand für die Fortsetzung

* [Aktuelle UI-Testcart](../examples/leaderlomania6000/out/leaderlomania-ui-20261229-031208-407370Z.bin)
  für 27C512, 65.536 Bytes, SHA-256
  `b2568a563bb63fcf08dccb1176c0e3bc3c831f5bb03842da73bb2981a0598882`.
  [Anleitung und Grenzen](../examples/leaderlomania6000/README.md).
* Im Fertigungsmenü ändern `+`/`-` die Auftragsmenge; `W`/`S` weisen
  Fabrikarbeiter zu. Gemeinsame ein Pixel breite Trennlinien und um ein Pixel
  tiefere Schrift entzerren das rechte Hauptmenü.
* Host-Modelltest und 33 Z80-Tests bestanden. Das Image stimmt mit dem
  gelinkten Programm überein; die anderen drei 16-KiB-Banken sind mit `FF`
  gefüllt. `_CODE` belegt 16.250 Bytes ab `0x8020`; in der ersten Bank
  bleiben 102 Bytes. `_DATA` belegt 1.989 Bytes einschließlich 768 Bytes
  Stack-Messbereich. Sichere Bankwechsel und eine tatsächliche RAM- und
  Stackreserve sind noch nicht nachgewiesen.
* Dies ist eine UI-Demo, kein fertiges Spiel. Die neue Cart ist noch nicht am
  Gerät getestet; insbesondere Fertigungstasten, Lesbarkeit und Stackspur
  prüfen. Pro Cart-Variante nur die drei neuesten zeitgestempelten BINs behalten.
* Für die spätere Spiellogik vorgemerkt: Fertigung und Bauplan sollen bis zu
  drei Rohstoffkosten pro Stück anzeigen. Benötigte Rohstoffe werden bei
  Fertigstellung eines Stücks gemeinsam abgezogen; fehlt etwas, pausiert der
  Auftrag mit Hinweis. Beispiel: `HOLZ:01 ERZ:02 STEN:01 L:000`, wobei `L`
  den Lagerbestand des fertigen Produkts bezeichnet. In der Demo kostet derzeit
  weiterhin jeder Typ nur ein Holz. Spiellogik erst in der nächsten Sitzung.

## Zugänglicher Austausch seit der vorigen Sicherung

### Nutzer

> im fertigungsmenu hast du m und n um die anzahl der zu fertigenden teile einzustellen.  n geht, aber m nicht(vermutlich weil m mit dem menueintrag farbik belegt ist?)die tasten kannst du auf +- legen.
>
> das menu an sich sieht etwas gestaucht aus. teilweise sind ränder 2 pixel breit, da reicht überall 1 pixel und die schrift ist 1 pixel zu weit oben im kasten, die könnte man vertikal im kasten zentrieren

### Assistent

Die oben verlinkte neue Testcart wurde gebaut; `+`/`-`, `W`/`S` und die
Menürahmen wurden wie oben beschrieben angepasst. 33 Z80-Tests bestanden;
ein Gerätetest steht noch aus. Zu diesem Zeitpunkt war noch nicht gepusht.

### Nutzer

> bei fertigung sthe ja jetzt holz:01 um beispiel. wie machen wir das wenn ein typ 2 oder 3verschiedene rohstoffe braucht?

### Assistent

Vorschlag: Bis zu drei Rohstoffkosten pro Stück in Fertigung und Bauplan
anzeigen, zum Beispiel `HOLZ:01 ERZ:02 STEN:01 L:000`. `L` bezeichnet den
Bestand fertiger Waffen; Rohstoffvorräte bleiben im Rohstoffmenü sichtbar.
Alle benötigten Rohstoffe würden pro fertigem Stück gemeinsam abgezogen; fehlt
einer, pausiert der Auftrag mit einem Hinweis. Das ist noch nicht implementiert.

### Nutzer

> merk dir das vor. gamelogic machen wir in der nächsten sitzung. pushe dann noch alles
