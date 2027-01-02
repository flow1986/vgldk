# Leaderlomania: Aufgaben und Builds vom 2027-01-02

## Zugänglicher Gesprächsstand

Der ältere Chatverlauf wurde für diese Fortsetzung zusammengefasst; 143
Nachrichten sind hier nicht im Wortlaut verfügbar. Fehlende Teile werden nicht
rekonstruiert. Diese Sicherung enthält die im aktuellen Kontext sichtbare
Aufgabenliste und den verifizierten Fortsetzungsstand.

Der Nutzer bat um folgende Änderungen:

> To do:
> - Mindestens 1 pax muss in burg frei bleiben.
> - Inselwahl: Leute mit Shift schneller einstellen (10er-Schritte) und
>   gehaltene Taste wiederholen lassen.
> - Fabrik: Ausrüstung bis einschließlich Epoche 4 ohne Fabrik herstellen;
>   Ausrüstung ab Epoche 5 benötigt die Fabrik.
> - Gegner auf „leicht“ sollen häufiger am Feld erscheinen und angreifen.
> - Epoche auch während der Menüs sichtbar halten.
> - „Nicht verfügbar“ und weitere allgemeine Sprachansagen ergänzen.
> - Eigenes Sprite je Waffe; Slots lückenlos in Waffenreihenfolge füllen.
> - Schwierigkeitsgrad im internen Editor-Dokument speichern.
> - Rohstoffarten und Startmengen begrenzt variieren (Mengen etwa 80–120 %).
>
> Dieses Mal Cart, Web und PDF-Anleitung bauen und danach alles pushen.

## Umgesetzter Stand

* Aufträge, Verteidigung und Truppenaufstellung lassen mindestens eine Person
  frei.
* `Shift`+`W`/`S` ändert die Insel-Personenzahl in Zehnerschritten; Halten
  wiederholt die Eingabe.
* Fabrik und Direktfertigung folgen der Epochengrenze 5.
* Leichte KI entscheidet häufiger sinnvoll, greift früher an und nutzt eine
  niedrigere Einheitenschwelle.
* Die Feldepoche erscheint in der Übersicht und bleibt in den Menüs sichtbar.
* Vier Thorsten-Ansagen wurden ergänzt: „Nicht verfügbar“, „Zu wenig Leute“,
  „Gebäude fehlt“ und „Kein Platz“.
* Für alle 24 Waffen gibt es eindeutige Sprite-Grafiken und sequenzielle
  Slots; die Referenzbilder und PDF wurden aktualisiert.
* Die Schwierigkeit wird im geöffneten Editor-Dokument gespeichert und daraus
  wieder geladen. Ohne Dokument meldet das Spiel, dass die Einstellung nicht
  gespeichert wurde.
* Startmengen werden auf 80–120 % der geländebasierten Richtwerte variiert.
  Mit 20 % Wahrscheinlichkeit ersetzt ein geländetypisches Alternativmineral
  das vierte Mineral eines Landfelds.
* Die dritte Spielgeschwindigkeit wurde von 200 auf 400 Schleifen pro Tick
  verlangsamt; die Geschwindigkeiten 1/2 und die Cursor-Geschwindigkeit
  bleiben unverändert. Der Web-Timer wurde entsprechend von 900 auf 1100 ms
  angepasst.

## Verifikation und Ergebnisse

* `make -C examples/leaderlomania6000 play-cart PYTHON=/home/codespace/.copilot/session-state/cfadcc1a-56f7-47ef-88c1-130b091547c9/z80-venv/bin/python`: erfolgreich;
  Regel- und Balance-Tests sowie 33 Z80-Emulator-Tests bestanden.
* `make -C examples/leaderlomania6000 web-check PYTHON=/home/codespace/.copilot/session-state/cfadcc1a-56f7-47ef-88c1-130b091547c9/z80-venv/bin/python`: erfolgreich;
  9 Browser-Tests bestanden.
* Sprite-Referenztests: 4 bestanden. PDF: 13 Seiten.
* KI-Simulation: mittel gegen leicht 59 Siege / 41 Niederlagen von 100;
  schwer gegen leicht 66 / 34; mittel gegen schwer 0 / 100.
* Cartridge: `examples/leaderlomania6000/out/leaderlomania-play-20270102-173617-935386Z.bin`,
  65.536 Bytes. Linker-Rest: 2701 Bytes Common-Code, 842 Bytes RAM,
  2519/4814/4608 Bytes in den drei Code-Bänken.
* Im Ausgabeordner liegen nur diese drei neuesten Play-Carts:
  `leaderlomania-play-20270102-173617-935386Z.bin`,
  `leaderlomania-play-20270102-173339-031851Z.bin` und
  `leaderlomania-play-20270101-084445-063763Z.bin`.
* Die Änderungen wurden in Emulator, Regeltests und Browser geprüft; ein
  physischer GL6000SL-Gerätetest dieser neuen Version ist noch nicht erfolgt.
* Die Änderungen sind lokal committet; der Push steht noch aus.
