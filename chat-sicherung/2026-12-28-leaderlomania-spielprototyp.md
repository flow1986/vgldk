# Leaderlomania – erster spielbarer Prototyp

Stand unmittelbar vor dem Push vom 28.12.2026. Diese Datei ergänzt die
[vorherige Sicherung](2026-12-28-leaderlomania-stackmessung.md), ohne sie zu
überschreiben. Der Verlauf aus dem gelöschten Codespace ist nicht vollständig
zugänglich; Teile älterer Gespräche liegen nur als Zusammenfassung vor.
Fehlende Gesprächsteile werden nicht erfunden.

## Fortsetzungsstand

* Der Nutzer hat die ursprüngliche Grafikcart als auf dem Gerät lauffähig
  und flackerfrei bestätigt. Bei der späteren Stack-Mess-Cart meldete er
  nach vielen Eingaben einschließlich Sprache eine Stack-Schreibspur von
  74 Bytes. Eine frühere Angabe nach Sprache lautete 67 Bytes; ob zwischen
  diesen Messungen neu gestartet wurde, ist nicht geklärt. Beide Angaben
  sind Beobachtungen, keine garantierten Höchstwerte.
* Die neue
  [spielbare 27C512-Cart](../examples/leaderlomania6000/out/leaderlomania-game-20261228-111641-767531Z.bin)
  hat 65.536 Bytes und SHA-256
  `b9e15435b06f6fcc9c63abd8be250c0cf3ab2934f2d1a387a64eeb3524bd2976`.
  Sie ist noch **nicht am Gerät getestet**.
* Der Prototyp bietet eine Insel, Mensch gegen einfache KI, sektorale
  Bevölkerung, Rohstoffproduktion, Minen, drei Forschungs-/Truppentypen,
  Bewegung, automatische Kämpfe, Turmeroberung sowie Sieg/Niederlage.
  Es gibt Pause, drei Testgeschwindigkeiten, direkte Menüaktionen und die
  integrierte Stackanzeige `D`. Regeln und Einschränkungen stehen in der
  [Anleitung](../examples/leaderlomania6000/README.md).
* Keine vollständige Umsetzung des Vorbilds: keine Bündnisse, Gebäudeabwehr,
  getrennte Arbeiter, weiteren Gebäudetypen, Kampagne, Maus, Speichern oder
  Netzwerk. Truppentypen können nicht getrennt bewegt werden; KI und Balance
  sind vorläufig. Frühere Hinweise zur möglichen elektrischen Unsicherheit
  der Sprachproben gelten weiterhin; Kampfsounds starten nicht automatisch.
* Die Cart reserviert 768 Bytes für die Stackmessung und insgesamt 1.218 Bytes
  `_DATA`; `_CODE` umfasst 14.957 Bytes ab `8020`, bis `C000` bleiben
  1.395 Bytes. Die weitere Firmwarebelegung und der reale Stack-Höchstwert
  sind damit nicht nachgewiesen.
* Host-Regeltests prüfen unter anderem vollständige Partien, ungültige
  Aktionen, 99er-Grenzen, gleichzeitigen Kampf und Zufallsinvarianten.
  Zehn gezielte Spiel-Cart- und sechs Stacktests bestanden im Z80-Modell;
  ein Sieg wurde über die Spielbedienung durchgespielt, eine KI-Partie
  schrittweise gegen den Host verglichen. AddressSanitizer/UBSan bestanden.
  Die beiden älteren Varianten bestanden ihre bisherigen Modelltests und
  blieben bytegleich zu ihren zuvor veröffentlichten BINs.
* Vor dem Gerätetest Daten und OneROM sichern. Der Nutzer kann die
  Spiel-Cart ausprobieren, mit `D` die Stackanzeige fotografieren und
  insbesondere Bedienbarkeit, Spielgeschwindigkeit, Flackern und Ausgang
  zurückmelden. Messwerte beweisen keinen Worst Case.

## Zugänglicher Gesprächsverlauf seit der vorherigen Sicherung

### Assistent

[Mess-Cart herunterladen](../examples/leaderlomania6000/out/leaderlomania-stack-20261228-105004-677482Z.bin) · [Anleitung](../examples/leaderlomania6000/README.md)

Vorher Gerätedaten sichern. Demo durchprobieren, **D** drücken und die Anzeige vor **OFF** fotografieren. Die Mess-Cart ist noch nicht am Gerät getestet.

Gepusht: `8e97a92`.

### Nutzer

stack spur ab 0074 byte

### Assistent

Das sind **74 Bytes beobachtete Stack-Schreibspur**. Von den 768 markierten Bytes blieben rechnerisch 694 ohne tiefere Schreibspur – das ist aber **keine garantierte freie Reserve**.

Die Messung hängt davon ab, welche Aktionen und ob Sprache getestet wurden.

### Nutzer

nach sprache: stack spur ab 0067 byte

### Assistent

Nach Sprache wurden also 67 Bytes angezeigt. Zwischen den beiden Messungen ist ein Neustart wichtig: Ohne Neustart sollte die angezeigte Schreibspur normalerweise nicht kleiner werden.

Die Rückfrage nach einem Neustart blieb unbeantwortet. Anschließend wurde
erklärt, dass die Werte bei einem Neustart getrennte Messungen wären, ohne
Neustart ein niedrigerer Wert ungewöhnlich wäre und beide Werte keine
garantierten Maxima sind.

### Nutzer

hab alles mögliche gedrückt und sprache:
0074 byte

### Assistent

Gut: Nach vielen Eingaben **einschließlich Sprache** wurden 74 Bytes Schreibspur angezeigt. Das ist ein ermutigender Messwert, aber noch kein garantierter Höchstwert.

### Nutzer

reicht dir dass an messung? oder muss ich noch mehr machen?

### Assistent

Ja, **für diesen ersten Machbarkeitstest reicht das** – du musst jetzt nichts Weiteres messen. Danke!

Die 74 Bytes sind ein guter Anhaltspunkt für die aktuelle Demo, aber kein garantierter Höchstwert. Sobald echte Spielregeln und KI hinzukommen, messen wir RAM und Stack erneut.

### Nutzer

dann baue jetzt automatisch soweit du alleinen bauen kannst teste was geht, implementiere was geht usw und pushe am ende allesmit anleitung dazu

### Assistent

Ich nehme das als Auftrag für den nächsten eigenständig testbaren Entwicklungsschritt: eine vereinfachte spielbare Offline-Version statt weiterer reiner Demoanzeigen. Ich prüfe zuerst Speicherbudget und vorhandene Bedienung und teste anschließend Spielregeln und Cart so weit wie ohne Gerät möglich.

Das Regelmodell für Wirtschaft, Truppenbewegung, Kampf und einen einfachen Computergegner läuft bereits in Hosttests. Ich verbinde es jetzt mit der bestehenden Oberfläche; die bisherige Demo und Mess-Cart bleiben separate Varianten.

Eine vollständige Partie ist jetzt im Z80-Modell bis zum Sieg und eine zweite bis zur Niederlage durchgelaufen. Die neue Spiel-Cart enthält außerdem wieder die Stackanzeige; als Nächstes erstelle ich die BIN und eine Anleitung mit den vereinfachten Regeln.
