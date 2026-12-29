# Leaderlomania: Speichertest im Dokument der Textverarbeitung

Sicherung des zugänglichen Verlaufs; ältere Teile stehen in den früheren
Dateien dieses Ordners. Antworten sind sinngemäß zusammengefasst.

## Verlauf

**Nutzer:** „sehr gut. läuft!
den bildschirm mit dem startfeld können wir für die kampagne wiederverwenden
(die zufallsfunktion auch) da hat man ja pro epoche 3 inseln und mann muss
personen und startfeld auswählen.

traust du dir zu jetzt vollautomatisch die kampagnen zu bauen, oder sollen wir
da erst noch einen speicher und lesetest für die editor datei machen?

irgendiwe in der form: man wählt kampagne im menu, dann legt er
demospeicherdaten an (und überschreibt dabei nicht die editorinseln). dann mach
ich power cycle und wir schauen ob er die demospeicherdaten lesen knn und die
inseln vom editor auch noch da sind?“

**Assistent:** Erst der Speichertest empfohlen und eingebaut; danach die
Kampagne.

## Stand für die Fortsetzung

* Startfeldwahl im Editor läuft laut Nutzer am Gerät.
* BIN: `examples/leaderlomania6000/out/leaderlomania-play-20261229-223807-920397Z.bin`
  (SHA-256 `47dd265e2c44fc205826ae4398ac25229af58880e0abd927e32691bfa2731926`).
* Regeltest und 20 Cart-Tests im Modell bestanden; Speichern am Gerät noch
  nicht geprüft.
* Speichern: fester Block `SPIELSTAND … ENDE` hinter dem Text, Endzeiger
  `C006` zuletzt, höchstens bis `DC08`.
* Kampagne danach: Startfeldbildschirm und Zufallsreihenfolge aus
  `play/place.c` wiederverwenden; pro Epoche 3 Inseln, Leute und Startfeld
  wählen (Regeln in `REGELN.md`, Abschnitt 9).
* Freie Bytes: gemeinsam 161, Bänke 0–3: 86, 498, 608, 872; RAM 201. Für die
  Kampagne mit 24 Inseln wird der Platz knapp.
