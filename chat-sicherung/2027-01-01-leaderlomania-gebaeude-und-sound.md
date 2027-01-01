# Leaderlomania: Gebäude, Tempo und Kampflaute

## Zugänglicher Gesprächsstand

Der ältere Verlauf ist nur teilweise und zusammengefasst zugänglich. Die
vorherige Sicherung [Angriffsstärke](2027-01-01-leaderlomania-angriffstaerke.md)
bleibt unverändert; fehlende frühere Gesprächsteile sind nicht
rekonstruierbar.

Auf die Frage nach eigenen WAV-Geräuschen wurde erklärt, dass der Sprachchip
keine WAV direkt abspielt, sondern die Aufnahme zuerst in LPC umgewandelt
werden muss. Sprachähnliche Rufe sind eher geeignet als detailreiche Geräusche;
die Qualität muss am Gerät geprüft werden.

Der Nutzer wünschte anschließend einen Klang für Gebäudeangriffe, bevorzugt
den vorhandenen Thorsten-Laut „Klonk“, während die anderen beiden Laute für
Truppenkämpfe bleiben. Weitere Wünsche: Angriffsstärke im Forschungs- und
Truppenmenü, Einzel- statt Fünferschritte bei der Personenzahl der
Kampagneninselauswahl und langsameres Spieltempo ohne absichtliche Änderung
der Cursorgeschwindigkeit. Der Nutzer meldete, dass das Spiel mit den
zusätzlichen Rohstoffen wesentlich besser läuft.

Diese Änderungen wurden umgesetzt und mit Cart-, Diagnose- und Browsertests
geprüft; die neue Cart und die aktualisierte Browserfassung waren zu diesem
Zeitpunkt noch nicht gepusht. Die Cart mit diesen Änderungen allein ist
`leaderlomania-play-20270101-082618-502060Z.bin`.

Der Nutzer fragte, ob epochenabhängige Gebäudesprites vor allem ROM statt RAM
benötigen. Die vorhandenen 8×8-Grafiken liegen im ROM; 4 Gebäude für
8 Epochen benötigen 256 Byte Grafikdaten. Der Bildpuffer wird weiterhin
verwendet.

Nutzer:

> für die zukunft web nur aktualisieren, wenn ichs explezit sage, cart reicht
> für kleine änderungen vollkommen
>
> dann mach die gebäude sprites noch, mach dan die play cart und pushe alles

## Fortsetzungsstand

* Vier Gebäude haben nun für jede der acht Epochen unterschiedliche
  8×8-Grafiken. Die Feldübersicht und die Bauvorschau verwenden die Epoche des
  jeweiligen Feldes; das Hauptmenü zeigt die erste Epoche.
* Die neue Spielcart ist
  `examples/leaderlomania6000/out/leaderlomania-play-20270101-083114-292129Z.bin`
  (65536 Byte), SHA-256
  `20531ced3d78fbf7757a19eaff2a862e9a463a583d7e0b908542ccffcf6ca1c3`.
  Drei Spiel-BINs bleiben erhalten.
* Regeltests, 29 Cart-Modelltests und 12 Diagnose-Modelltests bestehen.
  Für die vorherigen Änderungen bestanden acht Browsertests. Die Webausgabe
  wurde für die Gebäudegrafiken auf Nutzerwunsch nicht neu gebaut und zeigt
  weiterhin die älteren Grafiken.
* Laut Linker bleiben 871 Byte RAM und 3266 Byte in der Grafik-ROM-Bank frei.
  Der Bildpuffer und die 768 Byte Stackreserve bleiben unverändert.
* Die neue Cart einschließlich Tempo, Geräuschen, Anzeigen und Gebäudegrafiken
  muss noch am echten Gerät getestet werden. Ein umfassender Playtest und die
  Kampagnenbalance stehen weiterhin aus.
