# Aufnahmeliste für eine eigene GL6000SL-TTS-Stimme

Ziel ist eine eigene Stimme für freies deutsches TTS auf dem GL6000SL.
Die Liste enthält **43 Grundlaut-Kandidaten**, zwei optionale Fremdwortlaute
und Vergleichsaufnahmen. Die Piper-Cart verwendet bereits 43 entsprechende
synthetische Bausteine; ein Generator für diese eigenen Aufnahmen und dessen
Integration müssen erst erstellt und getestet werden.

Die 43 Kandidaten decken das bisherige Grundinventar einschließlich kurzer
und langer Vokale, Umlaute, `ch`, `ng`, `pf` und der beiden R-Varianten ab.
Das ist **keine Garantie für vollständiges oder natürliches Deutsch**:
Für gute Übergänge können weitere Silben oder Aufnahmen nötig sein.
Besonders bei Verschlusslauten wie `b` und `t` lässt sich ein wenig
Nachbearbeitung möglicherweise nicht vermeiden.

**Zum Ausdrucken:** [Aufnahmeliste als PDF](AUFNAHMELISTE.pdf).

## Vorbereitung und Pegel

1. In einem ruhigen Raum ohne Musik, Lüfter oder starken Hall aufnehmen.
   Mikrofon möglichst fest aufstellen, etwa **15–25 cm** vom Mund entfernt;
   leicht seitlich daran vorbeisprechen, damit `p` und `b` nicht hineinblasen.
   Abstand und Position für alle Aufnahmen gleich lassen.
2. Normal und deutlich sprechen, **nicht flüstern oder schreien**. Für eine
   Probe „Hallo Welt. Pferd.“ in normaler Lautstärke sprechen und die
   Mikrofonverstärkung so einstellen, dass die lautesten Stellen ungefähr
   **−18 bis −12 dBFS Spitzenpegel** erreichen. Das ist ein Richtwert für
   die Probe, kein Muss für jeden einzelnen Laut.
3. Genug Abstand zu **0 dBFS** lassen: rote Clip-Anzeige, abgeschnittene
   Wellenform oder hörbare Verzerrung bedeutet, die Verstärkung zu senken
   und die betroffene Aufnahme zu wiederholen. Die vorige Aufnahme lag bei
   etwa −0,5 dBFS; das allein beweist weder Clipping noch die Ursache des
   Knacksens. Wenn keine Pegelanzeige vorhanden ist, die Probe einfach
   mitschicken – ich prüfe sie.
4. Nach der Probe denselben Eingangspegel für alle Laute beibehalten;
   leise Laute wie `h` nicht künstlich lauter sprechen und einzelne Dateien
   nicht separat normalisieren. Automatische Verstärkung und
   Geräuschunterdrückung, falls möglich, ausschalten.
5. Wenn möglich **unbearbeitetes PCM-WAV, Mono, 44,1 oder 48 kHz,
   16 oder 24 Bit** verwenden. Kein Hall, keine Musik, kein starkes
   Entrauschen und kein automatisches Abschneiden der Stille. Andere
   WAV-Formate sind ebenfalls in Ordnung; die Rohdateien bitte aufbewahren.

## Reihenfolge und Aufnahme

1. Zunächst `00_RAUM.wav` mit etwa **5 Sekunden Raumstille** aufnehmen,
   ohne Mikrofon oder Einstellung zu ändern. Danach `00_PEGEL.wav` mit
   „Hallo Welt. Pferd.“ aufnehmen. Die beiden Dateien können zuerst zum
   Prüfen hochgeladen werden, bevor die ganze Liste aufgenommen wird.
2. Für jede Zeile der Grundlaut-Tabelle **eine eigene WAV-Datei** mit dem
   angegebenen Namen aufnehmen. Pro Datei nur den angegebenen Laut oder die
   angegebene Silbe **einmal** sprechen; davor und danach jeweils etwa
   eine halbe Sekunde ruhig bleiben. Das Beispielwort nicht mit aufnehmen:
   Es erklärt nur den gesuchten Laut.
3. Eine zweite Aufnahme ist hilfreich, aber jeweils als **eigene** Datei
   mit `_2` vor `.wav`, z. B. `01_A_2.wav`. Nichts überschreiben.
   Vokale und dehnbare Konsonanten möglichst gleichmäßig etwa 0,3–0,5 Sekunden
   sprechen, sofern das natürlich gelingt. Bei kurzen Vokalen zählt die
   **kurze Klangfarbe**, nicht die Dauer der gehaltenen Aufnahme. Schwa,
   `ei`, `au` und `eu` natürlich kurz sprechen, nicht künstlich langziehen.
4. `b`, `d`, `g`, `k`, `p` und `t` lassen sich nicht allein halten:
   die angegebene kurze Silbe sprechen, nicht den Buchstabennamen. Bei `pf`,
   `ts` und `tsch` zuerst den Laut versuchen; falls nötig die angegebene
   Silbe sprechen und `_silbe` vor `.wav` an den Namen hängen, z. B.
   `30_TS_silbe.wav`.
5. Wenn etwas nicht natürlich einzeln gelingt, auslassen und vermerken;
   nichts erzwingen. Die Dateien einzeln oder als ZIP hochladen.
   Dateinamen lassen sich bei Bedarf nachträglich zuordnen.

Die Beispiele sind Orientierung, keine phonetische Prüfung. Bei Dialekt oder
Unsicherheit so natürlich wie möglich sprechen. **Sprechsilben enthalten
zusätzliche Vokale**: Ob sie sich sinnvoll als Bausteine verwenden lassen,
ist offen; unter Umständen sind weitere Aufnahmen oder Bearbeitung nötig.
Die beiden Probedateien, die 43 Grundlaute und die Vergleichswörter haben
unterschiedliche Zwecke; die Probedatei ersetzt keinen Grundlaut.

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

## Optional: Fremdwortlaute

Diese beiden Laute sind in der aktuellen Cart noch nicht implementiert.
Falls du sie bequem aufnehmen kannst, helfen sie später bei Fremdwörtern.
Sonst einfach auslassen; sie gehören nicht zu den 43 Grundlaut-Kandidaten.

| Datei | Aufnehmen; Beispiel zur Orientierung |
|---|---|
| `44_ZH.wav` | stimmhaftes sch wie das zweite g in Gara**g**e |
| `45_DZH.wav` | stimmhaftes dsch wie in **Dsch**ungel; falls allein schwierig, Silbe „dscha“ als `45_DZH_silbe.wav` |

## Vergleichswörter für den Klangtest

Wenn möglich, jedes Wort **einzeln und natürlich als ganzes Wort** sprechen.
Diese Aufnahmen sind Referenzen zum Vergleichen, nicht als Ersatz für die
Einzellaute gedacht. Sie helfen, Länge, Umlaute, Übergänge und Auslaut zu
beurteilen. Wenn das zu viel auf einmal ist, können sie später folgen.

| Datei | Wort |
|---|---|
| `50_bahn.wav` | Bahn |
| `51_bann.wav` | Bann |
| `52_beet.wav` | Beet |
| `53_bett.wav` | Bett |
| `54_miete.wav` | Miete |
| `55_mitte.wav` | Mitte |
| `56_oel.wav` | Öl |
| `57_hoelle.wav` | Hölle |
| `58_fuehlen.wav` | fühlen |
| `59_fuellen.wav` | füllen |
| `60_buch.wav` | Buch |
| `61_ich.wav` | ich |
| `62_stein.wav` | Stein |
| `63_haustuer.wav` | Haustür |
| `64_tag.wav` | Tag |
| `65_tage.wav` | Tage |
| `66_zeit.wav` | Zeit |
| `67_pferd.wav` | Pferd |
| `68_singen.wav` | singen |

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
