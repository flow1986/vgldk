# Leaderlomania: Touch-Bedienung vollständig geprüft

## Gespräch

Ältere Beiträge zum Browserport sind teilweise in früheren Sicherungen
festgehalten. Für diese Prüfung sind folgende Nutzeranfragen zugänglich:

> ist das ganze spiel jetzt per touch bedienbar? oder haben wir noch was vergessen?

> alle dien änderungen beziehen sich aber nur auf die webversion? die orginal 6000er cart lassen wir so wie sie ist

## Fortsetzungsstand

Die Touch-Bedienung deckt auch die zuvor noch tastaturgebundenen Aktionen
Cursor-/Spieltempo (`C`/`G`), Truppennamen (`N`) und Neustart (`O`) ab.
Kampagnen- und Editorwerte besitzen sichtbare Touch-Plus-/Minuszeichen. Im
Rohstoffbildschirm stehen die Arbeiter-Plus-/Minuszeichen direkt in den
belegbaren Zeilen; `(ESC)` und `(O)` sind am unteren Rand antippbar. ESC sitzt
normalerweise rechts und weicht bei einer kollidierenden Statusmeldung nach links aus.
Der Neustart verlangt eine Bestätigung.

Alle Änderungen der nativen Spielquellen sind durch `__EMSCRIPTEN__` auf die
Webversion begrenzt. Es wurde keine neue 27C512-BIN erzeugt. Der
Cart-Regressionslauf mit den 22 Modelltests und Regeltests bestand. Acht
Chromium-Browserintegrationstests bestanden, darunter Touch-Navigation,
Zuweisungen, Editorwerte, Anzeigeoptionen, ESC und Neustart.
