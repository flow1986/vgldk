# Alarmstufe Rot: Cyber-Abwehr im Dorf

Eigenständiges Offline-Spiel für den **Genius Leader 6000SL** und ein
**27C512-kompatibles 64-KiB-Cartridge-Image**, nach dem bereitgestellten
Rallye-Konzept. Vier Kinder können unabhängig voneinander mit je einem
Gerät spielen oder sich ein Gerät teilen; es gibt keine Geräteverbindung.
Kein ESP, WLAN, Drucker oder Computer ist während des Spiels erforderlich.

**Status:** Z80-Modelltests bestanden; Start, Spielgeschwindigkeit, LCD und
Tastatur sind mit diesem Image noch nicht auf echter Hardware bestätigt.
Vor einer Veranstaltung alle Spiele und die Zeitsteuerung mit den vorgesehenen
Geräten ausprobieren. Ton ist nicht aktiviert.

## Flashen

1. Vorhandenen OneROM-Inhalt sowie wichtige Daten im 6000SL sichern.
   Bereits ein Cartridge-Start benutzt den Arbeits- und Bildschirm-RAM.
2. Gerät ausschalten; Cartridge nicht unter Spannung einsetzen oder wechseln.
3. OneROM auf **27C512** einstellen und die vollständige 65.536-Byte-Datei
   `out/cyber-rally-64k-20261212-102740-387532Z.bin` als ROM-Inhalt laden.
   Dies ist keine OneROM-Firmware.
4. Cartridge einsetzen und starten. Sie nutzt ausschließlich die erste
   16-KiB-Bank; der Rest des Images ist mit `FF` aufgefüllt.

SHA-256: `901bf1e53bb1da416f0c14f6bde2cea58e23ba0f910572dcc2194b6060986da9`

## Bedienung

Nach dem Intro **Enter** drücken und die Login-Folge lösen. Befehle mit
Enter abschließen; Kleinbuchstaben werden automatisch großgeschrieben,
Backspace löscht das letzte Zeichen. Hilfe verrät keine Stationswörter.

| Befehl | Funktion |
|---|---|
| `HELP` | Systembefehle anzeigen |
| `CLEAR` | Anzeige leeren und zum Terminal zurück |
| `LOAD` | Gefundene und gelöste Sektoren anzeigen |
| `SAVE` | Sechsstelligen Wiederherstellungscode anzeigen |
| `RESTORE` | Notierten Code eingeben und Spielstand wiederherstellen |
| Stationswort | Zugehöriges Spiel starten oder Hinweis erneut anzeigen |
| `MASTER` | Finale starten, sobald die vier Pflichtsektoren gelöst sind |

`[??]` bezeichnet einen noch unbekannten Sektor, `[..]` einen gefundenen,
aber noch nicht gelösten, `[OK]` einen gelösten Sektor. Die Liste enthält
auch die drei alternativen Sektoren, selbst wenn diese nicht auf der
gewählten Route liegen.

**Wichtig: `SAVE` erzeugt einen Code zum Aufschreiben, keinen dauerhaften
Speicher im Gerät.** Das ROM ist nicht beschreibbar, und der Erhalt des
internen RAM nach Ausschalten oder Batteriewechsel ist nicht garantiert.
Nach jedem Erfolg `SAVE` aufrufen und den Code notieren oder fotografieren.
Nach Neustart beim Login `RESTORE` eingeben, oder nach dem Login am Terminal.
Ein ungültiger Code wird abgelehnt und verändert den Spielstand nicht.
Jedes Gerät hat seinen eigenen Spielstand; Codes lassen sich bei Bedarf
zwischen Geräten übertragen. Ohne Code ist der Fortschritt nach Neustart
verloren.

In den Spielen steuern die **Pfeiltasten**; für weitere Schritte Taste
loslassen und erneut drücken. **ESC** bricht ein Spiel ab, ohne es als
gelöst zu markieren. Danach kann das Stationswort erneut eingegeben werden.
In allen Eingabeschleifen schaltet **OFF** aus – vorher `SAVE` verwenden.

## Spielleitung – Lösung und Stationswörter

**Spoiler:** Login-Folge `A1 B2 C?` → `3` oder `C3`.
Die Standardroute führt über die ersten vier Stationen:

| Ort / Wort | Spiel und Ziel | Nächster Hinweis |
|---|---|---|
| Strom-Station: `STROMKASTEN` | Grid-Snake: mit Pfeilen 5 `*` einsammeln; Rand und eigener Körper `X` bedeuten Kurzschluss. `@` ist der Kopf. | Bushaltestelle |
| Verkehrs-Station: `BUSHALTE` | Frogger: `@` mit den Pfeilen nach oben über die bewegten Busse `#` führen. Buskontakt bedeutet Neustart. | Spielplatz |
| Funk-Station: `FUNKTURM` | Frequenz-Hack: den angezeigten Buchstaben drücken, wenn er zwischen den beiden `|` in der Mitte steht; vier Treffer. Falsche Eingabe startet die Station neu. | Kühlstation |
| Kühl-Station: `KUEHLUNG` | Druck mit Hoch/Runter in zehn Runden möglichst zwischen 4 und 6 halten; mindestens acht Runden müssen passen. Der Wert driftet abwechselnd. | Zentrale |

Alternativ kann für die vierte Pflichtstation **eine** dieser Stationen
gespielt werden: `ARCHIV` (Pfeilfolgen merken), `DATENBANK` (mit Rechts
weitergehen, mit Hoch warten und aktive Laser `#` meiden) oder `WALDRAND`
(Signal auf einem 8×4-Raster per KALT/WARM/HEISS finden). Wenn eine
Alternative die Kühlstation ersetzt, den im Spiel angezeigten Hinweis
nach `FUNKTURM` in `hints` in `rally.c` passend ändern und neu bauen;
die Standardfassung verweist ausdrücklich zur Kühlstation.

Für `MASTER` müssen `STROMKASTEN`, `BUSHALTE`, `FUNKTURM` und mindestens
eine der vier möglichen vierten Stationen gelöst sein. Im Finale dreimal
einem Angriff mit der Gegenrichtung ausweichen und die angezeigten
Abwehrwörter tippen. Bei Erfolg erscheint der **Tresor-Code `4826`**.
Zum Ändern `TREASURE_CODE` in `rally.c` anpassen, neu bauen und alle
Spielgeräte mit derselben Fassung flashen.

### Sichere Vorbereitung und Regenvariante

Stationskarten mit den jeweiligen Wörtern vorbereiten und mit Erlaubnis an
sicheren, ebenerdig erreichbaren Orten platzieren. Keine Schaltkästen oder
Anlagen öffnen oder berühren, keine Straßenüberquerung als Spielaufgabe,
kein Klettern und keine Suche am oder im Wasser. Kinder beaufsichtigen,
Route und Wetter vorher prüfen. Für Regen dieselben Karten in sicheren
Räumen verteilen; die Software bleibt unverändert.

## Bauen und prüfen

Benötigt: SDCC mit `sdasz80`, Make und Python 3 mit dem im Repository für
Z80-Modelltests verwendeten `z80`-Modul.

```sh
make -C examples/cyber_rally_gl6000sl check
make -C examples/cyber_rally_gl6000sl cart
```

`check` prüft Linker-Layout und Cartridge-Start sowie Missions-, Tastatur-,
Finale- und SAVE/RESTORE-Pfade im Modell. `cart` wiederholt diese Tests und
erzeugt eine neue BIN mit UTC-Buildzeitstempel. Das Modell ersetzt keinen
Test des echten 6000SL; insbesondere die Zeitsteuerung ist CPU- und
hardwareabhängig. Nur die erste Bank enthält Programmcode.
