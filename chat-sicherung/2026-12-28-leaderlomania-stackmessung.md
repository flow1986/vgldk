# Leaderlomania – Stack-Mess-Cart und Fortsetzungsstand

Stand unmittelbar vor dem Push vom 28.12.2026. Diese Datei ergänzt die
[vorherige Sicherung](2026-12-28-leaderlomania-geraetetest.md), ohne sie zu
überschreiben. Der Verlauf aus dem gelöschten Codespace ist nicht vollständig
zugänglich; Teile des älteren Gesprächs liegen nur als Zusammenfassung vor.
Fehlende Gesprächsteile werden nicht erfunden.

## Fortsetzungsstand

* Der Nutzer hat die normale Grafik-/Bedienungscart als auf dem GL6000SL
  lauffähig und flackerfrei bestätigt. Die neue Messversion selbst ist noch
  **nicht auf Hardware getestet**.
* Die neue
  [27C512-Mess-Cart](../examples/leaderlomania6000/out/leaderlomania-stack-20261228-105004-677482Z.bin)
  ist 65.536 Bytes groß; SHA-256:
  `af2bcfca7ddde9ff52c8207c082db3e2325fe124bbc0766449a81625d8183143`.
  Die [Anleitung](../examples/leaderlomania6000/README.md#ram--und-stack-mess-cart)
  beschreibt Vorbereitung, Gerätetest ohne Sprache, optional getrennten
  Sprachtest, Messanzeige und Grenzen.
* `D` öffnet oder schließt den Messbildschirm, `OFF` schaltet aus. Beim
  Öffnen wird eine laufende Sprachprobe gestoppt. Der Stackbereich wird
  nur beim Neustart neu markiert; `R` setzt lediglich den Demo-Zähler zurück.
* Die Messversion reserviert 768 Bytes in `_DATA` für den nach unten
  wachsenden Stack. Diese BIN nutzt `C015–C314`, der anfängliche
  Stackpointer ist `C315`. Insgesamt umfasst `_DATA` 990 Bytes einschließlich
  der Stackreservierung. Die normale Cart hat 222 Bytes `_DATA` und einen
  Stackstart bei `D000`.
* `STACK SPUR AB` ist nur die beobachtete tiefste veränderte Markierung.
  Stackplätze ohne Schreibzugriff, zufällig gleiches Muster, früheste
  Startaktivität und sonstige Firmwarebelegung können fehlen. Ein nicht
  ausgelöster Grenzindikator garantiert keine sichere Reserve. Die echten
  Interrupt-/NMI-Abläufe und das elektrische Verhalten bleiben ungeprüft.
* Der Build `make -C examples/leaderlomania6000 stack-cart` erzeugt eine
  zeitgestempelte 64-KiB-BIN und behält die drei neuesten Mess-BINs separat
  von den drei neuesten normalen Test-BINs. Die Diagnose bestand sechs
  gezielte Z80-Modelltests, darunter synthetische NMI und Demo-/Audiopfade;
  die 27 bestehenden Tests bestanden jeweils mit beiden Varianten. Die
  normale Variante blieb bytegleich zur zuletzt gerätegetesteten BIN.
* Vor dem nächsten Gerätest Gerätedaten und OneROM-Inhalt sichern. Der Nutzer
  soll die Messanzeige vor `OFF` fotografieren und Werte ohne und, falls
  sicherheitsbedingt vertretbar, mit Sprache getrennt zurückmelden.

## Zugänglicher Gesprächsverlauf seit der vorherigen Sicherung

### Assistent

Gerätetest und geplante RAM-/Stack-Messung dokumentiert, Gespräch gesichert und nach `master` gepusht. Commit: `9ada604`.

### Nutzer

baue jetzt die mess-cart schreib mir ne anleitung dazu und pushe dann alles

### Assistent

Ich prüfe zuerst das RAM-Layout und den bestehenden Cart-Start, damit die Messung keine unbekannten Bereiche überschreibt. Danach baue und teste ich die Messversion samt Anleitung.

Die Messversion reserviert einen eigenen Stackbereich innerhalb des gelinkten Programm-RAMs und markiert nur diesen Bereich. Sie bleibt eine Instrumentierung der Demo; der Messwert ist daher kein garantierter Worst Case und muss später auf dem Gerät geprüft werden.

Die Mess-Cart ist gebaut und besteht die Modelltests einschließlich eines simulierten NMI-Stackzugriffs. Ich ergänze jetzt die konkrete Anleitung und kennzeichne die Grenzen der Messung sowie die noch ausstehende Geräteprüfung.

Die Modelltests sind erfolgreich; die normale Cart bleibt bytegleich zur gerätegetesteten Version. Ich sichere jetzt den Gesprächsstand und pushe Mess-Cart, Anleitung und Tests.
