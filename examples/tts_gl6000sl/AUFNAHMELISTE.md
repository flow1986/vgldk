# Aufnahmeliste für eine eigene GL6000SL-TTS-Stimme

Ziel ist eine eigene Stimme für freies deutsches TTS auf dem GL6000SL.
Die Liste enthält **43 benötigte Lautkandidaten** sowie optionale
Vergleichssätze. Die Cart unterstützt diese erweiterten Bausteine und Regeln
noch nicht; sie müssen später erst implementiert und getestet werden.
Einzeln aufgenommene Laute vermeiden das Herausschneiden aus ganzen Wörtern,
aber passende Übergänge und verständliche Sprache sind nicht garantiert.

**Zum Ausdrucken:** [Aufnahmeliste als PDF](AUFNAHMELISTE.pdf).

## So aufnehmen

1. Für jede Tabellenzeile **eine eigene WAV-Datei** mit dem angegebenen
   Namen aufnehmen. Pro Datei nur den angegebenen Laut beziehungsweise die
   angegebene Silbe **einmal** sprechen; vorher und nachher jeweils etwa eine
   halbe Sekunde ruhig bleiben. Nicht das Beispielwort mit aufnehmen: Es
   erklärt nur, wie der Laut klingt.
2. Gerne eine zweite Aufnahme machen, aber als eigene Datei mit `_2` vor
   `.wav`. Die erste Aufnahme nicht überschreiben.
3. Vokale und dehnbare Konsonanten möglichst gleichmäßig und natürlich
   sprechen, etwa eine halbe Sekunde lang. Bei kurzen Vokalen ist vor allem
   ihre **andere Klangfarbe** wichtig: nicht in die lange Variante verändern.
   `ei`, `au` und `eu` natürlich sprechen, nicht künstlich langziehen.
4. `b`, `d`, `g`, `k`, `p` und `t` lassen sich nicht allein halten.
   Hier stattdessen die ausdrücklich angegebene kurze Silbe sprechen, nicht
   den Buchstabennamen. Auch `pf`, `ts` und `tsch` können schwierig allein
   sein: erst den    Laut versuchen, andernfalls die angegebene Silbe sprechen und `_silbe`
   vor `.wav` an den Dateinamen hängen, z. B. `30_TS_silbe.wav`.
5. Wenn ein Laut nicht natürlich einzeln gelingt, ihn auslassen und
   vermerken. Bitte nichts erzwingen. Die Dateien einzeln oder als ZIP
   hochladen; Dateinamen lassen sich bei Bedarf auch nachträglich zuordnen.

Ruhiger Raum, gleichbleibender Abstand und normale, gegenüber der ersten
Aufnahme etwas leisere Lautstärke helfen. Nicht schreien und Übersteuerung
vermeiden. Wenn möglich, unbearbeitetes PCM-WAV in Mono mit 44,1 oder 48 kHz
und 16 oder 24 Bit verwenden. Keine Musik, kein Hall, kein starkes Entrauschen
und kein automatisches Abschneiden der Stille. Andere WAV-Formate sind auch
in Ordnung. Die Rohaufnahmen bitte aufbewahren.

Die Beispiele sind Orientierung, keine phonetische Prüfung. Bei Dialekt oder
Unsicherheit so natürlich wie möglich sprechen. **Sprechsilben enthalten
zusätzliche Vokale**: Ob sie sich sinnvoll als Bausteine verwenden lassen,
ist offen; unter Umständen sind weitere Aufnahmen oder Bearbeitung nötig.

## 43 Lautkandidaten

Die erste Spalte enthält zugleich die Dateinamen. In der letzten Spalte steht,
was aufgenommen werden soll. Die fett markierten Stellen in den Beispielen
zeigen den gemeinten Laut; das Beispielwort nicht mitsprechen.

| Datei | ID | Aufnehmen; Beispiel zur Orientierung |
|---|---|---|
| `01_A.wav` | `A` | kurzes offenes a wie in M**a**nn |
| `02_E.wav` | `E` | kurzes offenes e wie in B**e**tt; auch kurzes ä wie in B**ä**lle |
| `03_I.wav` | `I` | langes i wie in **I**gel |
| `04_O.wav` | `O` | langes o wie in **O**fen |
| `05_U.wav` | `U` | langes u wie in **U**hu |
| `06_AE.wav` | `AE` | langes offenes ä wie in **Ä**hre |
| `07_OE.wav` | `OE` | langes ö wie in **Ö**l |
| `08_UE.wav` | `UE` | langes ü wie in **Ü**bung |
| `09_SCHWA.wav` | `SCHWA` | schwaches unbetontes e wie am Ende von Blum**e** |
| `10_EI.wav` | `EI` | ei wie in **Ei**s |
| `11_AU.wav` | `AU` | au wie in H**au**s |
| `12_EU.wav` | `EU` | eu wie in H**eu**te; auch äu wie in H**äu**ser |
| `13_B.wav` | `B` | Silbe „ba“ mit b wie in **B**all |
| `14_D.wav` | `D` | Silbe „da“ mit d wie in **D**ach |
| `15_F.wav` | `F` | f wie in **F**isch |
| `16_G.wav` | `G` | Silbe „ga“ mit g wie in **G**arten, nicht wie in Garage |
| `17_H.wav` | `H` | hörbares gehauchtes h wie am Anfang von **H**aus |
| `18_J.wav` | `J` | deutsches j wie in **J**a, nicht den Buchstabennamen |
| `19_K.wav` | `K` | Silbe „ka“ mit k wie in **K**atze |
| `20_L.wav` | `L` | l wie in **L**ampe |
| `21_M.wav` | `M` | m wie in **M**aus |
| `22_N.wav` | `N` | n wie in **N**ase |
| `23_P.wav` | `P` | Silbe „pa“ mit p wie in **P**aket |
| `24_R.wav` | `R` | r wie am Anfang von **R**adio |
| `25_S.wav` | `S` | stimmloses, zischendes s wie in Wa**ss**er oder bei ß |
| `26_SH.wav` | `SH` | sch wie in **Sch**ule |
| `27_T.wav` | `T` | Silbe „ta“ mit t wie in **T**asse |
| `28_V.wav` | `V` | stimmhaftes deutsches w wie in **W**asser |
| `29_Z.wav` | `Z` | stimmhaftes, summendes s wie in **S**onne; nicht deutsches z |
| `30_TS.wav` | `TS` | deutsches z/ts wie in **Z**eit; falls nötig Silbe „tsa“ |
| `31_TSH.wav` | `TSH` | tsch wie in **Tsch**üss; falls nötig Silbe „tscha“ |
| `32_CH.wav` | `CH` | weiches ch wie in i**ch** |
| `33_ACH.wav` | `ACH` | ach-Laut wie in Bu**ch** |
| `34_NG.wav` | `NG` | Nasallaut am Ende von la**ng**, ohne zusätzliches g |
| `35_PF.wav` | `PF` | pf wie in **Pf**erd; falls nötig Silbe „pfa“ |
| `36_R_VOWEL.wav` | `R_VOWEL` | vokalisches r wie am Ende von Mut**ter**; falls allein schwierig, das ganze Wort „Mutter“ als `36_R_VOWEL_wort.wav` |
| `37_A_LONG.wav` | `A_LONG` | langes a wie in B**ah**n |
| `38_E_LONG.wav` | `E_LONG` | langes geschlossenes e wie in B**ee**t |
| `39_I_SHORT.wav` | `I_SHORT` | kurzes i wie in M**i**tte |
| `40_O_SHORT.wav` | `O_SHORT` | kurzes offenes o wie in **o**ffen |
| `41_U_SHORT.wav` | `U_SHORT` | kurzes u wie in M**u**tter |
| `42_OE_SHORT.wav` | `OE_SHORT` | kurzes ö wie in H**ö**lle |
| `43_UE_SHORT.wav` | `UE_SHORT` | kurzes ü wie in H**ü**tte |

Ein Knacklaut vor einem Vokal braucht **keine eigene Aufnahme**: eine kurze
digitale Pause kann später als einfache Näherung getestet werden. Das ist
nicht dasselbe wie ein echter Glottalverschluss.

## Optionale Vergleichsaufnahmen

Die erste Aufnahme enthielt bereits ähnliche Stichwörter; die unten
ausgeschriebenen längeren Sätze sind dort nicht sicher belegt. Diese
Einzeldateien sind optional, etwa für den Vergleich mit etwas leiserem Pegel.
Je Datei den Text einmal natürlich sprechen und davor und danach Stille lassen.

| Datei | Text |
|---|---|
| `90_hallo_welt.wav` | Hallo Welt |
| `91_ja_nein.wav` | Ja. Nein. |
| `92_zehn_woerter.wav` | Dieser Satz soll heute aus dem kleinen Computer gesprochen werden. |
| `93_stromnetz.wav` | Stromnetz wird angegriffen, suche den Stromkasten. |
| `94_wasser.wav` | Wasserversorgung wird angegriffen, suche den Tümpel. |
| `95_geburtstag.wav` | Willkommen zu Noahs neunten Geburtstag. |

## Was danach passiert

Nach dem Upload prüfe ich zunächst Pegel und Verständlichkeit, bereite
Kopien für 8 kHz/Mono/16 Bit auf und teste die LPC-Codierung. Danach lassen
sich Übergänge und PC-Hörproben vergleichen und die benötigten TTS-Regeln
schrittweise umsetzen. Die Liste ist ein experimenteller Startpunkt, keine
Garantie für vollständiges oder natürliches Deutsch.

Beim letzten Aufnahmetest gab es leichtes Knacksen und mögliche Obertöne.
Deren Ursache ist offen; **vorerst nicht erneut am Gerät testen**, bis sie
genauer untersucht wurde. Siehe die
[Hardware-Rückmeldung](../voice_recording_gl6000sl/README.md#hardware-rückmeldung-und-nächste-schritte).
