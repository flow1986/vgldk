# Leaderlomania: Gerätetest nach dem Rohstoffumbau

## Zugänglicher Gesprächsstand

Der ältere Verlauf ist nur teilweise und zusammengefasst zugänglich. Die
vorherige Sicherung [Rohstoffe und RAM](2027-01-01-leaderlomania-rohstoffe-ram.md)
beschreibt den Umbau und die noch offenen Prüfungen; fehlende Teile des
Verlaufs sind nicht rekonstruierbar.

Die neue Spielcart und die vorherige Chat-Sicherung wurden mit Commit
`d34080d` auf `master` gepusht.

Der Nutzer fragte, ob die 871 freien Bytes für Netzwerk reichen. Antwort:
Vermutlich für eine schlanke serielle Verbindung zum ESP, der WLAN und
Serververbindung übernimmt; gesichert ist das erst nach Implementierung und
Gerätetest. Die 871 Bytes sind die rechnerische Linker-Reserve, zusätzliche
Puffer, Verwaltungsdaten und Stackverbrauch müssen gemessen werden.

Nutzer:

> aktuell läuft das spiel rund, der umbau hat funktioniert.
> playtest und balancing hast du noch nicht gemacht?

Die automatischen Regel- und KI-Simulationen bestanden; ein umfassender
Playtest und die Balanceprüfung aller 24 Kampagneninseln nach dem Umbau stehen
noch aus. In einer Simulation verlor „mittel“ alle 100 Partien gegen „schwer“;
die Balance ist deshalb weiter zu untersuchen.

Nutzer:

> pushe noch alles, auch das die aktuelle cart am gerät läft

## Fortsetzungsstand

Die Nutzer-Rückmeldung betrifft die aktuelle 64-KiB-Spielcart
`leaderlomania-play-20270101-021604-076421Z.bin`. Sie bestätigt grundsätzliches
Funktionieren am Gerät, aber keine vollständige Prüfung aller Funktionen,
Speicherzustände oder der Kampagnenbalance. Die vorhandene Dokumentation wurde
entsprechend aktualisiert.
