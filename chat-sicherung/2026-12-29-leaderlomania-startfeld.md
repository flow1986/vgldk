# Leaderlomania: Startfeldwahl im Editor

Sicherung des zugänglichen Verlaufs; ältere Teile stehen in den früheren
Dateien dieses Ordners. Antworten sind sinngemäß zusammengefasst.

## Verlauf

**Nutzer:** „funktioniert, hab ne beispiel text datei im editor gemacht, die
kann eingelesen werden. auch kampagne kann ich anwählen und lande dann im
testspiel. netzwerk und schwierigkeit auch.
ein punkt noch für den editor, da brauchen wir nach der leute auswahl noch eine
auswahl auf welchen feld man starten will(zufällig die reihenfolge bestimmen
wer zuerst sein feld setzen darf)“

**Assistent:** Startfeldwahl mit ausgeloster Reihenfolge eingebaut.

## Stand für die Fortsetzung

* Gerätetest der Vorversion: Hauptmenü, Kampagnenstart, Netzwerk,
  Schwierigkeit und das Einlesen einer Textdatei funktionieren.
* BIN: `examples/leaderlomania6000/out/leaderlomania-play-20261229-222938-311402Z.bin`
  (SHA-256 `602059f7d7f2aec8ff59eb38ab78fd0c53186558cb10cf4ee46f99c729b63232`).
* Regeltest und 18 Cart-Tests im Modell bestanden; Startfeldwahl am Gerät noch
  nicht geprüft.
* Neu: `play/place.c` (Bank 1).
* Freie Bytes: gemeinsam 173, Bänke 0–3: 86, 498, 936, 1829; RAM 203.
