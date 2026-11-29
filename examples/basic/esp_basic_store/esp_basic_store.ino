/*
	ESP BASIC Store
	===============

	A serial-attached "program store" for VGL BASIC (examples/basic/basic.c).

	Connects to the GL6000SL's parallel port the same way as softuart.h
	(see examples/basic/README.md / include/arch/gl6000sl/softserial.h for
	wiring) and passively listens for the tiny CSAVE/CLOAD protocol:

		'S' '0'-'9'  <text lines...>  0x1A     - CSAVE: store into slot N
		'L' '0'-'9'                            - CLOAD: send slot N back,
		                                          <text lines...> 0x1A

	i.e. exactly what basic.c's do_csave()/do_cload() already send/expect -
	no changes needed on the VGL side beyond the slot-number support that
	was added alongside this sketch.

	On ESP8266/ESP32: 10 slots are kept as files in LittleFS (persists
	across power loss) and a small web UI lets you view/edit/download/
	delete each slot from a browser. WiFi starts in AP mode (so you can
	always reach it even with no existing WiFi around) and additionally
	joins your WLAN as a station if credentials were saved via the "/wifi"
	page - both at the same time (WIFI_AP_STA).

	On a plain AVR Arduino (Uno/Nano/Mega, no WiFi hardware): the sketch
	still compiles and still speaks the same serial protocol, but falls
	back to a much smaller EEPROM-backed store (a handful of short
	programs) and has no web UI - there is no way around that without
	extra hardware (WiFi shield/SD card), see README.md.

	The serial timing and wiring have not yet been tested on real hardware.
*/

#define SERIAL_BAUD 9600	// Must match SOFTUART_BAUD in examples/basic/basic.c
#define SERIAL_EOF 0x1a		// Must match SERIAL_EOF in examples/basic/basic.c
#define NUM_SLOTS 10

#if defined(ESP8266)
	#include <ESP8266WiFi.h>
	#include <ESP8266WebServer.h>
	#include <ESP8266mDNS.h>
	#include <LittleFS.h>
	#define WebServerClass ESP8266WebServer
	#define WIFI_CAPABLE 1
#elif defined(ESP32)
	#include <WiFi.h>
	#include <WebServer.h>
	#include <ESPmDNS.h>
	#include <LittleFS.h>
	#define WebServerClass WebServer
	#define WIFI_CAPABLE 1
#else
	// Plain AVR (Uno/Nano/Mega/...): no WiFi hardware, no filesystem.
	#include <EEPROM.h>
	#define WIFI_CAPABLE 0
#endif

#if WIFI_CAPABLE

#define SLOT_MAX_LEN 4096	// text representation can be larger than BASIC's 2048-byte RAM
#define AP_SSID "VGLBASIC-Setup"
#define AP_PASS "basic1234"	// must be >=8 chars for a WPA2 AP
#define WIFI_CREDS_FILE "/wifi.txt"
#define SERIAL_RX_TIMEOUT_MS 5000	// abort a stuck CSAVE if the VGL goes quiet mid-transfer

WebServerClass server(80);
String transferStatus = "Noch keine Uebertragung.";
bool filesystemReady = false;

String escapeHtml(const String &text) {
	String result;
	for (size_t i = 0; i < text.length(); i++) {
		char c = text[i];
		if (c == '&') result += F("&amp;");
		else if (c == '<') result += F("&lt;");
		else if (c == '>') result += F("&gt;");
		else if (c == '"') result += F("&quot;");
		else if (c == '\'') result += F("&#39;");
		else result += c;
	}
	return result;
}

int requestedSlot() {
	if (!server.hasArg("n")) return -1;
	String value = server.arg("n");
	if (value.length() != 1 || value[0] < '0' || value[0] > '9') return -1;
	return value[0] - '0';
}

String slotPath(int n) {
	return "/slot" + String(n) + ".bas";
}

size_t slotSize(int n) {
	File f = LittleFS.open(slotPath(n), "r");
	if (!f) return 0;
	size_t s = f.size();
	f.close();
	return s;
}

// ---- WiFi ------------------------------------------------------------

void loadAndConnectWifi() {
	File f = LittleFS.open(WIFI_CREDS_FILE, "r");
	if (!f) return;
	String ssid = f.readStringUntil('\n');
	String pass = f.readStringUntil('\n');
	f.close();
	if (ssid.endsWith("\r")) ssid.remove(ssid.length() - 1);
	if (pass.endsWith("\r")) pass.remove(pass.length() - 1);
	if (ssid.length() == 0) return;
	WiFi.begin(ssid.c_str(), pass.c_str());
}

bool saveWifiCreds(const String &ssid, const String &pass) {
	File f = LittleFS.open(WIFI_CREDS_FILE, "w");
	if (!f) return false;
	bool ok = f.println(ssid) == ssid.length() + 2;
	ok = (f.println(pass) == pass.length() + 2) && ok;
	f.close();
	return ok;
}

// ---- Web UI ------------------------------------------------------------

String htmlHeader(const String &title) {
	String h = "<!DOCTYPE html><html><head><meta charset='utf-8'>";
	h += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
	h += "<title>" + title + "</title><style>body{font-family:sans-serif;max-width:60em;margin:auto;padding:1em}"
	     "textarea{width:100%;font-family:monospace}table{border-collapse:collapse}"
	     "td,th{border:1px solid #888;padding:.4em}code,pre{background:#eee}</style></head><body>";
	h += "<h2>" + title + "</h2>";
	h += "<nav><a href='/'>Programme</a> | <a href='/wifi'>WLAN</a> | "
	     "<a href='/hilfe'>BASIC und Anschluss</a></nav>";
	return h;
}

void handleRoot() {
	String h = htmlHeader("VGL BASIC Store");

	h += "<p>AP: <b>" AP_SSID "</b> (" + WiFi.softAPIP().toString() + ")";
	if (WiFi.status() == WL_CONNECTED) {
		h += " | WLAN: <b>" + escapeHtml(WiFi.SSID()) + "</b> (" + WiFi.localIP().toString() + ")";
	} else {
		h += " | WLAN: not connected (<a href='/wifi'>set up</a>)";
	}
	h += "</p><p>Letzte Uebertragung: " + escapeHtml(transferStatus) + "</p><table>";
	h += "<tr><th>Slot</th><th>Size</th><th>Actions</th></tr>";
	for (int i = 0; i < NUM_SLOTS; i++) {
		size_t sz = slotSize(i);
		h += "<tr><td>" + String(i) + "</td><td>";
		h += (sz > 0) ? (String(sz) + " bytes") : "empty";
		h += "</td><td>";
		h += "<a href='/slot?n=" + String(i) + "'>Edit</a> | ";
		h += "<a href='/slot?n=" + String(i) + "&download=1'>Download</a> | ";
		h += "<form style='display:inline' method='POST' action='/delete?n=" + String(i) +
		     "' onsubmit=\"return confirm('Slot " + String(i) + " loeschen?')\">"
		     "<button>Loeschen</button></form>";
		h += "</td></tr>";
	}
	h += "</table>";
	h += "<p>Serial protocol (from VGL BASIC): <code>CSAVE n</code> stores the "
	     "current program into slot n, <code>CLOAD n</code> sends it back. "
	     "n defaults to 0 if omitted.</p>";
	h += "</body></html>";
	server.send(200, "text/html", h);
}

// CLOAD executes each received line, so reject immediate commands and overlong lines.
bool normalizeProgram(const String &input, String &output, String &error) {
	size_t start = 0;
	unsigned long previous = 0;
	size_t ram = 2;
	output = "";
	while (start < input.length()) {
		int end = input.indexOf('\n', start);
		if (end < 0) end = input.length();
		String line = input.substring(start, end);
		if (line.endsWith("\r")) line.remove(line.length() - 1);
		start = end + 1;
		if (!line.length()) continue;
		if (line.length() > 79) { error = "Zeile laenger als 79 Zeichen."; return false; }
		size_t i = 0;
		while (i < line.length() && line[i] == ' ') i++;
		unsigned long number = 0;
		size_t digits = i;
		while (i < line.length() && line[i] >= '0' && line[i] <= '9') {
			number = number * 10 + line[i++] - '0';
			if (number > 32767) { error = "Zeilennummer muss zwischen 1 und 32767 liegen."; return false; }
		}
		if (i == digits || number == 0 || number <= previous) {
			error = "Alle Zeilen brauchen aufsteigende, eindeutige Zeilennummern."; return false;
		}
		while (i < line.length() && line[i] == ' ') i++;
		if (i == line.length()) { error = "Leere BASIC-Zeile."; return false; }
		for (size_t j = 0; j < line.length(); j++) {
			if (line[j] < 32 || line[j] > 126) { error = "Nur ASCII-Zeichen verwenden."; return false; }
		}
		ram += 3 + line.length() - i;
		if (ram > 2048 || output.length() + line.length() + 1 > SLOT_MAX_LEN) {
			error = "Programm passt nicht in den BASIC-Speicher."; return false;
		}
		output += line;
		output += '\n';
		previous = number;
	}
	return true;
}

bool writeSlot(int n, const String &content) {
	const String temp = "/slot.tmp";
	File f = LittleFS.open(temp, "w");
	if (!f) return false;
	bool ok = f.write((const uint8_t *)content.c_str(), content.length()) == content.length();
	f.close();
	if (!ok) { LittleFS.remove(temp); return false; }
	if (!LittleFS.rename(temp, slotPath(n))) { LittleFS.remove(temp); return false; }
	return true;
}

void handleSlot() {
	int n = requestedSlot();
	if (n < 0) { server.send(400, "text/plain", "Ungueltiger Slot"); return; }

	if (server.method() == HTTP_POST) {
		if (!server.hasArg("content")) { server.send(400, "text/plain", "Inhalt fehlt"); return; }
		String normalized, error;
		if (!normalizeProgram(server.arg("content"), normalized, error)) {
			server.send(400, "text/plain; charset=utf-8", error + " Bitte zurueckgehen; Eingabe bleibt im Browser.");
			return;
		}
		if (!writeSlot(n, normalized)) { server.send(500, "text/plain", "Speichern fehlgeschlagen"); return; }
		server.sendHeader("Location", "/slot?n=" + String(n));
		server.send(303);
		return;
	}

	File f = LittleFS.open(slotPath(n), "r");
	String content = "";
	if (f) {
		content = f.readString();
		f.close();
	}

	if (server.hasArg("download")) {
		server.sendHeader("Content-Disposition", "attachment; filename=slot" + String(n) + ".bas");
		server.send(200, "text/plain", content);
		return;
	}

	String h = htmlHeader("Slot " + String(n));
	h += "<form method='POST' action='/slot?n=" + String(n) + "'>";
	h += "<textarea name='content' rows='20' cols='60' style='font-family:monospace'>";
	// Content is stored as plain text (same format as LIST); escape for HTML display
	h += escapeHtml(content);
	h += "</textarea><br><input type='submit' value='Save'></form>";
	h += "<p><a href='/'>&laquo; back</a></p></body></html>";
	server.send(200, "text/html", h);
}

void handleDelete() {
	int n = requestedSlot();
	if (n < 0) { server.send(400, "text/plain", "Ungueltiger Slot"); return; }
	if (LittleFS.exists(slotPath(n)) && !LittleFS.remove(slotPath(n))) {
		server.send(500, "text/plain", "Loeschen fehlgeschlagen"); return;
	}
	server.sendHeader("Location", "/");
	server.send(303);
}

void handleWifiForm() {
	String h = htmlHeader("WLAN einrichten");
	h += "<p>Ein Netzwerk auswaehlen oder SSID manuell eingeben. Scan dauert einige Sekunden.</p>";
	h += "<form method='POST' action='/wifi'>";
	h += "Netzwerk: <select name='selected'><option value=''>Manuell</option>";
	int count = WiFi.scanNetworks();
	for (int i = 0; i < count; i++) {
		String ssid = escapeHtml(WiFi.SSID(i));
		h += "<option value=\"" + ssid + "\">" + ssid + " (" + String(WiFi.RSSI(i)) + " dBm)</option>";
	}
	WiFi.scanDelete();
	if (count < 0) h += "</select><p>WLAN-Scan fehlgeschlagen; SSID manuell eingeben.</p>";
	else h += "</select>";
	h += "<br>Manuelle SSID: <input name='ssid' maxlength='32'><br>";
	h += "Password: <input name='pass' type='password'><br>";
	h += "<input type='submit' value='Connect'></form>";
	h += "<p>Joins your WLAN in addition to keeping the <b>" AP_SSID "</b> "
	     "access point active, so this page stays reachable either way.</p>";
	h += "<p><a href='/'>&laquo; back</a></p></body></html>";
	server.send(200, "text/html", h);
}

void handleWifiSave() {
	String ssid = server.arg("ssid");
	String pass = server.arg("pass");
	if (!ssid.length()) ssid = server.arg("selected");
	if (!ssid.length() || ssid.length() > 32 || pass.length() > 63 ||
	    (pass.length() > 0 && pass.length() < 8) ||
	    ssid.indexOf('\n') >= 0 || ssid.indexOf('\r') >= 0 ||
	    pass.indexOf('\n') >= 0 || pass.indexOf('\r') >= 0) {
		server.send(400, "text/plain", "Ungueltige WLAN-Zugangsdaten"); return;
	}
	if (!saveWifiCreds(ssid, pass)) { server.send(500, "text/plain", "WLAN-Speicherung fehlgeschlagen"); return; }
	WiFi.begin(ssid.c_str(), pass.c_str());
	server.sendHeader("Location", "/");
	server.send(303);
}

void handleHelp() {
	String h = htmlHeader("BASIC-Befehle und Anschluss");
	h += F("<h3>BASIC-Kurzanleitung</h3><p>Zeilen nummerieren, z.B. "
	       "<code>10 PRINT \"HALLO\"</code>. CSAVE n speichert, CLOAD n laedt "
	       "Slot 0-9; ohne Nummer Slot 0. CLOAD ersetzt das aktuelle Programm.</p>"
	       "<table><tr><th>Befehl</th><th>Funktion</th></tr>"
	       "<tr><td>RUN / LIST / NEW / EDIT n</td><td>Ausfuehren / anzeigen / loeschen / bearbeiten</td></tr>"
	       "<tr><td>SAVE / LOAD</td><td>Fluechtige RAM-Sicherung, kein Flash</td></tr>"
	       "<tr><td>CSAVE n / CLOAD n</td><td>Externen Slot speichern / laden</td></tr>"
	       "<tr><td>LET A=... / A=...</td><td>Variable A bis Z zuweisen</td></tr>"
	       "<tr><td>PRINT / INPUT</td><td>Ausgabe / Zahleneingabe</td></tr>"
	       "<tr><td>IF ... THEN ... [ELSE ...]</td><td>Bedingung</td></tr>"
	       "<tr><td>GOTO / GOSUB / RETURN</td><td>Sprung / Unterprogramm</td></tr>"
	       "<tr><td>FOR ... TO ... STEP ... / NEXT</td><td>Schleife</td></tr>"
	       "<tr><td>REM / END / STOP / :</td><td>Kommentar / Ende / Anweisungen trennen</td></tr>"
	       "<tr><td>PEEK(a) / POKE a,v</td><td>Speicher lesen / schreiben</td></tr>"
	       "<tr><td>CLS / PLOT x,y[,c] / LINE x0,y0,x1,y1</td><td>Grafik</td></tr>"
	       "<tr><td>DEFSP n,row,hex / DRASP n,x,y / MOVSP n,x,y</td><td>Sprites</td></tr>"
	       "<tr><td>SPX(n) / SPY(n) / SPRITEX(n) / SPRITEY(n)</td><td>Sprite-Position</td></tr>"
	       "<tr><td>SOUND f,l / BEEP / PAUSE n</td><td>Ton und Pause</td></tr>"
	       "<tr><td>RND(n) / ABS(n) / KEY()</td><td>Zufall / Betrag / Taste</td></tr>"
	       "<tr><td>+ - * / MOD = &lt;&gt; &lt; &gt; &lt;= &gt;=</td><td>Rechnen und Vergleich</td></tr></table>"
	       "<h3>Wemos D1 mini und GL6000SL</h3><p>Nur spannungsfrei verbinden. "
	       "Die Steckernummerierung vor Anschluss anhand des Steckers pruefen; "
	       "die folgende Belegung stammt aus den VGLDK-Softserial-Notizen.</p>"
	       "<table><tr><th>D1 mini</th><th>GL6000SL Parallelport (DB25)</th></tr>"
	       "<tr><td>RX / GPIO3</td><td>Pin 2-9 (D0-D7), ueber 5V-zu-3.3V-Pegelwandler</td></tr>"
	       "<tr><td>TX / GPIO1</td><td>Pin 11 BUSY, ueber passenden Pegelwandler</td></tr>"
	       "<tr><td>GND</td><td>Pin 18-25 GND</td></tr></table>"
	       "<p>ESP-Eingaenge sind nicht 5V-tolerant! Geeigneten Pegelwandler verwenden. "
	       "Ob ein direktes 3.3V-Signal an BUSY sicher als HIGH erkannt wird, ist am Geraet zu pruefen; "
	       "ggf. geeigneten 3.3V-zu-5V-Treiber verwenden. Keine 5V-Leitung direkt an RX. "
	       "Bei SparkFun BOB-12009 den 1k Pull-down aus der FTDI-Anleitung nicht "
	       "zusaetzlich anschliessen: er kann das HIGH-Signal herunterziehen. "
	       "D1 mini separat ueber USB versorgen; TX/RX beim Flashen abziehen. "
	       "Wandler nicht an ausgeschalteten GL angeschlossen lassen: moegliche Rueckspeisung. "
	       "Keine Statusausgaben auf TX: diese Leitung ist die BASIC-Datenleitung.</p>"
	       "<p>Uebertragung und Pinout sind mit dieser Firmware noch nicht auf echter Hardware verifiziert; "
	       "bei CLOAD kann vorhandener RAM-Inhalt verloren gehen. Keine WLAN-Scans oder Webzugriffe waehrend Transfers.</p>");
	h += "</body></html>";
	server.send(200, "text/html; charset=utf-8", h);
}

void setupWeb() {
	server.on("/", handleRoot);
	server.on("/slot", handleSlot);
	server.on("/delete", HTTP_POST, handleDelete);
	server.on("/wifi", HTTP_GET, handleWifiForm);
	server.on("/wifi", HTTP_POST, handleWifiSave);
	server.on("/hilfe", HTTP_GET, handleHelp);
	server.begin();
}

// ---- Serial protocol (CSAVE/CLOAD) -------------------------------------

// Waits (briefly) for the slot-number digit that follows 'S'/'L'. Returns
// 0-9, or -1 if nothing sensible arrived (malformed/noise on the line).
int readSlotDigit() {
	unsigned long start = millis();
	while (millis() - start < 500) {
		if (Serial.available()) {
			int c = Serial.read();
			if (c >= '0' && c <= '9') return c - '0';
			return -1;
		}
		yield();
	}
	return -1;
}

void receiveProgramToSlot(int n) {
	String content;
	content.reserve(SLOT_MAX_LEN);
	unsigned long lastByte = millis();
	bool overflow = false;
	for (;;) {
		if (Serial.available()) {
			int c = Serial.read();
			lastByte = millis();
			if (c == SERIAL_EOF) {
				if (overflow) transferStatus = "CSAVE fehlgeschlagen: Programm zu gross.";
				else if (!writeSlot(n, content)) transferStatus = "CSAVE fehlgeschlagen: Dateisystemfehler.";
				else transferStatus = "CSAVE Slot " + String(n) + " gespeichert.";
				return;
			}
			if (content.length() >= SLOT_MAX_LEN || !content.concat((char)c)) overflow = true;
		} else {
			if (millis() - lastByte > SERIAL_RX_TIMEOUT_MS) {
				transferStatus = "CSAVE abgebrochen: Zeitlimit; alter Slot bleibt erhalten.";
				return;
			}
			yield();
		}
	}
}

void sendProgramFromSlot(int n) {
	File f = LittleFS.open(slotPath(n), "r");
	if (!f) {
		transferStatus = "CLOAD fehlgeschlagen: Slot " + String(n) + " ist leer oder nicht lesbar; am GL mit einer Taste abbrechen.";
		return;
	}
	// BASIC initializes its input loop after sending the request and has no receive buffer.
	delay(300);
	while (f.available()) {
		uint8_t c = (uint8_t)f.read();
		Serial.write(c);
		Serial.flush();
		delay(c == '\n' ? 100 : 15);
	}
	f.close();
	Serial.write((uint8_t)SERIAL_EOF);
	Serial.flush();
	transferStatus = "CLOAD Slot " + String(n) + " gesendet (ohne Empfangsbestaetigung).";
}

void handleSerialProtocol() {
	if (!Serial.available()) return;
	int cmd = Serial.read();
	if (cmd != 'S' && cmd != 'L') return;	// ignore stray/noise bytes
	int slot = readSlotDigit();
	if (slot < 0) return;
	if (!filesystemReady) {
		transferStatus = "Uebertragung fehlgeschlagen: Dateisystem nicht verfuegbar.";
		return;
	}
	if (cmd == 'S') receiveProgramToSlot(slot);
	else sendProgramFromSlot(slot);
}

void setup() {
	Serial.begin(SERIAL_BAUD);
	WiFi.mode(WIFI_AP_STA);
	WiFi.softAP(AP_SSID, AP_PASS);
	filesystemReady = LittleFS.begin();
	if (!filesystemReady) {
		transferStatus = "Dateisystem konnte nicht gestartet werden.";
		setupWeb();
		return;
	}
	loadAndConnectWifi();

	MDNS.begin("vglbasic");	// reachable at http://vglbasic.local/ once on the same WLAN
	setupWeb();
}

void loop() {
	server.handleClient();
	handleSerialProtocol();
	#if defined(ESP8266)
		MDNS.update();
	#endif
}

#else	// !WIFI_CAPABLE - plain AVR Arduino fallback: no WiFi, tiny EEPROM store

// Small enough to fit an ATmega328 (Uno/Nano, 1KB EEPROM): 4 slots of up
// to ~250 bytes each (2-byte length prefix + data). No web UI possible -
// there's no WiFi hardware on these boards. See README.md.
#define NUM_SLOTS_AVR 4
#define SLOT_MAX_LEN_AVR 250
#define SLOT_STRIDE (2 + SLOT_MAX_LEN_AVR)

int slotAddr(int n) { return n * SLOT_STRIDE; }

int readSlotDigit() {
	unsigned long start = millis();
	while (millis() - start < 500) {
		if (Serial.available()) {
			int c = Serial.read();
			if (c >= '0' && c <= '9') return c - '0';
			return -1;
		}
	}
	return -1;
}

void receiveProgramToSlot(int n) {
	if (n >= NUM_SLOTS_AVR) n = NUM_SLOTS_AVR - 1;
	byte buf[SLOT_MAX_LEN_AVR];
	unsigned int len = 0;
	unsigned long lastByte = millis();
	for (;;) {
		if (Serial.available()) {
			int c = Serial.read();
			lastByte = millis();
			if (c == SERIAL_EOF) break;
			if (len < SLOT_MAX_LEN_AVR) buf[len++] = (byte)c;
		} else {
			if (millis() - lastByte > 5000) break;
		}
	}
	int addr = slotAddr(n);
	EEPROM.put(addr, len);
	for (unsigned int i = 0; i < len; i++) EEPROM.update(addr + 2 + i, buf[i]);
}

void sendProgramFromSlot(int n) {
	if (n >= NUM_SLOTS_AVR) n = NUM_SLOTS_AVR - 1;
	int addr = slotAddr(n);
	unsigned int len = 0;
	EEPROM.get(addr, len);
	if (len > SLOT_MAX_LEN_AVR) len = 0;	// uninitialized EEPROM guard
	for (unsigned int i = 0; i < len; i++) Serial.write(EEPROM.read(addr + 2 + i));
	Serial.write((uint8_t)SERIAL_EOF);
}

void handleSerialProtocol() {
	if (!Serial.available()) return;
	int cmd = Serial.read();
	if (cmd != 'S' && cmd != 'L') return;
	int slot = readSlotDigit();
	if (slot < 0) return;
	if (cmd == 'S') receiveProgramToSlot(slot);
	else sendProgramFromSlot(slot);
}

void setup() {
	Serial.begin(SERIAL_BAUD);
}

void loop() {
	handleSerialProtocol();
}

#endif
