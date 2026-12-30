# Leaderlomania: Touch-Bedienung im Spielbildschirm

## Gespräch

Der weitere Gesprächsverlauf zum Browserport ist in früheren Sicherungen
festgehalten. Für diese Änderung ist folgende aktuelle Anfrage zugänglich:

> wenn du einfach ein kleines plus und mins hinter jede rohstoffzeile machst?
> und irgendwo am bildschirm wo platz ist noch ein (esc)
>
> dann ist alles im ingame bildschirm und muss nicht extern gedrückt werden

## Fortsetzungsstand

Die Touch-Leiste außerhalb des Spiels ist entfernt. Auf dem Rohstoffbildschirm
haben belegbare Rohstoffzeilen jetzt direkt anwählbare Minus-/Pluszeichen; sie
ändern die Arbeiterzuweisung dieses Rohstoffs. Ein sichtbares `(ESC)` unten
rechts führt per Antippen zur Übersicht. Andere Spielaktionen bleiben über die
vorhandenen Bildschirmfelder antippbar.

Die eigenständige HTML-Datei und die Spielerhinweise wurden aktualisiert. Acht
Chromium-Browserintegrationstests bestanden; der Cart-Regressionslauf mit den
22 Z80-Modelltests und den Regeltests bestand ebenfalls.
