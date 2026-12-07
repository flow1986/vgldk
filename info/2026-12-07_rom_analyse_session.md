# Sitzung 2026-12-07: GL6000SL-/Prestige-ROM-Analyse

## Auftrag und Datenschutz

Zwei vom Nutzer bereitgestellte ROM-ZIPs lokal untersuchen, möglichst viel
über Sound, Cartridge, RAM und Entwicklung herausfinden, MAME und nötige
Tools einrichten, Ergebnisse und Sitzungslog veröffentlichen. Die ZIPs und
ROM-Inhalte dürfen **nicht** gepusht werden. Der tatsächliche Ablageort war
`examples/zips/`; dieser Ordner wurde in `.gitignore` aufgenommen. Nur
Identifikationsmetadaten und eigene Analyse-/Testskripte sind dokumentiert.

## Durchführung und Ergebnisse

1. Beide Archive auf Integrität geprüft; Länge, CRC und SHA-1 entsprechen
   den jeweiligen MAME-Definitionen. Es sind 32 bzw. 64 unterschiedliche
   16-KiB-Dumpseiten.
2. MAME `0.264+dfsg.1-1` und `z80dasm` `1.1.6-1` installiert; beide
   ROM-Audits waren erfolgreich. Die Modelle laufen headless, sind aber
   als vorläufig markiert und enthalten keine Soundausgabe.
3. Beide NMI-Vektoren und -Handler disassembliert. Ergebnis: GL `12DF`,
   Prestige `12F6`, sehr ähnliche Logik; der alte VGLDK-Kommentar `12D6`
   passt zum vorliegenden GL-Dump nicht. Ein Z80-Modelltest mit synthetischen
   Bytes bestätigt die inklusive Endadresse und damit einen möglichen
   Off-by-one-Lesezugriff im vorhandenen experimentellen Treiber.
4. Die Cartridge-Prüfpfade verglichen: GL `2737`, Prestige `263B`; der
   Prestige prüft zusätzlich ein Byte auf Schreibbarkeit. Die Bedeutung
   aller Cartridge-Typcodes und reale elektrische Eigenschaften bleiben offen.
5. MAME-RAM-/ROM-Bankproben auf beiden Modellen und MegaCart-Starttraces auf
   beiden ROMs durchgeführt. Für GL wurden MegaCart-Menütasten 1 und 2
   simuliert und die entsprechenden Bankwechsel beobachtet. Keine Aussage
   über echte Hardware oder vollständige BASIC-Bedienung.
6. Bekannte GL-Effektausschnitte byteweise im Prestige-ROM gesucht und
   Übereinstimmungen gefunden; daraus folgt keine bestätigte Sprachfunktion.

Ausführliche Adressen, Resultate, Quellen, Sicherheitsgrenzen und ausführbare
Wiederholungsbefehle stehen in der [separaten Analyse](gl6000sl_rom_analyse/README.md).
Die Firmwaredateien wurden weder verändert noch ins Repository aufgenommen.

## Ergänzung: GL2000, GL4000 und GL4004

Die nachträglich bereitgestellten Archive wurden geprüft und lokal
ausgewertet. MAME-Boottraces mit synthetischen Modulen mit gültiger und
ungültiger Signatur bestätigten den jeweiligen Cartridge-Prüfpfad im
Emulator; ROM-Code, Bankseiten, Startregister und Portzugriffe wurden
verglichen. Die kresp0-Hardwareergebnisse sind auf den spanischen Genio 2000
begrenzt; sein ROM lag nicht vor. Das LCD-Zeichensatz-ROM ist in MAME als
`BAD_DUMP` markiert. Details, Unsicherheiten und Wiederholungsbefehle:
[Familienvergleich](gl6000sl_rom_analyse/aeltere_modelle.md). Alle ROM-ZIPs
bleiben ausgeschlossen; keine Tests an echter Hardware.

## Ergänzung: spanischer Genio 2000 und Fotos

Das nachgelieferte äußere ZIP und das darin enthaltene ROM-ZIP lokal geprüft;
das System-ROM entspricht kresp0s MAME-PR. Fotos und deren beiliegende
Prüfsummen geprüft, Chipbeschriftungen und sichtbare Platinenkomponenten
dokumentiert. Das zusätzliche LCD-Zeichen-ROM ist laut Archiv rekonstruiert,
kein Hardwaredump. Genio-Bankseiten mit fünf vorherigen ROMs verglichen,
Cartridge-, Drucker- und Beeper-Pfade disassembliert und den Start mit
positiver und negativer synthetischer Cartridge in einem ausdrücklich
provisorischen GL4000-MAME-Modell untersucht. Keine eigene Hardwaremessung;
Fotos, ZIPs und Firmware bleiben lokal. Einzelheiten und Grenzen im
[Familienvergleich](gl6000sl_rom_analyse/aeltere_modelle.md).

## Ergänzung: Multimodul-Konzept

Die anschließende Diskussion über OneROM, nichtflüchtiges RAM, Auswahllogik
und eine passive Arduino-Mega-Messplatine ist in der
[Multimodul-Sitzungsnotiz](2026-12-07_multimodul_session.md) festgehalten.
Die darin genannten Schaltungsvarianten und Kontaktzuordnungen sind
Messkandidaten, keine fertig validierte 6000SL-Hardware.
