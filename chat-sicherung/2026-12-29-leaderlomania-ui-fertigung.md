# Leaderlomania – UI-Fertigung und Gesprächsstand

Stand vor dem vorgesehenen Push vom 29.12.2026. Diese neue Sicherung
ergänzt [den vorherigen UI-Stand](2026-12-28-leaderlomania-ui-entwurf.md).
Der gelöschte Codespace und Teile des dazwischenliegenden Gesprächs sind
nicht vollständig zugänglich; sie liegen teilweise nur zusammengefasst
vor. Fehlende Wortlaute und Antworten werden nicht erfunden.

## Stand für die Fortsetzung

* Das Ziel bleibt eine eigenständige UI-Testcart mit Beispieldaten, bevor
  das größere Spiel entsteht. Der ältere spielbare Prototyp und diese Demo
  sind nicht miteinander verbunden.
* [Aktuelle UI-Cart](../examples/leaderlomania6000/out/leaderlomania-ui-20261229-025119-361946Z.bin),
  65.536 Bytes, SHA-256
  `7df9cde0a4f1a074b0f2ef810b2e49478919d93f2b7e8560446c28388c623ef0`.
  [Anleitung und Grenzen](../examples/leaderlomania6000/README.md).
* Neu gegenüber der vorigen Sicherung: separate feldbezogene Burgdaten,
  Rohstoffübersicht, Bau- und Forschungszähler, automatische Rückkehr nach
  Burgbau, Rückkehr aller Feldtruppen und Aufbewahrung ihrer Waffen,
  Reparatur, Bündnisanzeige, einstellbare Cursor- und Demogeschwindigkeit,
  Pause, schnelleres Kartenblinken, Bauplan- und Fertigungsmenü sowie zwei
  bedienbare Verteidigerplätze pro Gebäude.
* Fertigung verwendet vereinfachte Beispielkosten von einem Holz je Stück;
  Forschung schaltet Beispielpläne frei. Eine Drei-Gegner-Vorschau auf `4-4`
  ist statisch. Echte Kampfregeln, KI, Bevölkerungswachstum und vollständige
  Rohstoffwirtschaft fehlen. Baupläne zu verwerfen und mit anderen Rohstoffen
  neu zu erforschen ist auf Nutzerwunsch nicht vorgesehen.
* UI-Modelltests, UBSan und 28 Z80-Tests bestanden. Die neue BIN stimmt mit
  dem gelinkten Programm überein und die drei anderen 16-KiB-Banken sind
  mit `FF` gefüllt. `_CODE` belegt 16.331 Bytes ab `0x8020`; in der ersten
  Bank bleiben nur 21 Bytes. `_DATA` belegt 1.989 Bytes einschließlich
  768 Bytes Stack-Messbereich. Sichere Bankwechsel für weitere größere
  Erweiterungen müssen noch entwickelt und getestet werden; tatsächliche
  RAM- und Stackreserve ist nicht nachgewiesen.
* Die neue Version ist noch nicht am echten Gerät getestet. Besonders
  Blinkgeschwindigkeit, Lesbarkeit, Bedienung und eventuelles Flackern
  prüfen; mit `Q` die Stack-Schreibspur ansehen. Die vorher gemeldeten
  74 Bytes stammen aus einer anderen Mess-Cart und sind keine Garantie.
* Pro Cart-Variante nur die drei neuesten zeitgestempelten BINs behalten.

## Zugänglicher Austausch seit der vorigen UI-Sicherung

Die folgenden Nutzerbeiträge sind im zugänglichen Kontext noch wörtlich
enthalten. Die dazugehörigen früheren Assistentenantworten sind nur
teilweise zusammengefasst verfügbar.

### Nutzer

> sieht gut aus.
> ein paar anmerkungen:
> mach in den untermenus wasd: ad rostoff (holz,erz,usw), ws(+-) => is ergonomischer weil es gut zugänglich is und esc gleich daneben
> schreibe (b)au, (f)orsch, (r)oh,(t)rupp, (z)iehen beim menu inter hauptansicht (und passe die hotkeys an) dann hat da rechts daneben noch ein counter der die verbleibende zeit bis fertigstellung anzeigt platz
> im untermenu rohstoffe noch ein weiteres untermenu auf z.b e => das soll eine übersicht anzeigen wieviele leute auf welchen rohstoff sind.
> oder wir machen das untermenu anders, tabelarisch:
> rohstoff, leute,benötigtes gebäude, abgebaute menge (könnte man typ nennen, ist kürzer=>also mine oder offen) da müsste platz für 8 rohstoff typen sein, 2 neben und 4 untereinander. rohstoff anwählen mit cursor oder ws, dann kann man mit ad die leute auswählen
> wenn leute mit forschung oder bau fertig sind, dann müssen sie automatisch auf frei zurück
>
> das ziehen menu könnten vereinfachen: mann schickt über trupp einheiten aller möglichenen typen aufs eigene feld, wenn man dann auf ziehen geht nimmt er alle einheiten auf dem feld und man kann auswählen auf welches feld gezogen werden soll. das reicht, da brauchen wir keine auswahl welche truppentypen geschickt werden sollen, ist einfacher und funktioniert im orginal ähnlicher
> der cursoer ist akuell 3 punkte, der sollte dann wieder ein pfeil sein
>
> die gesamtübersicht links unter der karte gefällt mir sehr gut, da sind immer alle leute gleich ersichtlich, da wo jetzt esc steht könnte noch die gesamtanzahl der truppen auf dem feld stehen, esc als zurück muss da nicht extra stehen, das ist eigentlich klar
>
> ein hotkey in der gesamtansicht wäre noch schön, der bei gedrückter taste, oder als toggle was einfacher ist den vollen waffennamen ausschreibt(dazu einfach symbol und gegnersymbol überdecken un da den namen hinschreiben)
>
> oben in der mitte in der hauptansicht noch die Epoche des aktiven feldes anzeigen
> rechts unten könnte man noch ein bündniss menu machen in der form: bündniss:keins daneben alle 3 Gegner Symbole  zum anklicken, wenn ein Gegner angeklickt wird und ein bündniss eingeht, dann steht bei bündiss: (Symbol) oder mehrere Symbole =>die bündniss anzeige müsste zwei zeilen haben: erste zeile eigenes bündniss: mit keins, oder den entsprechenden Symbolen, zweite zeile gegnerbündnisse: mit keins oder den entsprechenden Symbolen. (bei 4 Parteien kann es nur max 2 Bündnisse geben, ein Partei und 3 partein, 2 und 2 partein, oder keine bündnisse=> 2 zeilen reichen um alles anzuzeigen)

### Nutzer

> am geräte getestet
>
> speedanzege fehlt, die könnte ganz rechts oben sein.
>
> die Gegner Symbole auf der karte sind falsch dargestellt, entweder ein strich oder einzelne punkte.
> dann die freien leute ändern sich pro feld nicht, jedes feld muss seine eigenen anzahl an leuten haben, kann aber sein, das das gerade nur in der testcart ui cart so ist. wenn eigene truppen auf ein freies feld kommen brauchen wir irgendwo noch einen counter wie lange die truppen brauchen bis eine burg gebaut ist, kann auch einfach in der mitte der gebäude ansicht sein, da ist ja zu dem zeitpunkt kein gebäude.
> verteidigungs menu (und verteidigunswaffen in der forschung mit typenanzeige (v) für verteidigung oder (a)für angriff brauhen wir auch noch)
> was wir auch noch komplett vergessen haben ist Gebäude zu reparieren? im orginal gibt's dafür glaub ich schilde oder so um erforschen, diese können dann gegen rohstoffkosten eingesetzt werden um Gebäude zu reparieren. das müssen wir auch noch rein packen.
> Gebäude werden gerade nicht angezeigt (hab mal ne burg fertig gebaut,kam aber nicht) kann aber sein das das in der test ui cart nicht angedacht war?
> wenn wir die bündnissanzeige mittig unten wo jetzt ui-entwurf steht eizeilig mit 2 spalten machen haben wir rechts noch platz für 2 weitere menueinträge(reparieren und verteidigung?
> die blinkenden Vierecke auf der karte zum symbolisieren ob Truppen auf dem Feld sind, sind hier im test ui auch nicht drinn?

### Nutzer

> sieht gut aus. wenn ein freies feld fertig mit burg bebaut ist, sollen alle truppen automatisch in diese burg gehen. dann brauchen wir noch die möglichkeit alle truppen die auf einem feld sind in die entsprechende burg zu versetzten. vielleicht im truppen menu noch bei waffenauswahl den punkt alle machen? dann kann mann alle truppen schnell in die burg beordern? oder hast du ne bessere idee?
> im späteren spielverlauf muss man ja mal schnell 50 oder mehr truppen erstellen, können wir vieleicht shift verwenden und gedrückt halten um in den untermenus mit ws 10 statt nur 1 zu erhöhen oder erniedrigen?
> wasser wird auf der karte noch als 3 punkte angezeigt
> ist es schwer bei ws eingaben auch gedrückt halten zu erfassen und zu erhöhen und erniedrigen? um nicht jede  erhöhung/erniedrigung einzeln drücken zu müssen?
> mit welcher taste ändere ich die spielgeschwindigkeit? könnte man auf (g) legen? für geschwindikeit
> die 4 gebäude gefallen mir sehr gut. ich denke wir lassen die gebäude für jede epoche gleich. man sieht ja an der epochenanzeige oben in welcher epoche man ist. spart speicherplatz? oder nimmt das viel platz weg wenn wir pro epoche eigene spirtes für die gebäude machen?
> das alignment gefällt mir bei den gebäuden noch nicht. der gebäudename ist nicht zwingend nötig, die gebäudegesundheit muss mittig über dem jeweiligen gebäude stehen. die gebäude sind aktuell 16x16? das würde passen wir müssen auf der ansicht auch noch 1-2 verteidiger pro gebäude anzeigen können. ideen?

### Nutzer

> der cursor ist jetzt rasend schnell, vermutlich wegen der änderung das man ws gedrückt halten kann? allerdings wäre eine einstellbare cursor geschwindikeit cool, vieleicht mit (c) und anzeige dafür oben neben der (g) anzeige.
> die waffennamen mit n anzeigen funktioinert, aber die burggrafik wird dabei überdekct. lass die waffenanzahl in der ansicht weg, dann müsste das passen.
> (e) repar bitte so schreiben: r(e)par
> wenn ich auf der karte ein feld mit wasser anklicke sollte auf der hauptanzeige auch wasser erscheinen,oder das feld ist gar nicht anklickbar,geht auch. man kann da ja eh keine truppen hinschicken

### Assistent

Die UI-Cart wurde mit drei Cursorstufen, Namensanzeige ohne Zahlen,
`R(E)PAR` und nicht auswählbaren Wasserfeldern gebaut. Modelltest und 23
Z80-Tests bestanden; ein Gerätetest und ein Push standen noch aus.

### Nutzer

> wie siehts speicherplatz mäsig aus? müssen wir schon bank switchen?
> vergeliche mit megalomania und gigalomania, ob wir jetzt das ui soweit gebaut haben dass wir die ganze spiellogik usw recht nah nachbauen können, oder fehlt noch was essentielles? im orginal konnte man erfoschte waffen uswwieder vergessen um neu zu forschen (mit anderen rohstoffen) aber das sprengt glaub ich den rahmen.
>
> (c)1 ist zu langsam. mach c2 zu c1, c3 zu c2 und bei c3 einen neuen schnelleren cursor

### Assistent

Die damalige UI belegte 13.702 Bytes Code und ließ 2.650 Bytes in Bank 0.
Fertigung, Baupläne, Verteidigerplätze und echte Kampf- und Wirtschaftslogik
wurden im Vergleich als fehlend genannt. `C1` und `C2` wurden auf die
vorherigen Stufen `C2` und `C3` gesetzt, `C3` schneller gemacht. Das
verlinkte Image war noch nicht auf dem Gerät getestet und nicht gepusht.

### Nutzer

> das truppenblinken auf der karte darf auch noch viel schneller sein.
> kannst du in das ui testcart die fehlenden funktionen für ein späteres spiel das sich nah am original spielen lässt nach bisherigen ui vorgaben ergänzen?den punkt mit bauplänen vergessen um mit anderen rohstoffen das gleiche herzustellen brauchen wir nicht zu implementieren.
>
> mach das noch und pushe dann

### Assistent

Die oben beschriebenen zusätzlichen UI-Demofunktionen und Tests wurden
ergänzt. Diese Sicherung wird zusammen mit ihnen committed, bevor der
angeforderte Push ausgeführt wird.
