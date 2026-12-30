# Leaderlomania: Projektordner aufräumen

## Gespräch

Der ältere Verlauf ist zum Teil nur zusammengefasst zugänglich; frühere
Sicherungen bleiben bestehen. Seit der Touch-Überarbeitung fragte der Nutzer
nach einer geeigneten itch.io-Fenstergröße. Empfohlen wurden 1000 × 700 px.
Danach wurde besprochen, welche Aktionen per Touch erreichbar sind.

Nutzer:

> wenn du einfach ein kleines plus und mins hinter jede rohstoffzeile machst?
> und irgendwo am bildschirm wo platz ist noch ein (esc)
>
> dann ist alles im ingame bildschirm und muss nicht extern gedrückt werden

> ist das ganze spiel jetzt per touch bedienbar? oder haben wir noch was vergessen?

> alle dien änderungen beziehen sich aber nur auf die webversion? die orginal 6000er cart lassen wir so wie sie ist

> kannst du im ordner leaderlomania etwas aufräumen? (also nicht unbedingt löschen, aber z.b umsortieren, alles nicht mehr benötigte an bins und test sachen usw in nen unterordner old oder dev_process oder so)
> einfach das es übersichtlicher wird

> pushe wenn du fertig bist

## Fortsetzungsstand

Die aktuelle Spiel-Cart und die drei neuesten Spiel-BINs verbleiben in `out/`,
die Browserfassung in `web/` und die aktuelle Spiellogik in `play/`.
Ältere Test-Carts und ihre Prototyp-Quellen liegen unter `dev_process/`.
Symbolische Links unter den bisherigen BIN-Pfaden erhalten Verweise aus
älteren Sicherungen. Build- und Testziele wurden an die Quellen im Archiv
angepasst; es wurden keine BINs gelöscht oder neu gebaut. Die aktuellen und
historischen Cart-Prüfziele sowie die Browser-Tests wurden nach einem
erzwungenen Neubau erfolgreich ausgeführt. Die archivierten versionierten
BINs und ihre bisherigen Pfade wurden byteweise gegen Git geprüft.
