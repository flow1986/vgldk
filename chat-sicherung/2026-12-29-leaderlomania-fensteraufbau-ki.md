# Leaderlomania: Fensteraufbau im Spiel, KI-Stärke in der Kampagne

## Nutzer

> 33 durchläufe ohne fehler, sprache passt auch. fehler steht auf 0, seite 0-3 steht jeweils ok

## Stand dazu

Fenster-Testcart am Gerät bestanden. Daraufhin Umbau des Spiels begonnen:
gemeinsamer Code und Sprachproben nur noch in Seite 0, fest im Fenster
`4000`; Bankcode in den Seiten 1–3.

## Nutzer (während des Umbaus)

> kannst du gleich bei den ki leuten pro insel ein bisschen optimieren? ich dahte an sowas in der richtung: er schaut wieviele leute ich nehme und nimmt dann in etwa gleich viele? oder ist das zu simpel gedacht?
> wie macht das orginal das?

## Ergebnis

* Gigalomania (Quelltext `gamestate.cpp`, `createSectors`): jede KI bekommt je
  Insel fest 20 + 5 × Epochennummer, unabhängig vom Spieler. Für das
  Amiga-Original wurde das nicht geprüft.
* Reines Spiegeln verworfen: wenig Einsatz gäbe auch wenig KI, Sparen wäre
  ohne Risiko.
* Umgesetzt (Kampagne): Grundzahl 20 + 5 × (Epoche − 1), plus die Hälfte des
  Spielereinsatzes darüber. Editor unverändert (KI = Spieler).
* Speicheraufbau umgestellt; frei: gemeinsam 6234, Bänke 1–3: 3696, 6228,
  5753 Bytes.
* Cart: `leaderlomania-play-20261229-233612-065687Z.bin`, SHA-256
  `dd4ff2270c15268662f772613f4717906fd92dca2d221181aa0a42da1e4c77bb`.
* Regeltest und 21 Cart-Tests im Modell bestanden.

## Offen

* Gerätetest der neuen Spielcart (Menü, Editorinseln, Kampagne mit Speichern
  und Aus-/Einschalten, Sprache, OFF-Taste).
* Balance der Kampagne insgesamt.
