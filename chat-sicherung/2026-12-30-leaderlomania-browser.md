# Leaderlomania: Browserfassung

## Gespräch

Der ältere Verlauf ist nur teilweise als Zusammenfassung zugänglich und liegt
zum Teil in früheren Sicherungen; fehlende Beiträge werden nicht ergänzt.

Nutzer:

> wie aufwendig wäre es für dich das spiel so wie es ist als html spiel oder so nachzubauen? also kein mame sondern ne html. mit sprachausgabe

> maus unterstütung egal, hast du noch die original thorsten wavs?

> kann ein browser die komprimierten datein abspielen? ohne viel aufwand?

> dann bau jetzt noch im leaderlomania die html version. keine maus, muss nicht schön sein. soll eigentlich genauso aussehn wie das orginal am 6000er und sich genauso spielen. mach das mit den lpc decoder. verständlichkeit egal, wie gesagt so nah am 6000er wie mit wenig aufwand möglich

## Fortsetzungsstand

Unter `examples/leaderlomania6000/web/` liegt eine Browserfassung mit derselben
C-Spiellogik, KI und denselben Zeichenfunktionen wie die Cart. Emscripten
erzeugt WebAssembly; es wird kein Z80 emuliert. Die eigenständige
`leaderlomania.html` enthält Spiel und die mit Python Wizard aus den LPC-Daten
der Cart dekodierten Sprachproben. Das Zeitverhalten ist angenähert.
Tastatur, Editorinseln und die Kampagnenspeicherung werden unterstützt; der
Speicher liegt im jeweiligen Browser. Bedienung und Build stehen in der
Leaderlomania-README.

Sieben Chromium-Integrationstests prüfen unter anderem pixelgleiche Menüs
(ausgenommen die Versionsanzeige), Forschung, Bewegung, Sprachwiedergabe,
Editor, Speicherung und Speicherfehler. Der bestehende Cart-Regeltest und
22 Z80-Modelltests bestehen ebenfalls. Es wurde keine neue Cart-BIN erzeugt.
Weitere Browser und längere vollständige Partien sind noch nicht überprüft.
