# Leaderlomania: Editor-Speicher im Root-README

## Gespräch

Der ältere Verlauf ist nur teilweise und zusammengefasst zugänglich; die
vorhandenen Sicherungen bleiben unverändert. Zuletzt wurde der aufgeräumte
Leaderlomania-Projektordner mit Commit `7c7fd57` gepusht.

Nutzer:

> wieviel speicherplatz hatten wir für den persistenten speicher via internal editor rausgefunden?

Antwort: 7.168 Byte Text wurden im internen Editor getestet. Der
Kampagnenblock benötigt 44 Byte, gegebenenfalls einen zusätzlichen
Zeilenumbruch. Editorinseln und Spielstand teilen sich den Dokumentbereich.
Der Spielstand wurde nach Aus- und Einschalten am Gerät geprüft. Der große
Text blieb laut Rückmeldung auch über Neustarts erhalten, aber ohne
kontrollierten vollständigen Persistenztest. 8.184 Byte sind lediglich ein
rechnerischer Adressabstand, keine bestätigte nutzbare Kapazität.

Nutzer:

> schreib das noch hinter den leaderlmania eintrag ins root readme und pushe dann

## Fortsetzungsstand

Das Root-README enthält die Speicherangaben beim Leaderlomania-Eintrag und
verweist auf den dokumentierten Editor-Test. An Spielcode, Cart und
Browserfassung wurde nichts geändert.
