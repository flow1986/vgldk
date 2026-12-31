# Leaderlomania: BASIC-Bank zur Messcart ergänzen

## Gespräch und Fortsetzungsstand

Der ältere Verlauf ist nur teilweise und zusammengefasst zugänglich; frühere
Sicherungen bleiben unverändert. Die RAM-Messcart und der Spielplan wurden in
`2026-12-31-leaderlomania-plan.md` und
`2026-12-31-leaderlomania-ram-messcart.md` gesichert und zuletzt mit Commit
`d3cdd3e` gepusht.

Nutzer:

> was denkst du wieviel ram wir finden können? bzw wieviel wir brauchen? auch auf Hinblick auf spatere netzwerk implementieren?

Die Antwort schätzte 1–2 KiB zusätzliche Reserve als Planungsziel, nicht als
nachgewiesenen Bedarf. Bisher sind 193 Byte laut normalem Linker-Build frei;
1.096 Byte hinter dem Bildpuffer sind weitere, noch nicht als sicher
bestätigte Kandidaten. Kompakte Rohstoffspeicherung und die Auslagerung von
Netzwerkarbeit auf einen ESP könnten den Bedarf senken.

Nutzer:

> wiewielram kann die aktuelle testcart iberhaupt finden? is die so programmiert das sie alles mogliche tam findet?

Die bisherige Messcart prüfte nur 1.096 Bytes der aktiven Bank und die
Stackspur, nicht sämtliche Bänke. Ergebnisse belegen keine universell freie
Speichergröße.

Nutzer:

> was ist mit der basic ram bank? konnten wir die nehmen und fas komplett fahin auslagern?

Bankauswahl 2 stellt ein 8-KiB-Fenster bereit; die frühere BASIC-Injektion
wurde teilweise am echten Gerät erprobt. Eine Nutzung für Spielzustand und
Puffer könnte möglich sein, ist aber nicht bewiesen. Beim Umschalten müssen
Stack, aktives Spiel, Editor und Firmware berücksichtigt werden. Ein
BASIC-Programm kann überschrieben werden; auch die normale Spielcart kann
Bank 2 bei passender Startbelegung bereits als Arbeitsspeicher verwenden.

Nutzer:

> fas basic programme verloren gehen ist zu vernachlassigen. kannst du die aktuelle zestcart umbauen. das sie das zusätzlich pruft?

> pushe fann wenn du fertig bist und schreib mir ne Anleitung fazu

Die Messcart fragt jetzt getrennt nach der bisherigen 1.096-Byte-Probe und
dem destruktiven BASIC-Bank-Test. Der zweite Test schreibt ein Muster in
`C000–DFFF` der Bank 2 und vergleicht vor jedem Schreiben die gleiche
Adresse in aktiver Bank und Editorbank. Ein direkter Konflikt oder
Schreibfehler bricht ab; partielle Spiegelungen und Firmware-/NMI-Zugriffe
können dennoch Schäden verursachen. Die gemessenen Werte sind keine Garantie
für unabhängigen oder sicher nutzbaren RAM. Die vollständige Anleitung und
der neue BIN-Link stehen im Leaderlomania-README. Ein Hardwaretest und seine
Ergebnisse stehen noch aus.
