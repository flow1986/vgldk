# Leaderlomania: Touchbedienung

## Gespräch

Ältere Beiträge zum Browserport sind teilweise in früheren Sicherungen
festgehalten. Für diese Änderung ist folgende aktuelle Nutzeranfrage zugänglich:

> funktioniert,
> kannst du es noch so umbauen ohne viel im UI zu ändern das es am handy mit touch steuerung geht?
>
> die meisten menutasten und elemte sind ja klickbar. einzig bei rohstoffzuweisung brauchen wir vielleicht irgendwo ein kleines plus und minus um die markeirten rohstoffe einzustellen.
> schau ob sonst noch was umgestellt werden muss für touch.
> pushe wenn du fertig bist

## Fortsetzungsstand

Die Browserfassung verarbeitet Antippen auf dem Spielbildschirm als Klick auf
Menüs, Aktionsflächen und Karte. Startfelder können direkt ausgewählt werden.
Für Touchgeräte gibt es Plus/Minus sowie Zurück; der Editor hat zusätzlich
eine Schaltfläche zum Übernehmen des Textes ohne Tastenkombination.

Die eigenständige HTML-Datei und die Dokumentation wurden aktualisiert. Acht
Chromium-Browserintegrationstests bestanden, einschließlich einer mobilen
Touch-Ansicht und Ressourcenzuweisung. Der Cart-Regressionslauf mit den 22
Z80-Modelltests und den Regeltests bestand ebenfalls.
