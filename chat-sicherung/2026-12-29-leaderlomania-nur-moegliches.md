# Leaderlomania – alle Menüs zeigen nur Mögliches

Stand vor dem Push vom 29.12.2026, ergänzt
[den vorigen Stand](2026-12-29-leaderlomania-listenfilter.md).

## Nutzer

> ja bitte überall nur das erforschte anzeigen. auch bei den rohstoffen nur
> anzeigen was man tatsächlich aktell abbauen kann, neue rohstoffe durch ine
> erst anzeigen wenn mine gebaut usw... sont wähle ich ein feld, stelle fest
> das es mir nicht gefällt, lade neu und wähle ein anderes feld...
> also generell nur anzeigen was aktuell möglich ist

## Umsetzung

* Minen-Rohstoffe (Kohle, Eisen, Öl, Uran) sind ohne Mine unsichtbar und
  zählen auch nicht für Forschung oder Fabrik (Regeländerung, REGELN.md).
  Auf fremden/freien Feldern sind nur offene Vorkommen zu sehen.
* Bau: nur baubare Gebäude. Forschung: nur jetzt Erforschbares (Labor
  nötig: erst mit Labor), nur mögliche Rezepte.
* Fabrik und Baupläne: nur Erforschtes. Truppen: nur aufstellbare oder auf
  dem Feld stehende. Verteidigung: nur Lagerbestand, Plätze nur an
  vorhandenen Gebäuden. Reparatur: nur beschädigte, wenn Schild vorhanden.
* Auf der Testinsel ist auf Feld 1-2 ohne Mine zunächst nur Stein zu sehen
  und nichts zu erforschen; zuerst Mine bauen.

Cart:
[leaderlomania-play-20261229-155917-130485Z.bin](../examples/leaderlomania6000/out/leaderlomania-play-20261229-155917-130485Z.bin).
Modelltests bestanden, am Gerät noch nicht geprüft.
