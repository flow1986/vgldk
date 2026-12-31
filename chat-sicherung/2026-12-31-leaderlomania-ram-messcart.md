# Leaderlomania: RAM-Messcart

## Gespräch und Fortsetzungsstand

Der ältere Verlauf ist nur teilweise und zusammengefasst zugänglich. Die
Anforderungen und das verfügbare Gespräch bis zur Beauftragung stehen in
`2026-12-31-leaderlomania-plan.md`; frühere Sicherungen bleiben erhalten.
Der Plan wurde als Commit `cd40fc1` gepusht.

Der letzte Auftrag des Nutzers lautete:

> schreib den plan mit zusätzlichen rohstoffen, und was wir sonst noch ändern wollen (epochenanzeige bei plänen, typenanzeige usw)
> pushe dann alles
> dann bau dir testcart (möglichst so, dass ich recht schnell rausfinden kann was noch an ram verfügbar ist)
> und pushe das auch.

Die separate RAM-Messcart basiert auf dem bestehenden Spiel, ohne die
geplanten Regeländerungen umzusetzen. Sie zeigt nach dem Start die
Linker-Datenreserve und die bisherige Stack-Schreibspur. Nach ausdrücklicher
Bestätigung überschreibt sie außerdem `DBB8–DFFF` in der aktiven RAM-Bank
mit einem Testmuster und zeigt die Anzahl noch passender Bytes. Im Spiel
zeigt `Q` die Werte erneut. Ein unverändertes Muster ist kein Nachweis für
sicher freien oder unabhängigen RAM; der Test kann Daten zerstören. Die
Bedienung, Sicherungshinweise und Grenzen stehen im Leaderlomania-README.
Hardwareergebnisse liegen noch nicht vor.

Die drei gezielten Diagnosetests und die normalen Regel- und 22 Z80-Tests
liefen erfolgreich. Die veröffentlichte Spiel-BIN ist unverändert. Ein
Neubau aus dem aktuellen Quellstand ist jedoch nicht bytegleich mit dieser
älteren BIN; seit deren Erstellung wurden bereits vor der Messcart unter
anderem der Browserport und die gemeinsame Speicherfunktion geändert. Die
Messcart verwendet den aktuellen Quellstand und ist selbst nicht am Gerät
getestet.
