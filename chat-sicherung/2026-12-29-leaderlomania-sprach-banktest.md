# Leaderlomania – Regeln, Sprache und Banktest

Stand vor dem vorgesehenen Push vom 29.12.2026. Diese Sicherung ergänzt
[den bisherigen Stand](2026-12-29-leaderlomania-spielregeln.md). Ältere
Gesprächsteile und der gelöschte Codespace sind nicht vollständig zugänglich;
fehlende Wortlaute werden nicht erfunden.

## Stand für die Fortsetzung

* [Regelentwurf](../examples/leaderlomania6000/REGELN.md): Holz und Stein
  automatisch, Flug- und Atomabwehr je Epoche, Kampagne/Editor/Netzwerk,
  geplante Speicherung und Warnzeit mit Zielfeldanzeige für Atomraketen.
* Das Ziel, auf jedem Landfeld genügend passende Baupläne je erreichbarer
  Epoche zu ermöglichen, erfüllen die vorhandenen Tabellen noch nicht.
  Begrenzte Vorräte können einen späteren Aufstieg trotzdem blockieren.
  Ob eine bestimmte Gigalomania-Karte bereits anfangs nicht ausreichend
  versorgte Felder hat, wurde nicht nachgewiesen.
* [Separate Sprach-/Banktestcart](../examples/leaderlomania6000/out/leaderlomania-speech-20261229-114117-751793Z.bin):
  14 einzeln anwählbare Thorsten-CC0-LPC-Proben, 2.542 Bytes Sprachdaten;
  Kopieren aus den drei Zusatzbanken über eine RAM-Routine und Wiedergabe
  nach Rückkehr zu Bank 20. Nicht in die UI-Cart integriert.
* Vier Z80-Modelltests bestanden; UI-Modelltest und 34 UI-Z80-Tests ebenfalls.
  Ein Gerätetest und die elektrische Sicherheit der neuen Kombination stehen
  aus. Bei Knacken, Flackern, Spannungseinbruch oder Hängen ausschalten und
  den Sprachversuch nicht wiederholen. Einzelheiten und Prüfsumme stehen in
  der [Anleitung](../examples/leaderlomania6000/README.md).
* Nächste Schritte: Gerätetest und Rückmeldung zu Klang, Tempo und Bank 21–23;
  danach sichere Integration in die UI und später Spielcode-Banking,
  Startbildschirm, Editor und Netzwerk-Menü.

## Zugänglicher Austausch seit der vorigen Sicherung

Die neun Ansagen unten sind ohne die im Gespräch ebenfalls genannten
englischen Vergleichsformulierungen wiedergegeben.

### Nutzer

> antowrten:
> 1. passt
> 2. passt auch
> 3. ich hätte gerne 2 verschiedene flugzeuge, einmal 1. weltkrieg (als vergleich) 1. düsenjäger
> 4. epoche der überwiegenden anteil der truppen.
>
> im orginal konnte man außer der burg nicht zerstörte gebäude übernehmen. das brauchen wir nicht

### Assistent

Die Regeln wurden um diese Entscheidungen ergänzt.

### Nutzer

> ok, paar Änderungen bei den regeln noch:
>
> die ersten beiden Rohstoffe sollen doch automatisch abgebaut werden.
> Verteidigung gegen Atomwaffen hat nur die 8
> 2 Flugzeuge, einmal äre Weltkrieg, einmal Ära Düsenjet
> Verteidigung gegen Flugzeug weltkreig hat nur 6,7,8
> Verteidigung gegen flugzug Düsenjet hat nur 7,8
>
> ich will am ende 3 spielmodi:
> 1. Kampagne : Vordefinierte Inseln (3 pro Epoche) wie im orginal. man kann sich sein startfeld und die anzahl der leute pro Insel auswählen. pro startepoche gibt es 100 leute, wenn man dann bei den ersten 3 Inseln zum Beispiel nur20,25,30 leute braucht nimmt man den rest mit in die nächste Epoche zu den nächsten 3 insteln. (wie im orginal). das gilt auch für die ki gegner
>
> 2. Editor: eine Insel selber gestalten: am 4x4 inselraster selber Felder definieren die Inseln sein sollen, dann Auswahl wieviele Gegner usw. Gegner und man selbst kann kann auswählen welches Feld startfeld wird. anzahl an leuten frei wählbar. die ki Gegner bekommen die gleiche start anzahl wie der spieler auswählt
>
> 3. Netzwerk: 4-5 Beispiel Inseln, man kann startleute anzahl auswählen die für alle spieler gelten, oder man nimmt die Insel aus dem Editor
>
> speicher: Kampagne fortschrit speicher und laden. Editor Insel speichern und laden. 3 Inseln im Editor und 1 Spielstand fürkampagne reicht. speichern tun wir im früher erprobten Format für den internen Editor. dann kann man zwar speicherstände manipulieren, und lesen usw aber wir haben einen sicheren Bereich der persitent ist.
>
> endgame: das endgame aus dem orginal mit dem bunker usw übernehmen wir nicht. ziel des spiels soll sein die kampagenen Inseln durchzuspielen und alle zu besiegen
>
> behalte beim erstellen des spiels im Hinterkopf das wir später Netzwerk implementieren wollen.
>
> wir sollten alsnächstes noch den startbildschirm mit Auswahl, den Editor für Inseln und das noch nicht benutzbare Netzwerk menu erstellen.
>
> irgendwo in den bisherigen regeln steht glaub ich das mindestens 2 waffen und 1 Verteidigung oder 1 schild pro Epoche mit den vorhanden Rohstoffen auf dem inselfeld gebaut werden können muss. das ist wichtigt, damit man auf jedem Feld immer in der eopche weiter kommen kann, aber ich bin mir grad nicht sicher, ob das im orginal auch ging, oder ob es da Felder gab, wo es nicht genügent Rohstoffe gab um Epochen aufzusteigen weil man nicht so viel erforschen konnte?

### Assistent

Der Regelentwurf wurde aktualisiert. Gigalomania begrenzt Forschung durch
feldabhängige Rohstoffe; eine Aufstiegsgarantie pro Feld war nicht belegt.
Die eigenen Tabellen erfüllen die gewünschte Garantie noch nicht. Das
Editorformat war erprobt, aber nicht als sicherer Speicherbereich belegt.

### Nutzer

> wir gehen davon aus, das der speicher sicher ist.
>
> vor dem bau des weiteren UI prüfen wir noch die sprachausgabe.
> die ist essentiel, dadurch, das der 6000er sprachausgabe kann bin ich überhaupt erst auf die idee gekommen megalomania nachzubauen.
>
> das sind die wichtigsten asugaben im orginal:
> 1. „Der Entwurf ist fertig!“
> 2. „Wir sind unter Beschuss!“
> 3. „Wir haben den Sektor erobert!“
> 4. „Wir haben den Sektor verloren!“
> 5. „Wir haben nicht genug Rohstoffe!“
> 6. „Eine Atombombe wurde gestartet!“
> 7. „Der Turm ist kritisch!“
> 8. „Wir haben eine Technologiestufe erreicht!“
> 9. „Wir haben gewonnen!“
>
> diese können wir noch etwas kürzen im deutschen.
> z.b turm kritisch, gewonnen, zu wenig rohstoffe, unter beschuss, atomrakete gestartet.
>
> zusätzlich brauchen wir noch für bündnisse:
> "nein" und "akzeptiert"
>
> und ein paar kampf laute wenn man auf einem feld ist, auf dem mindestes 2 armeen von verschieden charakteren (oder bündnissen) sind.
> in der form "ugh", "ahh", "clonk"
>
> diese würde ich gerne von thorsten einsprechen lassen und in die ui testcart einbauen, falls möglich.
> dazu muss vermutlich gleich das bank switching eingebaut werden?
> wieviel speicherplatz brauchen diese 10-12 samples? ist das vertretbar oder müssen wir kürzen.
>
> zur atomrakete noch eine regelanpassung: wenn diese gestartet wurde geht gamespeed automatisch auf 1 und man hat eine noch zu erprobende zeit zeit verteidigungsmaßnahmen zu ergreifen oder leute von dem feld in eine andere burg oder auf ein anderes feld zu bringen. man muss auch sehen auf welchem feld die atomrakete einschlagen soll
>
> pushe dann alles

### Assistent

Die 14 erzeugten Proben belegen 2.542 Bytes LPC-Daten. Eine separate
Sprachtestcart testet zunächst das Kopieren aus allen drei Zusatzbanken;
der Modelltest prüft Rückkehr zu Bank 20, LPC-Struktur und Fehlerfälle.

### Nutzer

> wir werden den bankwechsel einbauen müssen, 16kb wird zu klein für alles sein. jetzt ist eine gute gelegenheit das zu machen um es dann testen zu können
>
> unsere basic6000 cart hat schon bankwechsel, vielleicht lässt sich da was für alle 4 bänke übernehem?

### Assistent

Der Test verwendet dieselbe Port-52-Grundidee wie eBASIC: eine RAM-Routine
blendet eine Zusatzbank ein, kopiert und stellt Bank 20 wieder her. Während
Sprachausgabe läuft oder belegt ist, wird nicht umgeschaltet. Das ist noch
kein allgemeiner Bankwechsel für Spielcode; Hardwaretest steht aus.
