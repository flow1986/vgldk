# Chat-Sicherung: Test-Cart für das Cart-Fenster 0x4000 (29.12.2026)

Fortsetzung von `2026-12-29-leaderlomania-kampagne.md`.

## Verlauf

**Nutzer:** „wenn die ki pro insel 34 leute einsetzt wird das im späteren spiel
nicht unbalanced, weil ich wenn ich am anfang mit weniger leuten auskomme
später mehr habe?
der rest hört sich gut an
mir ist noch ne idee gekommen: es gibt doch noch die ram bank in der das orginal
basic speichert. da ich das orginal basic nicht brauche, wäre das ne
möglichkeit noch speicherplatz dazu zu gewinnen? wenn teile des spiels die
gerade in allen 4 rom banken sind dahin ausgelagert wird?“

**Assistent:** Ja, Sparen macht späte Inseln zu leicht. Vorschlag: KI je Epoche
30, 33, … 51 Leute, eigener Einsatz höchstens das Doppelte eines Gegners.
Das BASIC-RAM bringt direkt wenig, weil sein Inhalt erst aus der Cart kommen
muss. Besser: den viermal vorhandenen gemeinsamen Code nur einmal ablegen und
über das Fenster `0x4000` (Port `0x51`) einblenden; am Gerät unerprobt.

**Nutzer:** „ich sehe deine antwort nicht“ (Antwort wiederholt)

**Nutzer:** „ja, mach die testcart, die balance noch nicht, die machen wir
später.“

**Assistent:** Test-Cart gebaut (`window/`, Ziel `make window-cart`).

## Stand für die Fortsetzung

* BIN: `examples/leaderlomania6000/out/leaderlomania-window-20261229-232541-007108Z.bin`
  (SHA-256 `8ec619ca941125a5a23ac60e378740e216b753c9643f4602ecf03bc672c9f9cc`).
* 4 Modelltests bestanden; **Gerätetest steht aus**. Das Modell folgt dem
  MAME-Treiber (`0x55` Bit 1 = Cart im Fenster `0x4000`).
* Offene Risiken am Gerät: Lesbarkeit von Port `0x55`, Fenster `0x4000`,
  Sprachausgabe (Firmware-Interrupt) bei umgeschaltetem Fenster.
* Nach bestandenem Test: Spiel auf eine Kopie des gemeinsamen Codes umbauen.
* Balance (oben) ist zurückgestellt, nicht umgesetzt.
* Kampagne ist am Gerät noch nicht rückgemeldet.
