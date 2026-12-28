# Leaderlomania – Gerätetest und nächster Schritt

Stand unmittelbar vor dem Push vom 28.12.2026. Diese Datei ergänzt die
[vorherige Sicherung](2026-12-28-leaderlomania-trennlinien.md), ohne sie zu
überschreiben. Der Verlauf aus dem gelöschten Codespace ist nicht vollständig
zugänglich. Teile des laufenden Gesprächs liegen nur als Zusammenfassung vor;
fehlende Assistentenantworten werden nicht als wörtliches Zitat ausgegeben.

## Fortsetzungsstand

* Der Nutzer bestätigt für die aktuelle
  [Testcart](../examples/leaderlomania6000/out/leaderlomania-test-20261228-002938-148688Z.bin),
  dass sie am GL6000SL läuft und nicht flackert. Die Angabe in der vorherigen
  Sicherung, der Gerätetest stehe noch aus, ist damit überholt.
* Die Cart ist weiterhin eine Grafik-/Bedienungsdemo, kein vollständiges
  Spiel. Die Rückmeldung bestätigt nicht automatisch jede Funktion oder die
  elektrische Sicherheit der Sprachausgabe.
* Die Cart enthält 65.536 Bytes; SHA-256:
  `aeaab9b6bd57d7f1690849b84995be501a534fb929ffc219577988f8c34e2c35`.
  Der letzte Build bestand laut damaligem Ergebnis mit 27 Z80-Modelltests.
* Die Linkerkarte weist 222 Bytes `_DATA` ab `0xC000` und 11.212 Bytes
  `_CODE` ab `0x8020` aus. Bis `0xC000` bleiben in der ersten 16-KiB-Bank
  5.140 Bytes; drei weitere 16-KiB-Banken sind leer und benötigen
  Bankwechsel. Der Startcode setzt den Stack auf `0xD000`.
* Die tatsächliche maximale RAM-/Stack-Nutzung einschließlich Firmware,
  Interrupts und Sprach-NMI ist offen. Der Nutzer möchte die Messung erst
  beim nächsten Mal angehen. Vorher RAM-Bereiche und Messmethode sorgfältig
  prüfen; Testmuster nicht in unbestätigte Bereiche schreiben.
* Weitere Hinweise zum geplanten Gerätetest und zur Sprachsicherheit stehen
  in der [Projektanleitung](../examples/leaderlomania6000/README.md).

## Zugänglicher Gesprächsverlauf seit der vorherigen Sicherung

### Nutzer

wieviel platz haben wir jetzt noch auf der cart?

### Assistent – zusammengefasst

In der ersten Bank bleiben 5.140 Bytes; drei weitere 16-KiB-Banken sind
leer, benötigen aber Bankwechsel.

### Nutzer

dann haben wir jetzt punkt 1 der machbarkeitstest ageschlossen?

### Assistent – zusammengefasst

Fast: Der Gerätetest und eine belastbare RAM-/Stack-Messung fehlten noch.

### Nutzer

cart spielt am gerät, flackert nicht. was mss ich für die ram messung inlusve stack machen?

### Assistent

Super, der Gerätetest bestätigt also: **Die Cart läuft flackerfrei.**

Für die RAM-/Stack-Messung brauchst du eine spezielle Mess-Cart; die aktuelle zeigt diese Werte noch nicht an. Ich kann sie bauen. Damit würdest du dann Menüs, Cursor und Funktionen durchprobieren und mir die angezeigten Werte mitteilen – **vor OFF**, weil das Gerät dabei ausgeht.

Aktuell sind bereits **222 Bytes statische Daten** bekannt, zusätzlich zum Bildschirm-RAM. Der maximale Stack-Verbrauch ist noch nicht gemessen; auch Interrupts müssen berücksichtigt werden.

### Nutzer

ok, dass machen wir bei nächsten mal. dokumentiere noch fertig und puse
