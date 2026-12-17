#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <LittleFS.h>
#include "core.h"

using namespace persistence;
ESP8266WebServer server(80);
const char *TEMP = "/rp-capture.tmp";
const char *scenarios[] = {"off", "basic", "editor"};
const char *scenarioLabels[] = {"Aus/Ein (off)", "BASIC (basic)", "Textverarbeitung (editor)"};
bool fsReady = false, armed = false, receiving = false;
String statusText = "Bereit. Ein Experiment anlegen oder öffnen.";
String target;
File capture;
unsigned lineLen = 0;
unsigned captureId, capturePattern, captureScenario, capturePhase;
FrameState frame;
char line[LINE_SIZE];
uint32_t lastByte = 0;

String marker(unsigned id) {
  char name[20]; snprintf(name, sizeof(name), "/rp-%04u.id", id); return String(name);
}
String rootPath(String name) {
  if (!name.startsWith("/")) name = "/" + name;
  return name;
}
String dumpPath(unsigned id, unsigned pattern, unsigned scenario, unsigned phase, unsigned active) {
  char name[32];
  snprintf(name, sizeof(name), "/rp-%04u-p%u-%s-%s-a%u.bin", id, pattern + 1,
           scenarios[scenario], phase ? "after" : "ref", active);
  return String(name);
}
int activeFor(unsigned id, unsigned p, unsigned s, unsigned phase) {
  int found = -1;
  for (unsigned active = 0; active < 4; ++active) {
    if (!LittleFS.exists(dumpPath(id, p, s, phase, active))) continue;
    if (found >= 0) return -2;
    found = active;
  }
  return found;
}
bool number(const String &s, unsigned min, unsigned max, unsigned &n) {
  if (!s.length() || s.length() > 5) return false;
  n = 0;
  for (unsigned i = 0; i < s.length(); ++i) {
    if (s[i] < '0' || s[i] > '9') return false;
    n = n * 10 + s[i] - '0';
  }
  return n >= min && n <= max;
}
bool experiment(unsigned &id) {
  return fsReady && number(server.arg("id"), 1, 9999, id) && LittleFS.exists(marker(id));
}
String escape(const String &s) {
  String out;
  for (unsigned i = 0; i < s.length(); ++i) {
    char c = s[i];
    if (c == '&') out += F("&amp;");
    else if (c == '<') out += F("&lt;");
    else if (c == '>') out += F("&gt;");
    else if (c == '"') out += F("&quot;");
    else if (c == '\'') out += F("&#39;");
    else out += c;
  }
  return out;
}
String page(const char *title) {
  String h = F("<!doctype html><html lang='de'><head><meta charset='utf-8'><meta name='viewport' content='width=device-width'>"
               "<style>body{font-family:sans-serif;max-width:70em;margin:auto;padding:1em}"
               "td,th{border:1px solid #999;padding:.4em}table{border-collapse:collapse}"
               ".warning{color:#900;font-weight:bold}form{display:inline}</style><title>");
  h += title; h += F("</title></head><body><nav><a href='/'>Experimente</a> | <a href='/help'>Anleitung</a> | <a href='/wifi'>WLAN</a></nav><h1>");
  h += title; h += F("</h1><p>Status: "); h += escape(statusText);
  if (armed) h += receiving ? F(" Empfang läuft; bis zum Ende keine Webseite aufrufen.") : F(" Empfang bereit; wartet auf GL6ACTn und GL6RAM1.");
  h += F("</p>");
  return h;
}
void redirectTo(unsigned id) {
  server.sendHeader("Location", "/?id=" + String(id));
  server.send(303, "text/plain; charset=utf-8", "Zum Experiment");
}
void discard(const String &reason) {
  if (capture) capture.close();
  bool removed = !LittleFS.exists(TEMP) || LittleFS.remove(TEMP);
  armed = receiving = false;
  lineLen = 0;
  target = "";
  statusText = reason;
  if (!removed) statusText += " Die unvollständige Datei konnte nicht entfernt werden; Dateisystemfehler beheben oder ESP neu starten.";
}
bool clearTemp() {
  return !LittleFS.exists(TEMP) || LittleFS.remove(TEMP);
}
void createExperiment() {
  if (!fsReady || armed) { server.send(409, "text/plain; charset=utf-8", "Dateisystem nicht verfügbar oder Empfang vorbereitet."); return; }
  for (unsigned id = 1; id <= 9999; ++id) {
    if (LittleFS.exists(marker(id))) continue;
    // Do not claim an ID if any matching dump exists without its marker.
    bool occupied = false;
    for (unsigned p = 0; p < 3; ++p)
      for (unsigned s = 0; s < 3; ++s)
        for (unsigned a = 0; a < 2; ++a)
          occupied |= activeFor(id, p, s, a) != -1;
    if (occupied) continue;
    File f = LittleFS.open(marker(id), "w");
    if (!f) break;
    bool ok = f.print("RAM persistence v1\n") == 19;
    f.close();
    if (!ok) { statusText = "Experimentkennung konnte nicht geschrieben werden."; server.send(500, "text/plain; charset=utf-8", statusText); return; }
    statusText = "Experiment angelegt. Muster und Szenario auswählen und Referenzempfang vorbereiten.";
    redirectTo(id); return;
  }
  server.send(500, "text/plain; charset=utf-8", "Keine freie Experimentnummer oder Kennung konnte nicht geschrieben werden.");
}
void home() {
  String h = page("RAM-Erhaltung");
  if (!fsReady) h += F("<p class='warning'>LittleFS konnte nicht eingebunden werden. Es wurde nicht formatiert. Flash-Aufteilung prüfen und Daten erhalten.</p>");
  h += F("<p class='warning'>Die Musterwahl 1, 2 oder 3 überschreibt ALLE vier RAM-Bankauswahlen, einschließlich Dateien und Systemdaten. Vorher sichern! Ein Dump ist keine Wiederherstellung.</p>");
  h += F("<p>Einrichtungs-AP: VGLBASIC-Setup, Passwort basic1234; Adresse ");
  h += WiFi.softAPIP().toString();
  if (WiFi.status() == WL_CONNECTED) h += " | WLAN: " + WiFi.localIP().toString();
  h += F(". UART: 9600 Baud. <a href='/help'>Zuerst die vollständige Anleitung lesen.</a></p>");
  if (fsReady && !armed) h += F("<form method='post' action='/new'><button>Neues Experiment</button></form>");
  h += F("<h2>Experimente</h2><ul>");
  if (fsReady) {
    Dir dir = LittleFS.openDir("/");
    while (dir.next()) {
      String name = rootPath(dir.fileName());
      if (name.length() != 11 || !name.startsWith("/rp-") || !name.endsWith(".id")) continue;
      unsigned id;
      if (!number(name.substring(4, 8), 1, 9999, id) || marker(id) != name) continue;
      h += "<li><a href='/?id=" + String(id) + "'>Experiment " + String(id) + "</a></li>";
    }
  }
  h += F("</ul>");
  unsigned id;
  if (experiment(id)) {
    h += "<h2>Experiment " + String(id) + "</h2><p>Jede Zelle enthält genau eine Referenz und einen Danach-Dump. Vorhandene Dumps werden nicht ersetzt. ";
    h += F("Referenzempfang vorbereiten, am Cartridge 1, 2 oder 3 und ENTER wählen: Das Befüllen und die Referenzübertragung erfolgen automatisch. Danach das Szenario ausführen, Danach-Empfang vorbereiten und R drücken. ");
    h += F("Bei Übertragungsfehler dieselbe Phase erneut vorbereiten und mit R senden, ohne neu zu befüllen; zusätzliche Vorgänge dokumentieren. "
           "Wurde nach einer gespeicherten Referenz neu befüllt, darf kein Danach-Dump damit gepaart werden. "
           "Ein neues Experiment benötigt alle neun Paare erneut.</p>");
    h += F("<table><tr><th>Muster</th><th>Szenario</th><th>Referenz</th><th>Danach</th></tr>");
    unsigned complete = 0;
    for (unsigned p = 0; p < 3; ++p) for (unsigned s = 0; s < 3; ++s) {
      h += "<tr><td>" + String(p + 1) + "</td><td>" + scenarioLabels[s] + "</td>";
      for (unsigned a = 0; a < 2; ++a) {
        int active = activeFor(id, p, s, a);
        h += F("<td>");
        if (active >= 0) {
          ++complete;
          String path = dumpPath(id, p, s, a, active);
          h += "<a href='/dump?id=" + String(id) + "&amp;p=" + String(p + 1) + "&amp;s=" + String(s) + "&amp;a=" + String(a) + "'>" + path.substring(1) + "</a>";
        } else if (active == -2) {
          h += F("Widersprüchliche Dateien; Auswertung gesperrt.");
        } else if (!armed && (!a || activeFor(id, p, s, 0) >= 0)) {
          h += "<form method='post' action='/arm'><input type='hidden' name='id' value='" + String(id) +
               "'><input type='hidden' name='p' value='" + String(p + 1) +
               "'><input type='hidden' name='s' value='" + String(s) +
               "'><input type='hidden' name='a' value='" + String(a) +
               "'><button>" + (a ? "Danach-Empfang vorbereiten" : "Referenzempfang vorbereiten") + "</button></form>";
        } else h += a && activeFor(id, p, s, 0) < 0 ? "Zuerst Referenz" : "Warten";
        h += F("</td>");
      }
      h += F("</tr>");
    }
    h += F("</table><p>");
    if (complete == 18 && !armed) h += "<a href='/report?id=" + String(id) + "'>Auswertungsbericht als Text herunterladen</a>";
    else h += String(complete) + "/18 Dumps gespeichert. Für die Auswertung alle neun Paare vervollständigen.";
    h += F("</p>");
    if (armed) h += F("<form method='post' action='/cancel'><button>Wartenden Empfang abbrechen</button></form> (nur vor Übertragungsbeginn)");
  }
  h += F("</body></html>");
  server.send(200, "text/html; charset=utf-8", h);
}
bool args(unsigned &id, unsigned &p, unsigned &s, unsigned &a) {
  if (!experiment(id) || !number(server.arg("p"), 1, 3, p) ||
      !number(server.arg("s"), 0, 2, s) || !number(server.arg("a"), 0, 1, a)) return false;
  --p; return true;
}
void arm() {
  unsigned id, p, s, a;
  if (!args(id, p, s, a)) { server.send(400, "text/plain; charset=utf-8", "Ungültiges Experiment, Muster, Szenario oder ungültige Phase."); return; }
  if (armed || activeFor(id, p, s, a) != -1 ||
      (a && activeFor(id, p, s, 0) < 0)) {
    server.send(409, "text/plain; charset=utf-8", "Empfang bereits vorbereitet, Zieldatei vorhanden oder Referenz fehlt. Nichts wurde überschrieben."); return;
  }
  if (!clearTemp()) { server.send(500, "text/plain; charset=utf-8", "Unvollständige temporäre Aufnahme kann nicht entfernt werden."); return; }
  capture = LittleFS.open(TEMP, "w");
  if (!capture) { server.send(500, "text/plain; charset=utf-8", "Temporäre Aufnahme kann nicht angelegt werden; freien Speicher prüfen."); return; }
  while (Serial.available()) Serial.read();
  captureId = id; capturePattern = p; captureScenario = s; capturePhase = a;
  frame = FrameState(); lineLen = 0; receiving = false; armed = true; lastByte = millis();
  statusText = "Empfang bereit: Muster " + String(p + 1) + " / " + scenarioLabels[s] +
               (a ? " / Danach. Am Cartridge R drücken." :
                " / Referenz. Am Cartridge die passende Zahl 1, 2 oder 3 und ENTER wählen; der Dump wird automatisch gesendet. "
                "Bei Wiederholung einer fehlgeschlagenen Übertragung stattdessen R ohne erneutes Befüllen drücken.");
  redirectTo(id);
}
void cancelCapture() {
  if (!armed || receiving) { server.send(409, "text/plain; charset=utf-8", "Ein bereits laufender Empfang kann hier nicht abgebrochen werden."); return; }
  discard("Empfang abgebrochen; kein Dump gespeichert.");
  server.sendHeader("Location", "/"); server.send(303, "text/plain; charset=utf-8", "Abgebrochen");
}
void serialInput() {
  if (!armed) { while (Serial.available()) Serial.read(); return; }
  if (millis() - lastByte > (receiving ? 30000UL : 3600000UL)) {
    discard("Zeitüberschreitung: Unvollständige Aufnahme verworfen. 9600 Baud und Verkabelung prüfen. Falls bereits befüllt, dieselbe Phase erneut vorbereiten und mit R senden; sonst zuerst das Muster wählen."); return;
  }
  while (armed && Serial.available()) {
    char c = (char)Serial.read();
    lastByte = millis();
    if (lineLen >= sizeof(line)) { discard("Zeile zu lang; Aufnahme verworfen. UART prüfen, dieselbe Phase erneut vorbereiten und mit R senden."); break; }
    line[lineLen++] = c;
    if (c != '\n') continue;
    uint8_t data[BLOCK];
    FrameResult result = frame.accept(line, lineLen, data);
    if (result == FRAME_ERROR) {
      String error;
      if (frame.stage == 0) error = "GL6ACTn-Metadaten der aktiven Bank fehlen oder sind ungültig";
      else if (frame.stage == 1) error = "GL6RAM1 nach den Bankmetadaten fehlt";
      else if (frame.blocks < BLOCKS) error = "Ungültige Reihenfolge, Daten oder CRC bei Block " + String(frame.blocks);
      else error = "END nach allen 256 Blöcken fehlt";
      discard(error + "; Aufnahme verworfen. Cartridge-Firmware, Verkabelung und 9600 Baud prüfen. Falls bereits befüllt, dieselbe Phase erneut vorbereiten und mit R senden; sonst zuerst das Muster wählen."); break;
    } else if (result == FRAME_META) {
      target = dumpPath(captureId, capturePattern, captureScenario, capturePhase, frame.active);
      receiving = true;
    } else if (result == FRAME_BLOCK) {
      if (capture.write(data, BLOCK) != BLOCK) {
        discard("LittleFS-Schreibfehler; Aufnahme verworfen. Freien Speicher prüfen, dieselbe Phase erneut vorbereiten und mit R senden."); break;
      }
    } else if (result == FRAME_DONE) {
      capture.flush();
      bool sizeOK = capture.size() == BYTES;
      capture.close();
      if (!sizeOK || activeFor(captureId, capturePattern, captureScenario, capturePhase) != -1 ||
          !LittleFS.rename(TEMP, target)) {
        discard("Vollständiger Empfang konnte nicht gespeichert werden; kein vorhandener Dump wurde ersetzt. Dateisystem prüfen und dieselbe Phase mit R erneut senden."); break;
      }
      statusText = "Gespeichert: " + target.substring(1) + ". Experiment öffnen und nächsten Schritt ausführen.";
      armed = receiving = false; target = "";
    }
    lineLen = 0;
  }
}
void download() {
  unsigned id, p, s, a;
  if (!args(id, p, s, a)) { server.send(400, "text/plain; charset=utf-8", "Ungültige Auswahl."); return; }
  if (armed) { server.send(409, "text/plain; charset=utf-8", "Empfang vorbereitet; bis zum Abschluss warten."); return; }
  int active = activeFor(id, p, s, a);
  if (active < 0) { server.send(404, "text/plain; charset=utf-8", "Aufnahme fehlt oder ist widersprüchlich."); return; }
  String path = dumpPath(id, p, s, a, active);
  File f = LittleFS.open(path, "r");
  if (!f || f.size() != BYTES) { server.send(404, "text/plain; charset=utf-8", "Dump fehlt oder hat eine ungültige Größe."); return; }
  server.sendHeader("Content-Disposition", "attachment; filename=\"" + path.substring(1) + "\"");
  server.streamFile(f, "application/octet-stream"); f.close();
}

void report() {
  unsigned id;
  if (!experiment(id)) { server.send(400, "text/plain; charset=utf-8", "Ungültiges Experiment."); return; }
  if (armed) { server.send(409, "text/plain; charset=utf-8", "Empfang vorbereitet; bis zum Abschluss warten."); return; }
  uint8_t (*maps)[BYTES / 8] = (uint8_t (*)[BYTES / 8])malloc(3 * BYTES / 8);
  uint8_t *ambiguous = (uint8_t *)calloc(BYTES / 8, 1);
  if (!maps || !ambiguous) {
    free(maps); free(ambiguous); server.send(500, "text/plain; charset=utf-8", "Nicht genug Arbeitsspeicher für die Auswertung."); return;
  }
  memset(maps, 0xff, 3 * BYTES / 8);
  uint32_t beforeCounts[3][3] = {}, afterCounts[3][3] = {}, pairCounts[3][3] = {};
  int activeBanks[3][3][2];
  uint8_t activeMask[3] = {};
  bool ok = true;
  for (unsigned p = 0; p < 3 && ok; ++p) for (unsigned s = 0; s < 3 && ok; ++s) {
    for (unsigned a = 0; a < 2; ++a) {
      activeBanks[p][s][a] = activeFor(id, p, s, a);
      if (activeBanks[p][s][a] < 0) ok = false;
      else activeMask[s] |= 1u << activeBanks[p][s][a];
    }
    if (!ok) break;
    File before = LittleFS.open(dumpPath(id, p, s, 0, activeBanks[p][s][0]), "r");
    File after = LittleFS.open(dumpPath(id, p, s, 1, activeBanks[p][s][1]), "r");
    if (!before || !after || before.size() != BYTES || after.size() != BYTES) ok = false;
    for (unsigned off = 0; off < BANK_SIZE && ok; off += BLOCK) {
      uint8_t b[4][BLOCK], a[4][BLOCK];
      for (unsigned bank = 0; bank < 4 && ok; ++bank) {
        unsigned pos = bank * BANK_SIZE + off;
        ok = before.seek(pos, SeekSet) && after.seek(pos, SeekSet) &&
             before.read(b[bank], BLOCK) == BLOCK && after.read(a[bank], BLOCK) == BLOCK;
      }
      for (unsigned i = 0; i < BLOCK && ok; ++i) {
        uint8_t bv[4], av[4];
        for (unsigned bank = 0; bank < 4; ++bank) { bv[bank] = b[bank][i]; av[bank] = a[bank][i]; }
        compareOffset(maps, ambiguous, s, p, off + i, bv, av,
                      beforeCounts[p][s], afterCounts[p][s], pairCounts[p][s]);
      }
      yield();
    }
    if (before) before.close();
    if (after) after.close();
  }
  if (!ok) {
    free(maps); free(ambiguous);
    server.send(400, "text/plain; charset=utf-8", "Die Auswertung benötigt 18 vollständige, lesbare Dumps mit je 32768 Bytes. Kein Ergebnis erstellt."); return;
  }
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.sendHeader("Content-Disposition", "attachment; filename=\"rp-" + String(id) + "-report.txt\"");
  server.send(200, "text/plain; charset=utf-8", "");
  String out;
  out.reserve(1400);
  out += "RAM-Erhaltung, Experiment " + String(id) + "\n"
         "Muster: p1=lo XOR bank; p2=hi XOR bank XOR 55; p3=hi XOR lo XOR bank XOR AA (hex).\n"
         "Nur Kandidaten unter genau diesen Abläufen; kein Nachweis für freien, unabhängigen oder batteriegepufferten RAM.\n"
         "OFF bei unveränderter Versorgung beweist keine Batterieerhaltung. Programm- und Cartridge-Start verändern RAM.\n"
         "In jedem Dump aktive Bankauswahlen werden im jeweiligen Szenario und beim Gesamtergebnis ausgeschlossen.\n"
         "Mögliche Bankspiegelungen: Gleiche Referenzbytes an gleicher Position in zwei Banken ODER ein Referenzbyte,\n"
         "das zum erwarteten Muster einer anderen Bank passt, markieren beide Auswahlen als unklar in allen Szenarien.\n"
         "Auch zufällige Übereinstimmungen werden ausgeschlossen. Dieser vorsichtige Test kann Spiegelungen übersehen;\n"
         "eine Abweichung beweist keinen Erhaltungsverlust. Bankunabhängigkeit gesondert untersuchen.\n\n";
  for (unsigned p = 0; p < 3; ++p) for (unsigned s = 0; s < 3; ++s) {
    out += "Muster " + String(p + 1) + " / " + scenarioLabels[s] + ": " +
           dumpPath(id, p, s, 0, activeBanks[p][s][0]).substring(1) + " -> " +
           dumpPath(id, p, s, 1, activeBanks[p][s][1]).substring(1) +
           "\n  Aktive Bank bei Referenz: " + String(activeBanks[p][s][0]) +
           "; danach: " + String(activeBanks[p][s][1]) +
           "\n  Referenz wie erwartet: " + String(beforeCounts[p][s]) +
           "; danach wie erwartet: " + String(afterCounts[p][s]) +
           "; beide wie erwartet: " + String(pairCounts[p][s]) + " / 32768 (roh, einschließlich unklarer Bytes)\n";
    if (out.length() > 900) { server.sendContent(out); out = ""; yield(); }
  }
  uint32_t perScenario[3] = {}, total = 0, inconclusive = 0;
  uint8_t allActive = activeMask[0] | activeMask[1] | activeMask[2];
  for (unsigned pos = 0; pos < BYTES; ++pos) {
    if (mapBit(ambiguous, pos)) ++inconclusive;
    for (unsigned s = 0; s < 3; ++s)
      if (candidate(maps, ambiguous, activeMask[s], pos, s)) ++perScenario[s];
    if (candidate(maps, ambiguous, allActive, pos, -1)) ++total;
  }
  out += "\nSzenario-Kandidaten (alle drei Muster, beide Phasen, ohne aktive Banken und unklare Bytes):\n";
  for (unsigned s = 0; s < 3; ++s)
    out += "  " + String(scenarioLabels[s]) + ": " + String(perScenario[s]) +
           " / 32768; Bitmaske ausgeschlossener aktiver Banken: " + String(activeMask[s], HEX) + "\n";
  out += "Unklare mögliche Spiegelungen: " + String(inconclusive) + " / 32768 Bankauswahl-Bytes\n";
  out += "Kandidaten mit Treffer in allen neun Paaren: " + String(total) + " / 32768\n";
  CandidateRange longest[4], overall;
  for (unsigned bank = 0; bank < BANKS; ++bank) {
    longest[bank] = longestBankRange(maps, ambiguous, allActive, bank);
    if (longest[bank].length > overall.length) overall = longest[bank];
    if (longest[bank].length) {
      char summary[112];
      snprintf(summary, sizeof(summary), "Längster Bereich Bank %u: %04X-%04X (%u Bytes)\n",
               bank, 0xc000 + longest[bank].start,
               0xc000 + longest[bank].start + longest[bank].length - 1, longest[bank].length);
      out += summary;
    } else out += "Längster Bereich Bank " + String(bank) + ": keiner\n";
    yield();
  }
  if (overall.length) {
    char summary[128];
    snprintf(summary, sizeof(summary), "Längster Bereich insgesamt: Bank %u, %04X-%04X (%u Bytes)\n",
             overall.bank, 0xc000 + overall.start, 0xc000 + overall.start + overall.length - 1, overall.length);
    out += summary;
  } else out += "Längster Bereich insgesamt: keiner\n";
  out += overall.length >= 32 ? "Mindestens 32 zusammenhängende Kandidaten-Bytes: ja.\n" :
                                "Mindestens 32 zusammenhängende Kandidaten-Bytes: nein.\n";
  out += "Auch ein Bereich mit mindestens 32 Bytes ist kein Nachweis für sichere Nutzung oder Unabhängigkeit.\n";
  server.sendContent(out); out = "";
  for (unsigned bank = 0; bank < 4; ++bank) {
    unsigned begin = bank * BANK_SIZE, end = begin + BANK_SIZE;
    uint32_t count = 0, uncertain = 0;
    for (unsigned pos = begin; pos < end; ++pos) {
      if (mapBit(ambiguous, pos)) ++uncertain;
      if (candidate(maps, ambiguous, allActive, pos, -1)) ++count;
    }
    out += "\nBank " + String(bank) + ": " + String(count) + " Kandidaten, " +
           String(uncertain) + " Bytes mit möglicher Spiegelung / 8192" +
           ((allActive & (1u << bank)) ? "; gesamte Bank ausgeschlossen: in mindestens einem Dump aktiv\n" : "\n");
    // Print both candidate and ambiguous ranges without crossing bank boundaries.
    for (unsigned kind = 0; kind < 2; ++kind) {
      out += kind ? "  Mögliche Spiegelungen/unklare Bereiche:\n" : "  Kandidatenbereiche:\n";
      for (unsigned pos = begin; pos < end;) {
        bool match = kind ? mapBit(ambiguous, pos) :
          candidate(maps, ambiguous, allActive, pos, -1);
        if (!match) { ++pos; continue; }
        unsigned start = pos++;
        while (pos < end) {
          match = kind ? mapBit(ambiguous, pos) :
            candidate(maps, ambiguous, allActive, pos, -1);
          if (!match) break;
          ++pos;
        }
        char range[55];
        snprintf(range, sizeof(range), "    %04X-%04X (%u Bytes)\n",
                 0xc000 + start - begin, 0xc000 + pos - 1 - begin, pos - start);
        out += range;
        if (out.length() > 900) { server.sendContent(out); out = ""; yield(); }
      }
      yield();
    }
    if (out.length()) { server.sendContent(out); out = ""; }
  }
  server.sendContent("");
  free(maps); free(ambiguous);
}

String wifiPath(unsigned n) {
  char path[24]; snprintf(path, sizeof(path), "/rp-wifi-%04u.txt", n); return String(path);
}
void loadWifi() {
  unsigned latest = 0;
  Dir dir = LittleFS.openDir("/");
  while (dir.next()) {
    String name = rootPath(dir.fileName());
    if (name.length() != 17 || !name.startsWith("/rp-wifi-") || !name.endsWith(".txt")) continue;
    unsigned n;
    if (number(name.substring(9, 13), 1, 9999, n) && wifiPath(n) == name && n > latest) latest = n;
  }
  if (!latest) return;
  File f = LittleFS.open(wifiPath(latest), "r");
  if (!f) return;
  String ssid = f.readStringUntil('\n'), pass = f.readStringUntil('\n');
  f.close();
  if (ssid.length()) WiFi.begin(ssid.c_str(), pass.c_str());
}
void wifiForm() {
  String h = page("WLAN");
  h += F("<p>Der Einrichtungs-Access-Point bleibt aktiv. Optional kann der ESP mit einem WLAN verbunden werden. "
         "Zugangsdaten werden im Klartext auf LittleFS gespeichert. AP und Weboberfläche haben keine zusätzliche Benutzeranmeldung: "
         "Nur in einem vertrauenswürdigen Netzwerk verwenden und den Netzwerkzugang entsprechend schützen.</p>"
         "<form method='post' action='/wifi'><label>SSID <input name='ssid' maxlength='32' required></label> "
         "<label>Passwort <input type='password' name='pass' maxlength='63'></label> <button>Speichern und verbinden</button></form></body></html>");
  server.send(200, "text/html; charset=utf-8", h);
}
void wifiSave() {
  String ssid = server.arg("ssid"), pass = server.arg("pass");
  if (!fsReady || armed) { server.send(409, "text/plain; charset=utf-8", "Dateisystem nicht verfügbar oder Empfang vorbereitet."); return; }
  if (!ssid.length() || ssid.length() > 32 || pass.length() > 63 ||
      ssid.indexOf('\n') >= 0 || ssid.indexOf('\r') >= 0 ||
      pass.indexOf('\n') >= 0 || pass.indexOf('\r') >= 0) {
    server.send(400, "text/plain; charset=utf-8", "Ungültige WLAN-Zugangsdaten."); return;
  }
  unsigned n = 1;
  while (n <= 9999 && LittleFS.exists(wifiPath(n))) ++n;
  const char *tmp = "/rp-wifi.tmp";
  if (n > 9999 || (LittleFS.exists(tmp) && !LittleFS.remove(tmp))) {
    server.send(500, "text/plain; charset=utf-8", "WLAN-Einstellungen können nicht vorbereitet werden."); return;
  }
  File f = LittleFS.open(tmp, "w");
  if (!f) { server.send(500, "text/plain; charset=utf-8", "WLAN-Einstellungen können nicht gespeichert werden."); return; }
  bool ok = f.print(ssid + "\n" + pass + "\n") == ssid.length() + pass.length() + 2;
  f.close();
  if (!ok || LittleFS.exists(wifiPath(n)) || !LittleFS.rename(tmp, wifiPath(n))) {
    LittleFS.remove(tmp); server.send(500, "text/plain; charset=utf-8", "WLAN-Einstellungen konnten nicht übernommen werden."); return;
  }
  WiFi.begin(ssid.c_str(), pass.c_str());
  statusText = "WLAN-Einstellungen gespeichert; Verbindung wird aufgebaut. Der Einrichtungs-AP bleibt erreichbar.";
  server.sendHeader("Location", "/wifi"); server.send(303, "text/plain; charset=utf-8", "Gespeichert");
}
void help() {
  String h = page("Ausführliche Anleitung");
  h += F("<p class='warning'>Die Musterwahl 1, 2 oder 3 überschreibt alle vier RAM-Bankauswahlen, möglicherweise auch Dateien, Bildschirm und Systemdaten. "
         "Vorher alles sichern und nur Geräte mit entbehrlichen Daten verwenden. Ein ESP-Dump ist keine Wiederherstellung. "
         "Hardwareverhalten und Bankzuordnung sind nicht nachgewiesen.</p>"
         "<ol><li>Den eigenständigen Sketch für ESP8266 D1 mini mit 4 MB Flash und 3 MB LittleFS flashen. "
         "Ein Dateisystem mit Daten nicht löschen oder formatieren. Cartridge-TX mit ESP-RX bei kompatiblem 3,3-V-Pegel und gemeinsamer Masse verbinden; "
         "keine inkompatiblen Spannungen anschließen. Die Übertragung verwendet 9600 Baud. "
         "Mit VGLBASIC-Setup, Passwort basic1234, verbinden und <a href='http://192.168.4.1/'>192.168.4.1</a> öffnen. "
         "Optionales WLAN wird auf der WLAN-Seite eingerichtet.</li>"
         "<li>Ein neues Experiment anlegen. Neun Zellen stehen für Muster 1/2/3 und Szenario Aus/Ein (off), BASIC (basic) oder Textverarbeitung (editor). "
         "Für jede Zelle zuerst am ESP <b>Referenzempfang vorbereiten</b>. Dann im Menü des eigenständigen Cartridges "
         "die zur Zelle passende Zahl 1, 2 oder 3 wählen und ENTER drücken. Nach dem Befüllen wird die Referenz automatisch gesendet. "
         "Während der Übertragung (bei 9600 Baud rund 73 Sekunden) keine Webseite aufrufen und nicht trennen. "
         "Danach das Experiment neu laden und Erfolgsmeldung sowie Referenz-Downloadlink prüfen.</li>"
         "<li>Genau das gewählte Szenario durchführen: Aus/Ein (off) = mit eingesetztem Cartridge ausschalten und wieder einschalten; "
         "BASIC (basic) = ausschalten, Cartridge entfernen, einschalten und internes BASIC mit entbehrlichen Daten benutzen; "
         "Textverarbeitung (editor) = getrennt ausschalten, Cartridge entfernen, einschalten und die interne Textverarbeitung mit entbehrlichen Daten benutzen. "
         "Bei BASIC/Textverarbeitung vor dem Wiedereinsetzen ausschalten und anschließend das Cartridge starten. Niemals unter Spannung wechseln. "
         "Hauptversorgung und Batterien unverändert lassen und alle Vorgänge gesondert notieren.</li>"
         "<li>In derselben Zelle <b>Danach-Empfang vorbereiten</b> und am Cartridge R drücken. Warten und den gespeicherten Downloadlink prüfen. "
         "Für alle neun Zellen den gesamten Ablauf mit erneutem Befüllen durch die jeweils passende Zahl wiederholen. "
         "Die 18 Links liefern rohe Binärdumps in Bankreihenfolge; vorhandene Dumps können hier weder ersetzt noch gelöscht werden.</li>"
         "<li>Bei fehlgeschlagener Übertragung dieselbe noch freie Phase erneut vorbereiten und mit R erneut senden, ohne das Muster neu zu schreiben. "
         "Falls das Muster noch gar nicht befüllt wurde, zuerst den Referenzempfang vorbereiten und die passende Zahl mit ENTER wählen. "
         "Zusätzliche Starts, R-Aufrufe und andere Vorgänge dokumentieren; sie können den RAM beeinflussen. "
         "Nach erneutem Befüllen darf eine bereits gespeicherte Referenz nicht mit einem neuen Danach-Dump gepaart werden. "
         "Dafür ein neues Experiment vollständig durchführen: Alle neun Paare müssen darin neu aufgenommen werden; andere Zellen werden nicht übernommen.</li>"
         "<li>Sind alle 18 Dumps vorhanden, den Textbericht herunterladen. Erwartungswerte für C000-DFFF: "
         "Muster 1: Adress-Low XOR Bank; Muster 2: Adress-High XOR Bank XOR 55; "
         "Muster 3: Adress-High XOR Adress-Low XOR Bank XOR AA (hexadezimal). "
         "Der Bericht zählt pro Szenario und listet Bankbereiche mit Treffern in allen neun Paaren; "
         "er nennt die längsten Kandidatenbereiche und ob mindestens 32 zusammenhängende Bytes vorhanden sind. "
         "Die für jeden Dump gemeldete aktive Bank wird ausgeschlossen. "
         "Gleiche Referenzbytes an entsprechenden Positionen oder Referenzbytes passend zum Muster einer anderen Bank "
         "markieren beide Auswahlen als mögliche Spiegelung und schließen sie als unklar aus. "
         "Der Test kann Spiegelungen übersehen und beweist weder physische Unabhängigkeit noch freien oder batteriegepufferten Speicher. "
         "Abweichungen beweisen keinen Erhaltungsverlust. Interne Programme umfassen auch Aus/Ein und Cartridge-Starts. "
         "Vor einer Nutzung unabhängige Hardwaretests wiederholen.</li></ol>"
         "<p>Erforderlich sind GL6ACTn (n 0-3), unmittelbar danach GL6RAM1, alle 256 geordneten Blöcke mit beiden passenden CRCs und END. "
         "Fehler, Zeitüberschreitung, Neustart oder Stromausfall verwerfen den Teildump; gespeicherte Dumps und Experimentkennungen bleiben erhalten. "
         "Nach ESP-Neustart das Experiment aus der Liste öffnen und den Empfang erneut vorbereiten. "
         "LittleFS wird bei Einbindungsfehlern nicht automatisch formatiert; Speicherprobleme ohne Datenlöschung beheben.</p></body></html>");
  server.send(200, "text/html; charset=utf-8", h);
}
void setup() {
  Serial.begin(9600);
  Serial.setRxBufferSize(1024);
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("VGLBASIC-Setup", "basic1234");
  LittleFS.setConfig(LittleFSConfig(false));
  fsReady = LittleFS.begin();
  if (fsReady) {
    if (!clearTemp()) statusText = "Unterbrochene Aufnahme konnte nicht entfernt werden; Empfänge bleiben bis zur Behebung gesperrt.";
    loadWifi();
  } else statusText = "LittleFS konnte nicht eingebunden werden; keine automatische Formatierung.";
  MDNS.begin("vglbasic");
  server.on("/", HTTP_GET, home);
  server.on("/new", HTTP_POST, createExperiment);
  server.on("/arm", HTTP_POST, arm);
  server.on("/cancel", HTTP_POST, cancelCapture);
  server.on("/dump", HTTP_GET, download);
  server.on("/report", HTTP_GET, report);
  server.on("/wifi", HTTP_GET, wifiForm);
  server.on("/wifi", HTTP_POST, wifiSave);
  server.on("/help", HTTP_GET, help);
  server.begin();
}
void loop() {
  serialInput();
  if (!receiving) server.handleClient();
  MDNS.update();
}
