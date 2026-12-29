# Leaderlomania: vier weitere Sprachansagen

Sicherung des zugänglichen Verlaufs; ältere Teile stehen in den früheren
Dateien dieses Ordners. Antworten sind sinngemäß zusammengefasst.

## Verlauf

**Nutzer:** „fallen dir noch mehr wichtige sprachausgaben ein, die wir
einbauen könnten? aber noch genug platz lassen für die später angedachten
implementierungen“

**Assistent:** Vorschlag: „Bündnisanfrage!“, „Bündnis gebrochen!“,
„Gebäude fertig!“, „Niederlage!“. Keine Ansagen für häufige Ereignisse.

**Nutzer:** „alle“

**Assistent:** Alle vier eingebaut und Play-Cart neu gebaut.

## Stand für die Fortsetzung

* BIN: `examples/leaderlomania6000/out/leaderlomania-play-20261229-215946-190204Z.bin`
  (SHA-256 `0a293dbc4944d52dc5861c7d12183a60629d9f2a1092915d00b91f60184896dc`).
* Regeltest, 11 Cart-Tests und Sprach-Cart-Tests im Modell bestanden; am Gerät
  noch nicht geprüft.
* Sprachbereich: 455 Bytes frei. Gemeinsamer Codebereich: 232 Bytes frei.
* Die Reihenfolge der Proben in der Play-Cart legt `SPEECH_ORDER` in
  `build_play_image.py` fest: Einträge 0–15 entsprechen den `EV_`-Bits.
* Bei Niederlage ersetzt die Ansage alle noch wartenden Ansagen.
