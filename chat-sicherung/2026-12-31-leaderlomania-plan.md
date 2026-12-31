# Leaderlomania: Spieltest und weiterer Plan

## Gespräch und Stand

Der ältere Verlauf ist nur teilweise und zusammengefasst zugänglich; frühere
Sicherungen bleiben unverändert. Letzter gepushter Stand vor dieser Sitzung
war `7fe2e46`. Die aktuelle Cart lief laut Nutzer am echten GL6000SL, die
Browserfassung ebenfalls.

Nutzer:

> hab jtzt ein paar partien gespielt.
>
> sowohl web, als auch cart am echten 6000er.
>
> was mir aufgefallen ist:
> das rhstoff balancin ist in den ersten epochen zu einfach. man braucht eigentlich für alles nur holz und stein.
> eventuell können wir knochen auch frei ohne männer einsammeln lassen und die pläne anpassen?
>
> dann brauchen wir aufjeden fall ein plan vergessen funktion, die ist doch wichtiger als gedacht. und gut wäre es, wenn man beim forschen schon auswählen kann welchen der beiden (oder vielleicht 3) pläne erforscht werden soll? (ist zwar anders als im orginal, halte ich aber für ne sinnvolle ergänzung weil das ui ja wesentlich minimalistischer ist)
>
> dann wäre es beim forschen gut, wenn man gleich sieht zu welcher epoche die waffe gehört (da reicht ja ne zahl hinter der waffe, oder e1,e2,e3 usw)
> und man muss beim forschen schon sehen ob das ne (a) angriffs oder (v) verteidigungswaffe ist. das ist aktuell noch unklar wenn man nicht die waffentypen alle im kopf hat
>
> viellicht können wir auch auf 10 statt 8 rohstoffe erweiterm, falls das ui das noch hergibt?
>
> die ersten level der kampgane sind zu leicht, ich muss eingentlich nur bis epoche 3 forschen 2-3 starke waffen bauen und kann dann die gegener überrennen.
> ich glaube es gibt aktuell einen counter ab wann der gegener erst truppen einsetzen kann. ich bin in den ersten epochen bisher nie gegnern auf dem feld begegnet (nur ein paar mal gebäudeverteidigung)
>
> dann noch ne andere frage:
> ist es sehr viel aufwand das so zu machen, dass es bei regeländerung leicht ist die web und die cart version paralell zu halten?
>
> zeig mir erstmal deine vorschläge und überlegungen dazu,bevor du was änderst

Es wurden zwei wählbare Rezepte, Plan vergessen mit Bestätigung,
Epoche/Typ-Anzeige und schrittweise KI- und Rezeptbalance vorgeschlagen. Die
Spielregeln und Zeichenfunktionen sind bereits überwiegend zwischen Cart und
Web geteilt. Die derzeitige Cart hat laut Build 193 Bytes freie Datenreserve
unter `D000` und einen 3.000-Byte-Bildpuffer ab `D000`.

Nutzer:

> zwischeneinwurf: vielleicht gehen sogar mehr als 10 rohstoffen, weil es ja unwahrscheinlich ist, das ein feld alle verfügbaren rohstoffen anzeigt?
>
> die ram größe hast du mal festgelgt, glaubst du die kann man vergrößern? (vielleicht gibts da schon irgendwo hier im repo anhaltspuntke)

Eine feldbezogene kompakte Speicherung und eine Messcart wurden vorgeschlagen.
Ein Verschieben des Bildpuffers könnte rechnerisch bis zu 1.096 Bytes im
aktuellen RAM-Fenster erschließen; deren sichere Nutzung ist nicht belegt.
Weitere RAM-Banken und Stackverkleinerung bedürfen gesonderter Tests. Die
alte Stack-Messung stammt nicht aus der heutigen Spielcart.

Nutzer:

> wiviele rohstoffe gitbs im orginal, bzw gigalomania?

Der eingesehene Gigalomania-Quelltext enthält 20 Rohstoffe: vier automatisch,
vier Tagebau und zwölf Mine. Für das ältere Mega Lo Mania wurde die Zahl nicht
unabhängig geprüft.

Nutzer:

> sehr gut.
> dann nehmen wir 16 rohstoffe.
> 3 automatisch gesammel
> 3 tagebau (das wäre neu)
> 10 mit mine
>
> wäre es möglich ne testcart zu bauen die das tatsächlich verfügbare ram bestimmen kann?

Eine Messcart auf Basis des Spiels wurde vorgeschlagen; Messungen können keine
universell sichere Speichergrenze beweisen. Erz ist bereits Tagebau.

Nutzer:

> nimm zusätzlich noch auf:
> wenn du keine editor datei erkennst, dann lege eine neue an für speicherstände. egal ob was überschrieben wird

> schreib den plan mit zusätzlichen rohstoffen, und was wir sonst noch ändern wollen (epochenanzeige bei plänen, typenanzeige usw)
> pushe dann alles
> dann bau dir testcart (möglichst so, dass ich recht schnell rausfinden kann was noch an ram verfügbar ist)
> und pushe das auch.

## Fortsetzung

Der Plan steht im Leaderlomania-README. Danach soll eine separate, schnell
ablesbare RAM-Messcart gebaut, getestet, dokumentiert und gesondert gepusht
werden. Änderungen an Spielregeln oder normaler Cart sind damit noch nicht
beauftragt. Messwerte sind nur für getestete Situationen gültig.
