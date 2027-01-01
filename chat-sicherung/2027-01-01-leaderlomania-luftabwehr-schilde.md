# Leaderlomania: Luftabwehr und Schildwerte

## Zugänglicher Gesprächsstand

Der ältere Verlauf ist nur teilweise und zusammengefasst zugänglich. Die
vorherige Sicherung [Gebäude und Sound](2027-01-01-leaderlomania-gebaeude-und-sound.md)
bleibt unverändert; fehlende frühere Gesprächsteile sind nicht
rekonstruierbar.

Die Cart mit epochenabhängigen Gebäuden wurde mit Commit `3c43b88` auf
`master` gepusht. Anschließend wünschte der Nutzer:

> bei verteidigern brauchen wir auch die stärke anzeige.
> und ich glaube es wäre gut wenn wir noch 1-2 einheiten haben die neben den
> verteidigern auch luftgegner (alsoe die beiden flugzeuge, nicht die
> atomrakete) angreifen können? könnte man mit einem L neben der stärke
> kennzeichnen?
> und bei den schilden ne anzeige, wieviel die heilen.
> bitte noch bauen, komilieren, und pushen

Als vorhandene bewegliche Bodentruppen wurden Gatling (Epoche 6) und
Kampfpanzer/KPANZER (Epoche 8) gewählt. Sie bekämpfen beide Flugzeugtypen,
halten aber keine Atomraketen auf. `L` kennzeichnet Luftabwehr; bei einem
Verteidiger aus Epoche 6 bedeutet es nur Abwehr gegen Doppeldecker, ab
Epoche 7 zusätzlich gegen Düsenjäger. Flugzeuge tragen ebenfalls `L`, da sie
Luftgegner bekämpfen können. Bodenbewegung der beiden Bodentruppen bleibt
unverändert.

## Fortsetzungsstand

* Forschung, Fertigung und Baupläne zeigen Stärke oder Schildreparaturwert.
  Das Verteidigungsmenü zeigt die Stärke des ausgewählten Verteidigers. Das
  Reparaturmenü zeigt die Werte der drei möglichen Schild-Epochen; repariert
  wird weiterhin automatisch mit dem stärksten verfügbaren Schild und nur
  bis zum maximalen Gebäudezustand.
* Die neue 27C512-Spielcart ist
  `examples/leaderlomania6000/out/leaderlomania-play-20270101-084445-063763Z.bin`
  (65536 Byte), SHA-256
  `cf7972f4a83fc94688279a023347fbb730c758853f1afaa85eaf76a780abf032`.
  Drei Spiel-BINs bleiben erhalten; 871 Byte RAM sind laut Linker frei.
* Regeltests, 31 Cart-Modelltests und 12 Diagnose-Modelltests bestehen.
  Dazu gehören beide Flugzeugtypen, beide neuen Luftabwehreinheiten,
  Bündnisse, Atomraketen und die angezeigten Werte. Die neue Cart muss noch
  am echten Gerät getestet werden; die Kampagnenbalance bleibt offen.
* Die Webfassung wurde auf Nutzerwunsch nicht aktualisiert; sie hat weder die
  neuen Gebäudegrafiken noch diese Luftabwehränderungen.
