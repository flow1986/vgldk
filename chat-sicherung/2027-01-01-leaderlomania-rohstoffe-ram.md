# Leaderlomania: Rohstoffe, Forschung und RAM

## Zugänglicher Gesprächsstand

Der ältere Verlauf ist nur teilweise und zusammengefasst zugänglich; 130
Nachrichten fehlen im aktuellen Kontext. Frühere Sicherungen bleiben
unverändert. Fehlende Teile und Inhalte der früher gesendeten Bilder und
Dateien lassen sich nicht wortgetreu rekonstruieren.

Nach dem BASIC-Bank-Praxistest fragte der Nutzer, ob frühere RAM-Cart-Dumps
zur Beurteilung genügen und ob die Editor- und BASIC-Bank alternativ für
Variablen oder persistenten Speicher nutzbar seien. Die Editor-Bank soll für
Leaderlomania-Spielstände erhalten bleiben. Nach dem Flashen fragte der
Nutzer nach dem Testablauf und sandte zwei Fotos. Laut zugänglicher
Zusammenfassung zeigte der Test nach 720 Zugriffen einen Zugriffsfehler und
`8174/8192`; die 1096 Bytes blieben unverändert, Stackspur `111/768`. Die
Ursache ist ungeklärt.

Anschließend fragte der Nutzer, ob die zusätzlichen 1096 Bytes hinter dem
Bildpuffer und eine Optimierung der Rohstoffe für die besprochenen Änderungen
reichen. Diskutiert wurde, das Spiel zunächst in der aktiven RAM-Bank zu
belassen und eine zweite Bank erst nach weiterer Prüfung eventuell für
Netzwerkpuffer einzusetzen. Der Nutzer beschrieb die geplante Vernetzung:
Der 6000er soll seriell mit einem ESP kommunizieren, der die Verbindung zum
Server übernimmt; Datenformat und Synchronisation sind noch offen.

Auftrag des Nutzers:

> ok, dann bau jetzt das spiel neu mit den zusätzlichen 1096 hinter dem
> bildpuffer (oder den bildpuffer an diese adresse zu legen um zusammenhängen
> ram bereich fürs spiel zu haben, entscheide das selber)
> rohstoffe optimieren und alles andere uiwas wir besprochen haben auch mit rein

Die fertig gebaute Cart, die Tests und die noch ausstehende Hardwareprüfung
wurden mitgeteilt. Danach lautete der nächste Nutzerauftrag: „push“.

## Stand für die Fortsetzung

* Der 3000-Byte-Bildpuffer liegt bei `D448–DFFF`. Der Linker meldet 4321 Byte
  Daten inklusive 768 Byte Stackreserve ab `C000`; bis zum Bildpuffer bleiben
  871 Byte frei. Die Stackreserve ist kein Beweis für den Höchstverbrauch.
* 16 Rohstoffe: drei automatisch gesammelt, drei im Tagebau, zehn in der Mine.
  Pro Feld werden zehn Vorkommensplätze geländeabhängig zugeordnet.
* Forschung bietet Rezeptwahl A/B; Baupläne lassen sich nach Bestätigung
  vergessen. Typ und Epoche werden angezeigt, die Rohstoffliste hat Seiten,
  KI und Browserfassung wurden angepasst.
* Ist kein Editor-Dokument erkennbar, legt die Kampagnenspeicherung eines an;
  vorhandene Editor-Daten können dabei überschrieben werden.
* Die Spiel-BIN ist
  `examples/leaderlomania6000/out/leaderlomania-play-20270101-021604-076421Z.bin`,
  65536 Byte, SHA-256
  `80515ec29273a8d6e26daf89d3198284f2ca50e3dd2fb9e0b31687cd5ce295cf`.
  Es bleiben drei Spiel-BINs erhalten.
* Regeltests, 24 Cart-Modelltests, 12 Diagnose-Modelltests und acht
  Browsertests bestanden. Die neue Spielcart ist noch nicht am echten Gerät
  getestet; insbesondere RAM-Verhalten und Kampagnenbalance bleiben offen.
* Die veröffentlichte ältere RAM-Mess-BIN bleibt unverändert und testet nicht
  den neuen Spielstand. Der Diagnosequelltext prüft bei einem Neubau den freien
  Bereich unter dem verschobenen Bildpuffer.
* Anleitung und Regeln stehen unter `examples/leaderlomania6000/`; die dortige
  PDF-Anleitung beschreibt ausdrücklich eine ältere Version.
