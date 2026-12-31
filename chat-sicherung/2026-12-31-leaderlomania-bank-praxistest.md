# Leaderlomania: BASIC-Bank-Praxistest

## Zugänglicher Gesprächsstand

Der ältere Verlauf ist nur teilweise und zusammengefasst zugänglich. Die
vorherigen Sicherungen bleiben unverändert; fehlende Gesprächsteile lassen
sich nicht wortgetreu rekonstruieren.

Nach dem Push der ersten BASIC-Bank-Messcart fragte der Nutzer sinngemäß, ob
die bestehende Messcart ausreichend zeigt, ob die zusätzlichen Bereiche für
Spielvariablen taugen. Antwort: nur teilweise; die Cart prüft Testmuster,
verwendet Bank 2 aber nicht als laufenden Variablenspeicher.

Nutzer:

> gemcht:
> direkt im spiel kurz vor gewinnen:
> 0117 stackspeicher
> 1096/1096 gleich
> 8192/8192 gleich
>
> zu beginn der nächsten parteie die gleichen werte bei 1096 und 8192

Die Werte sind ein gutes Zeichen, aber kein Beweis für alle Betriebsfälle.
Die 117 Byte sind eine beobachtete Stack-Schreibspur innerhalb der
768-Byte-Reserve, kein garantierter Höchstwert.

Nutzer:

> wie geht der praxistest?

Vorgeschlagen wurde eine neue Cart, die Bank 2 während einer Partie
fortlaufend beschreibt und prüft, Zugriffe und Fehler meldet und zusammen
mit Spiel, Sprache und Speichern ausprobiert wird.

Nutzer:

> ja mach die testcart, dann hätten wir 2 ram banken für variablen speicher und eine rambank für persitenten speicher. was ist mit der 4 bank?
>
> pushe dann die testcart und schreib mir was ich machen muss

## Umsetzung und Fortsetzung

Die RAM-Messcart testet Bank 2 nach gesonderter Bestätigung beim normalen
Spielbetrieb: alle 16 Hauptschleifendurchläufe liest, verändert und prüft
sie ein Testbyte, fortlaufend über `C000–DFFF`. Bei Fehler erscheint die
Diagnose automatisch und erlaubt kein Weiterspielen. `Q` zeigt weiterhin die
Stackspur, den Testbereich hinter dem Bildpuffer, den Zustand der BASIC-Bank
und den Zähler erfolgreicher Testzyklen. Der Zähler sättigt bei 65535.
Dies sind Testdaten, noch keine ausgelagerten echten Spielvariablen.

Die neue 27C512-BIN ist
`examples/leaderlomania6000/out/leaderlomania-ram-diag-20261231-154627-124582Z.bin`,
SHA-256 `7774dd0a4aee3ea76bea3d8988b031f8648a73f0447c72f66986237a7d8411cd`.
Z80-Modelltests prüfen unter anderem eine vollständige Runde über die Bank,
einen weiteren Durchlauf, fehlerhafte Lese-/Schreibzugriffe und die Rückkehr
zur aktiven Bank. Ein echter Gerätetest der neuen BIN steht noch aus. Die
ausführliche Testanleitung und Datenverlustwarnungen stehen im
Leaderlomania-README.

Vier Bankauswahlwerte 0 bis 3 sind bekannt. Bank 3 dient dem Editor und den
Spielständen, Bank 2 wird hier erprobt, und die Cart startet je nach
Ausgangszustand mit Bank 0 oder 1 als aktiver Arbeitsbank. Bei einem früheren
Gerätetest änderte sich Bank 0 im normalen Gerätemenü stark. Die übrige Bank
ist daher nicht automatisch frei; physische Unabhängigkeit, vollständige
Nutzbarkeit und dauerhafte Speicherung sind nicht allgemein bewiesen.

Vor dem Test wichtige Gerätedaten extern sichern: BASIC wird überschrieben,
auch Editor- und andere Daten können beschädigt werden. Die neuen
Leaderlomania-Spielregeln aus dem früheren Plan sind weiterhin nicht
implementiert.
