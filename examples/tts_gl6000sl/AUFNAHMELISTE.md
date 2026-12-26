# Aufnahmeliste für eine eigene GL6000SL-TTS-Stimme

Die aktuelle [TTS-Cart](README.md) funktioniert laut Rückmeldung vom
25.12.2026 auf dem GL6000SL ohne Knacken, ist aber etwas unverständlich.
Eine menschliche Stimme ist einen Versuch wert. Sie ist **keine Garantie**
für bessere Verständlichkeit: Neben der Quelle beeinflussen auch die
LPC-Codierung, Aussprache-Regeln und vor allem Übergänge zwischen Lauten
das Ergebnis.

**Zum Ausdrucken:** [Aufnahmeliste als PDF](AUFNAHMELISTE.pdf).

## So aufnehmen

Für jede Zeile der Tabelle **eine eigene WAV-Datei** mit dem angegebenen
Namen aufnehmen:

1. Etwa eine halbe Sekunde Stille, dann das Beispielwort **zweimal natürlich
   und deutlich** sprechen, jeweils mit einer kurzen Pause.
2. Danach den fett markierten Laut, wenn möglich, zweimal einzeln sprechen,
   ebenfalls mit Pausen. Vokale und dehnbare Laute wie `m`, `s` oder `sch`
   jeweils etwa eine halbe Sekunde halten. Doppellaute wie `ei` dagegen
   natürlich aussprechen, nicht künstlich langziehen.
3. Explosive Laute wie `b`, `d`, `g`, `k`, `p`, `t` lassen sich nicht
   sinnvoll halten: das Beispielwort genügt. Nicht „be“, „ka“ usw. als
   Buchstabennamen aufnehmen. Wenn ein Einzellaut schwerfällt, ebenfalls nur
   das Wort aufnehmen – bitte nichts erzwingen.
4. Am Ende wieder etwa eine halbe Sekunde Stille lassen. Die Dateien
   anschließend hier hochladen, einzeln oder zusammen als ZIP. Wenn nur eine
   lange Aufnahme möglich ist, die Wörter in Tabellenreihenfolge sprechen
   und zwischen den Zeilen deutlich pausieren.

Ein ruhiger Raum, gleichbleibender Abstand zum Mikrofon und normale
Lautstärke helfen. Nicht schreien; Übersteuerung vermeiden. Wenn möglich,
unbearbeitetes PCM-WAV in Mono mit 44,1 oder 48 kHz und 16 oder 24 Bit
verwenden. Keine Musik, kein Hall, kein starkes Entrauschen und kein
automatisches Abschneiden der Stille. Andere WAV-Formate sind auch in
Ordnung; ich kann sie nach dem Upload prüfen und für den Encoder
konvertieren. Die Rohaufnahmen bitte aufbewahren.

**Wichtig:** Das sind Aufnahmen zum späteren Bearbeiten, keine bereits
fertigen Cart-Bausteine. Die Sprachlaute aus natürlich gesprochenen Wörtern
gehen ineinander über; ich muss geeignete Ausschnitte und Übergänge
untersuchen. Wie gut das mit einzelnen Lauten gelingt, ist offen.

## Alle 34 Lautbausteine

Der fett gedruckte Teil im Beispiel markiert den gesuchten **Laut**, nicht
den Buchstabennamen. `ID` entspricht der Bezeichnung im Generator; manche
IDs unterscheiden sich absichtlich von der deutschen Schreibweise. `NG` ist
in der neueren Misch-Cart vorhanden; die ursprüngliche synthetische Cart
verwendet stattdessen `N` + `G`.

| Datei | ID | Beispielwort und gesuchter Laut |
|---|---|---|
| `01_A.wav` | `A` | M**a**nn – kurzes a |
| `02_E.wav` | `E` | B**e**tt – offenes e |
| `03_I.wav` | `I` | **I**gel – i |
| `04_O.wav` | `O` | **O**fen – o |
| `05_U.wav` | `U` | **U**hu – u |
| `06_AE.wav` | `AE` | **Ä**hre – langes ä |
| `07_OE.wav` | `OE` | **Ö**l – ö |
| `08_UE.wav` | `UE` | **Ü**bung – ü |
| `09_SCHWA.wav` | `SCHWA` | Blum**e** – schwaches, unbetontes e am Wortende |
| `10_EI.wav` | `EI` | **Ei**s – ei/ai |
| `11_AU.wav` | `AU` | H**au**s – au |
| `12_EU.wav` | `EU` | H**eu**te – eu/äu |
| `13_B.wav` | `B` | **B**all – b, nicht „be“ |
| `14_D.wav` | `D` | **D**ach – d, nicht „de“ |
| `15_F.wav` | `F` | **F**isch – f |
| `16_G.wav` | `G` | **G**arten – g wie in Garten, nicht wie in „Garage“ |
| `17_H.wav` | `H` | **H**aus – hörbares h am Anfang |
| `18_J.wav` | `J` | **J**a – deutsches j wie in ja |
| `19_K.wav` | `K` | **K**atze – k, nicht „ka“ |
| `20_L.wav` | `L` | **L**ampe – l |
| `21_M.wav` | `M` | **M**aus – m |
| `22_N.wav` | `N` | **N**ase – n |
| `23_P.wav` | `P` | **P**aket – p, nicht „pe“ |
| `24_R.wav` | `R` | **R**adio – r am Wortanfang |
| `25_S.wav` | `S` | Wa**ss**er – stimmloses, zischendes s wie bei `ß` |
| `26_SH.wav` | `SH` | **Sch**ule – sch |
| `27_T.wav` | `T` | **T**asse – t, nicht „te“ |
| `28_V.wav` | `V` | **W**asser – deutsches w, also stimmhaftes w |
| `29_Z.wav` | `Z` | **S**onne – stimmhaftes, summendes s; nicht deutsches z |
| `30_TS.wav` | `TS` | **Z**eit – deutsches z bzw. ts |
| `31_TSH.wav` | `TSH` | **Tsch**üss – tsch |
| `32_CH.wav` | `CH` | i**ch** – weiches ch |
| `33_ACH.wav` | `ACH` | Bu**ch** – ach-Laut, wie ch nach a/o/u |
| `34_NG.wav` | `NG` | si**ng**en – Nasallaut wie am Ende von „lang“, ohne separates g |

Für `NG` das Wort „singen“ natürlich sprechen und, wenn möglich, den
Nasallaut am Ende von „lang“ einzeln halten. Kein zusätzliches „g“ sprechen.

## Zusätzliche Referenzen

Wenn möglich, diese Wörter und Sätze zusätzlich natürlich sprechen, jeweils
zweimal und mit Pausen. Eine WAV pro Zeile ist hilfreich; die Wortaufnahmen
aus der Tabelle bleiben trotzdem wichtig:

| Datei | Text |
|---|---|
| `90_hallo_welt.wav` | Hallo Welt |
| `91_ja_nein.wav` | Ja. Nein. |
| `92_zehn_woerter.wav` | Dieser Satz soll heute aus dem kleinen Computer gesprochen werden. |
| `93_stromnetz.wav` | Stromnetz wird angegriffen, suche den Stromkasten. |
| `94_wasser.wav` | Wasserversorgung wird angegriffen, suche den Tümpel. |
| `95_geburtstag.wav` | Willkommen zu Noahs neunten Geburtstag. |

Die Referenzen erlauben einen Vergleich kompletter Wörter und Sätze mit
zusammengesetzten Lauten. Für feste Spielansagen können ganze Aufnahmen
später unabhängig vom freien TTS interessant sein.

## Was danach passiert

Nach dem Upload prüfe ich zuerst Format, Pegel und Verständlichkeit, bereite
Kopien für 8 kHz/Mono/16 Bit auf und erprobe den Python-Wizard-Encoder. Dann
vergleiche ich PC-Hörproben und, falls sinnvoll, eine **separate**
Hardware-Testcart mit der bisherigen Version. Eventuell sind zusätzliche
Silben oder Übergänge nötig; ein vollständiges natürlich klingendes Deutsch
lässt sich aus 34 isolierten Lauten nicht versprechen. Die WAV-Dateien
werden nicht automatisch veröffentlicht: Vor einem Push der
Sprachaufnahmen klären wir, ob du deine Stimme im öffentlichen Repository
haben möchtest.
