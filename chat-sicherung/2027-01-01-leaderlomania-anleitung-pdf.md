# Leaderlomania: Überarbeitete PDF-Anleitung

## Zugänglicher Gesprächsstand

Der ältere Verlauf ist nur teilweise und zusammengefasst verfügbar. Die
vorherige Sicherung
[Luftabwehr und Schildwerte](2027-01-01-leaderlomania-luftabwehr-schilde.md)
bleibt unverändert; fehlende frühere Beiträge lassen sich nicht wörtlich
rekonstruieren.

Die Cart mit Luftabwehr und Schildwerten wurde mit Commit `13b06c6` gepusht.
Ein Gerätetest dieser Cart steht noch aus. Anschließend wünschte der Nutzer:

> überarbeite jetzt die anleitung (pdf)
> vorne schnellstart anleitung mit dem groben spielablauf.(für einsteiger halt)
> hinten ausführlicher, mit tabellen, mit bildern und namen der einheiten,
> rohstoffnamen bildern der gebäude aller epochen. rohstoffvorkommen usw.
> pushe dann

## Fortsetzungsstand

* `examples/leaderlomania6000/ANLEITUNG.md` ist die Quelle der neuen
  zwölfseitigen `ANLEITUNG.pdf`: vorn Schnellstart und Bedienung, hinten
  Tabellen zu Epochen, Gebäuden, allen Rohstoffen und anfänglichen
  Geländevorkommen, Waffen, Verteidigern und Schilden.
* Drei Vektorgrafiken zeigen sämtliche originalen Gebäude- und
  Truppensprites sowie die Waffenzuordnung. Die neun bewaffneten
  Truppensprites werden je nach Startepoche für verschiedene Waffen
  wiederverwendet; es gibt nicht für jede Waffe eine eigene Grafik.
* Die Illustrationen werden aus den Spieldaten erzeugt. Vier Tests prüfen
  ihre Pixel und Waffenzuordnung. Alle 40 Ausrüstungsnamen, Werte und 80
  Rezepte sowie 50 Geländevorkommen wurden mit den Spieldaten verglichen.
  Das PDF wurde erzeugt, inhaltlich und auf ausgewählten Seiten visuell
  geprüft. `README.md` dokumentiert die Erzeugung.
* Weder Spielcode noch Cart noch Webfassung wurden geändert. Ein
  umfassender Playtest und die Balanceprüfung bleiben offen.
