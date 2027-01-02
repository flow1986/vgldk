# Chat-Sicherung und Arbeitsstand

Dieses öffentliche Verzeichnis enthält zugängliche Gesprächsverläufe und
Informationen, die nach Verlust eines Codespaces beim Weiterarbeiten helfen.
Vor einem Push durch den Assistenten den laufenden Verlauf ergänzen und den
Arbeitsstand aktualisieren. Frühere Sicherungen erhalten. Keine Geheimnisse,
privaten Daten oder internen Anweisungen veröffentlichen.

Git selbst hat keinen Zugriff auf den Chat: Manuelle Pushes und andere
Werkzeuge sichern ihn nicht automatisch. Ein Assistent kann nur den Verlauf
speichern, auf den er in seiner Sitzung Zugriff hat.

## Neueste Sicherung: Leaderlomania, 2027-01-02

Die aktuelle Aufgabenliste, umgesetzten Änderungen, Builds und Testergebnisse
stehen in
[Leaderlomania: Aufgaben und Builds vom 2027-01-02](2027-01-02-leaderlomania-aufgaben.md).
Der ältere Chat war teilweise zusammengefasst; diese Sicherung kennzeichnet
die nicht zugänglichen Nachrichten ausdrücklich, statt sie zu rekonstruieren.

## Aktueller Stand: GL6000SL-TTS-Cart

* Der frühere Codespace wurde versehentlich gelöscht; dessen nicht gesicherter
  Chat und nicht gepushte Dateien sind hier nicht verfügbar.
* Die 43 neu geschnittenen Thorsten-WAVs liegen in
  [`custom_cut/`](../examples/tts_gl6000sl/custom_cut/).
* Die daraus erzeugte
  [27C512-Cart](../examples/tts_gl6000sl/out/gl6000sl-tts-selected-20261227-001901-310108Z.bin)
  ist 65.536 Bytes groß und hat SHA-256
  `9227e51bfa26207d4106ebe63dd11f87e350e6000c8d1d73e285ed8a09d3c826`.
  Die beiden vollständigen Thorsten-Sätze sind unverändert enthalten.
* Der Build verwendete Python Wizard Revision
  `add73ebf3c8fed306225dffd2e0229aee1a38e8f`, Python 3.14,
  NumPy 2.5.5, SciPy 1.18.1, FFmpeg und SDCC. Die ausgewählten WAVs wurden
  in einer isolierten Kopie als `wav-auswahl/` verwendet. Der dort erzeugte
  [Laut-Header](tts_units_custom_cut_20261227.h) wird hier mitgesichert.
  Für einen Nachbau muss dieser Header in der isolierten Kopie als
  `examples/tts_gl6000sl/tts_units_selected.h` verwendet werden; der
  reguläre Build im Repository verwendet sonst weiterhin den älteren Header.
* `make check-selected` bestand mit 19 allgemeinen Tests (einer übersprungen)
  und fünf Auswahltests. Der optionale Original-ROM-Test wurde nicht ausgeführt.
  Die Python-Wizard-Warnung `invalid value encountered in scalar divide`
  trat wie beim bisherigen Verfahren auf. Das ist kein Hardware-Sicherheits-
  oder Verständlichkeitsnachweis.
* Beim Gerätetest waren Y und Z laut Nutzer vertauscht. Die Zuordnung wurde
  für diese Cart nicht geändert. Die vollständigen Thorsten-Sätze klangen gut
  verständlich, aber etwas schnell; die zusammengesetzte TTS war häufig
  unverständlich.
* Für erzeugte BIN-Dateien einen Zeitstempel im Namen verwenden und pro Cart
  nur die drei aktuellsten BINs behalten.
