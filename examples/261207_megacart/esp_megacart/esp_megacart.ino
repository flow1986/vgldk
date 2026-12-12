/* MegaCart ESP: eBASIC slots, diagnostics and the serial console. */

#define DEFAULT_DUMP_BAUD 9600
#define NUM_SLOTS 10

#if defined(ESP8266)
	#include <ESP8266WiFi.h>
	#include <ESP8266WebServer.h>
	#include <ESP8266mDNS.h>
	#include <LittleFS.h>
	#define WebServerClass ESP8266WebServer
#elif defined(ESP32)
	#include <WiFi.h>
	#include <WebServer.h>
	#include <ESPmDNS.h>
	#include <LittleFS.h>
	#define WebServerClass WebServer
#else
	#error MegaCart requires an ESP8266 or ESP32
#endif

#include <time.h>
#include "ebasic_examples.h"
#include "ebasic_editor.h"

#define AP_SSID "VGLBASIC-Setup"
#define AP_PASS "basic1234"	// must be >=8 chars for a WPA2 AP
#define WIFI_CREDS_FILE "/wifi.txt"
#define SERIAL_BAUD_FILE "/dump-baud.txt"
#define ROM_CAPTURE_TIMEOUT_MS 3600000UL
#define ROM_BLOCK_SIZE 128
#define ROM_BLOCKS_PER_BANK 128
#define RAM_BLOCKS_PER_BANK 64
#define ROM_MAX_BANKS 64
#define ROM_V1_LINE_SIZE 270
#define ROM_V2_LINE_SIZE 272
#define ROM_TEMP_FILE "/dump-capture.tmp"
#define SERIAL_TEST_BYTES 128
#define SERIAL_TEST_LINE_SIZE 262
#define COMPARE_PAGE_BYTES 128

enum DumpKind : uint8_t {
	DUMP_NONE,
	DUMP_VISIBLE_ROM,
	DUMP_INTERNAL_ROM,
	DUMP_RAM,
	DUMP_CART
};

const uint32_t SERIAL_BAUD_OPTIONS[] = {9600, 14400, 19200, 23040};
const size_t SERIAL_BAUD_OPTION_COUNT =
	sizeof(SERIAL_BAUD_OPTIONS) / sizeof(SERIAL_BAUD_OPTIONS[0]);

WebServerClass server(80);
String transferStatus = "Noch keine Uebertragung.";
bool filesystemReady = false;
bool dumpCaptureActive = false;
bool dumpCaptureCandidate = false;
bool serialTestPending = false;
bool serialConsoleActive = false;
bool basicCaptureActive = false;
bool basicHeaderReceived = false;
uint16_t basicExpected = 0, basicReceived = 0;
uint8_t basicSlot = 0;
File basicCaptureFile;
char serialConsoleBuffer[1024];
uint16_t serialConsoleStart = 0, serialConsoleLength = 0;
uint16_t dumpCaptureBlocks = 0;
uint16_t dumpCaptureTotalBlocks = 0;
uint16_t dumpLineLength = 0;
uint8_t dumpCaptureKind = DUMP_NONE;
uint32_t dumpLastByteAt = 0;
uint32_t dumpSerialBaud = DEFAULT_DUMP_BAUD;
char dumpLine[ROM_V2_LINE_SIZE];
File dumpCaptureFile;
String dumpCapturePath;

uint16_t romCrcStep(uint16_t crc, uint8_t value) {
	crc ^= (uint16_t)value << 8;
	for (uint8_t i = 0; i < 8; i++)
		crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
	return crc;
}

bool parseHex(const char *text, size_t length, uint16_t &value) {
	value = 0;
	for (size_t i = 0; i < length; i++) {
		char c = text[i];
		uint8_t digit;
		if (c >= '0' && c <= '9') digit = c - '0';
		else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
		else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
		else return false;
		value = (value << 4) | digit;
	}
	return true;
}

bool supportedSerialBaud(uint32_t baud) {
	for (size_t i = 0; i < SERIAL_BAUD_OPTION_COUNT; i++)
		if (SERIAL_BAUD_OPTIONS[i] == baud) return true;
	return false;
}

bool loadDumpSerialBaud() {
	File f = LittleFS.open(SERIAL_BAUD_FILE, "r");
	if (!f) return true;
	String value = f.readStringUntil('\n');
	f.close();
	value.trim();
	uint32_t baud = (uint32_t)value.toInt();
	if (!supportedSerialBaud(baud) || String(baud) != value) {
		transferStatus = "Ungueltige gespeicherte Dump-Baudrate; 9600 Baud wird verwendet.";
		return false;
	}
	dumpSerialBaud = baud;
	Serial.end();
	Serial.begin(dumpSerialBaud);
	return true;
}

bool saveDumpSerialBaud(uint32_t baud) {
	File f = LittleFS.open(SERIAL_BAUD_FILE, "w");
	if (!f) return false;
	String value = String(baud);
	bool ok = f.print(value) == value.length();
	ok = f.print('\n') == 1 && ok;
	f.close();
	return ok;
}

const char *dumpPrefix(uint8_t kind) {
	if (kind == DUMP_VISIBLE_ROM) return "rom-v-";
	if (kind == DUMP_INTERNAL_ROM) return "rom-i-";
	if (kind == DUMP_RAM) return "ram-";
	if (kind == DUMP_CART) return "rom-c-";
	return "dump-";
}

const char *dumpLabel(uint8_t kind) {
	if (kind == DUMP_VISIBLE_ROM) return "sichtbarer ROM-Dump";
	if (kind == DUMP_INTERNAL_ROM) return "interner ROM-Dump";
	if (kind == DUMP_RAM) return "RAM-Snapshot";
	if (kind == DUMP_CART) return "Cartridge-ROM-Dump";
	return "Dump";
}

String newDumpCapturePath(uint8_t kind) {
	time_t now = time(nullptr);
	String stem = "/" + String(dumpPrefix(kind));
	if (now > 1760000000) {
		struct tm utc;
		gmtime_r(&now, &utc);
		char stamp[80];
		snprintf(stamp, sizeof(stamp), "%04d%02d%02d-%02d%02d%02dZ",
		         utc.tm_year + 1900, utc.tm_mon + 1, utc.tm_mday,
		         utc.tm_hour, utc.tm_min, utc.tm_sec);
		stem += String(stamp);
	} else {
		stem += "uptime-" + String(millis());
	}
	for (uint8_t i = 0; i < 100; i++) {
		String path = stem + (i ? "-" + String(i) : String("")) + ".bin";
		if (path.length() <= 32 && !LittleFS.exists(path)) return path;
	}
	return "";
}

void abortDumpCapture(const String &reason) {
	if (dumpCaptureFile) dumpCaptureFile.close();
	if (LittleFS.exists(ROM_TEMP_FILE)) LittleFS.remove(ROM_TEMP_FILE);
	dumpCaptureActive = false;
	dumpCaptureCandidate = false;
	dumpCaptureBlocks = 0;
	dumpCaptureTotalBlocks = 0;
	dumpLineLength = 0;
	dumpCaptureKind = DUMP_NONE;
	serialTestPending = false;
	dumpCapturePath = "";
	transferStatus = reason;
}

bool beginDumpCapture(uint8_t kind, uint8_t banks) {
	if (!filesystemReady) {
		transferStatus = "Dump fehlgeschlagen: Dateisystem nicht verfuegbar.";
		return false;
	}
	dumpCapturePath = newDumpCapturePath(kind);
	if (!dumpCapturePath.length()) {
		transferStatus = "Dump fehlgeschlagen: kein freier Dateiname.";
		return false;
	}
	if (LittleFS.exists(ROM_TEMP_FILE) && !LittleFS.remove(ROM_TEMP_FILE)) {
		transferStatus = "Dump fehlgeschlagen: temporaere Datei kann nicht geloescht werden.";
		return false;
	}
	dumpCaptureFile = LittleFS.open(ROM_TEMP_FILE, "w");
	if (!dumpCaptureFile) {
		transferStatus = "Dump fehlgeschlagen: Datei kann nicht angelegt werden.";
		return false;
	}
	dumpCaptureKind = kind;
	dumpCaptureBlocks = 0;
	dumpCaptureTotalBlocks = (uint16_t)banks *
	                         (kind == DUMP_RAM ? RAM_BLOCKS_PER_BANK : ROM_BLOCKS_PER_BANK);
	dumpCaptureActive = true;
	dumpLastByteAt = millis();
	transferStatus = String(dumpLabel(kind)) + " wird empfangen (0/" +
	                 String(dumpCaptureTotalBlocks) + " Bloecke).";
	return true;
}

String basicSlotPath(uint8_t slot) { return "/ebasic" + String(slot) + ".bin"; }
String basicBackupPath(uint8_t slot) { return "/ebasic" + String(slot) + ".bak"; }
const char *BASIC_TEMP_FILE = "/ebasic.tmp";
const char *EBASIC_EXAMPLE_MARKER_V1 = "/mc-examples-v1";
const char *EBASIC_EXAMPLE_MARKER = "/mc-examples-v2";

bool seedEbasicExamples() {
	if (LittleFS.exists(EBASIC_EXAMPLE_MARKER)) return true;
	bool upgrading = LittleFS.exists(EBASIC_EXAMPLE_MARKER_V1);
	bool installed = false;
	for (size_t i = 0; i < sizeof(ebasicExamples) / sizeof(ebasicExamples[0]); i++) {
		EbasicExample example;
		memcpy_P(&example, &ebasicExamples[i], sizeof(example));
		if (upgrading && example.slot != 6) continue;
		String path = basicSlotPath(example.slot);
		if (LittleFS.exists(path)) continue;
		File file = LittleFS.open(path, "w");
		if (!file) {
			transferStatus = "eBASIC-Beispiele: Slot " + String(example.slot) + " konnte nicht angelegt werden.";
			return false;
		}
		uint8_t buffer[64];
		for (uint16_t offset = 0; offset < example.size; ) {
			size_t count = min((uint16_t)sizeof(buffer), (uint16_t)(example.size - offset));
			for (size_t j = 0; j < count; j++)
				buffer[j] = pgm_read_byte(example.data + offset + j);
			if (file.write(buffer, count) != count) {
				file.close();
				if (!LittleFS.remove(path))
					transferStatus = "eBASIC-Beispiele: Schreibfehler, unvollstaendiger Slot konnte nicht entfernt werden.";
				else
					transferStatus = "eBASIC-Beispiele: Schreibfehler in Slot " + String(example.slot) + ".";
				return false;
			}
			offset += count;
		}
		file.close();
		installed = true;
	}
	File marker = LittleFS.open(EBASIC_EXAMPLE_MARKER, "w");
	if (!marker || marker.write((const uint8_t *)"2", 1) != 1) {
		if (marker) marker.close();
		transferStatus = "eBASIC-Beispiele installiert, Installationsstatus konnte nicht gespeichert werden.";
		return false;
	}
	marker.close();
	if (installed && upgrading)
		transferStatus = "eBASIC-RAM-Test in leeren Slot 6 installiert; Slots 7-9 beibehalten.";
	else if (installed)
		transferStatus = "eBASIC-Beispiele in leere Slots 6-9 installiert.";
	else
		transferStatus = "eBASIC-Beispiele: vorhandene Slots 6-9 beibehalten.";
	return true;
}

bool recoverBasicSlot(uint8_t slot) {
	String target = basicSlotPath(slot), backup = basicBackupPath(slot);
	if (!LittleFS.exists(backup)) return true;
	if (LittleFS.exists(target)) return LittleFS.remove(backup);
	return LittleFS.rename(backup, target);
}

bool publishBasicTemp(uint8_t slot, String &error) {
	String target = basicSlotPath(slot), backup = basicBackupPath(slot);
	bool hadOld = LittleFS.exists(target);
	if (hadOld && !LittleFS.rename(target, backup)) {
		error = "Sicherung des alten Slots fehlgeschlagen.";
		return false;
	}
	if (!LittleFS.rename(BASIC_TEMP_FILE, target)) {
		bool restored = !hadOld || LittleFS.rename(backup, target);
		error = restored ? "Veroeffentlichung fehlgeschlagen." :
		                   "Veroeffentlichung und Wiederherstellung fehlgeschlagen.";
		return false;
	}
	if (hadOld && !LittleFS.remove(backup)) {
		error = "Neuer Slot gespeichert, alte Sicherung konnte nicht geloescht werden.";
		return false;
	}
	return true;
}

void sendBasicResponse(uint8_t response) {
	// The Z80 must finish its software UART stop bit before it can poll RX.
	delay(10);
	Serial.write(response);
}

bool synchronizeReceiver() {
	delay(20);
	for (uint8_t attempt = 0; attempt < 10; attempt++) {
		if (Serial.write((uint8_t)0x55) != 1) return false;
		uint32_t start = millis();
		while ((uint32_t)(millis() - start) < 150) {
			if (Serial.available() && Serial.read() == 6) {
				delay(20);
				return true;
			}
			yield();
		}
	}
	return false;
}

void abortBasicCapture(const String &reason) {
	if (basicCaptureFile) basicCaptureFile.close();
	if (LittleFS.exists(BASIC_TEMP_FILE) && !LittleFS.remove(BASIC_TEMP_FILE))
		transferStatus = reason + " Temporaere Datei konnte nicht geloescht werden.";
	else transferStatus = reason;
	basicCaptureActive = false;
	basicHeaderReceived = false;
	dumpCaptureCandidate = false;
	sendBasicResponse(21);
}

void beginBasicCapture(uint8_t slot) {
	if (dumpSerialBaud != 9600) {
		transferStatus = "eBASIC SAVE: am ESP 9600 Baud einstellen.";
		dumpCaptureCandidate = false;
		return;
	}
	if (!synchronizeReceiver()) {
		transferStatus = "eBASIC SAVE: keine Synchronisationsquittung vom 6000er.";
		dumpCaptureCandidate = false;
		return;
	}
	if (!filesystemReady || !recoverBasicSlot(slot)) {
		transferStatus = "eBASIC SAVE: Dateisystem nicht bereit.";
		sendBasicResponse(21);
		return;
	}
	if (LittleFS.exists(BASIC_TEMP_FILE) && !LittleFS.remove(BASIC_TEMP_FILE)) {
		transferStatus = "eBASIC SAVE: temporaere Datei kann nicht geloescht werden.";
		sendBasicResponse(21);
		return;
	}
	basicCaptureFile = LittleFS.open(BASIC_TEMP_FILE, "w");
	if (!basicCaptureFile) {
		transferStatus = "eBASIC SAVE: temporaere Datei kann nicht angelegt werden.";
		sendBasicResponse(21);
		return;
	}
	basicCaptureActive = true;
	basicHeaderReceived = false;
	basicExpected = basicReceived = 0;
	basicSlot = slot;
	dumpLastByteAt = millis();
	transferStatus = "eBASIC SAVE wird empfangen.";
	sendBasicResponse(6);
}

void processBasicLine() {
	if (!basicHeaderReceived) {
		if (dumpLineLength != 6 || dumpLine[0] != 'H' || dumpLine[5] != '\n' ||
		    !parseHex(dumpLine + 1, 4, basicExpected) ||
		    basicExpected < 3 || basicExpected > 0x0d00) {
			abortBasicCapture("eBASIC SAVE: ungueltige Dateigroesse.");
			return;
		}
		basicHeaderReceived = true;
		sendBasicResponse(6);
		return;
	}
	if (basicReceived < basicExpected) {
		uint16_t offset, count, sentCrc, crc = 0xffff, value;
		uint8_t block[128];
		if (dumpLineLength < 12 || dumpLine[0] != 'B' ||
		    !parseHex(dumpLine + 1, 4, offset) || !parseHex(dumpLine + 5, 2, count) ||
		    count == 0 || count > sizeof(block) || offset != basicReceived ||
		    count > basicExpected - basicReceived || dumpLineLength != 12 + count * 2 ||
		    dumpLine[dumpLineLength - 1] != '\n' ||
		    !parseHex(dumpLine + 7 + count * 2, 4, sentCrc)) {
			abortBasicCapture("eBASIC SAVE: ungueltiger Datenblock.");
			return;
		}
		for (uint16_t i = 0; i < count; i++) {
			if (!parseHex(dumpLine + 7 + i * 2, 2, value)) {
				abortBasicCapture("eBASIC SAVE: ungueltige Daten.");
				return;
			}
			block[i] = (uint8_t)value;
			crc = romCrcStep(crc, block[i]);
		}
		if (crc != sentCrc || basicCaptureFile.write(block, count) != count) {
			abortBasicCapture("eBASIC SAVE: CRC- oder Schreibfehler.");
			return;
		}
		basicReceived += count;
		sendBasicResponse(6);
		return;
	}
	if (dumpLineLength != 4 || memcmp(dumpLine, "END\n", 4) != 0) {
		abortBasicCapture("eBASIC SAVE: Endmarkierung fehlt.");
		return;
	}
	basicCaptureFile.close();
	String error;
	if (!publishBasicTemp(basicSlot, error)) {
		abortBasicCapture("eBASIC SAVE: " + error);
		return;
	}
	basicCaptureActive = false;
	transferStatus = "eBASIC SAVE Slot " + String(basicSlot) + " gespeichert.";
	sendBasicResponse(6);
}

bool waitBasicAck() {
	uint32_t start = millis();
	while ((uint32_t)(millis() - start) < 3000) {
		if (Serial.available()) return Serial.read() == 6;
		yield();
	}
	return false;
}

bool sendBasicLine(const char *line) {
	while (*line) {
		if (Serial.write((uint8_t)*line++) != 1 || !waitBasicAck()) return false;
		delay(10);
	}
	if (!waitBasicAck()) return false;
	// The Z80 is still finishing its ACK and cannot immediately receive the next line.
	delay(10);
	return true;
}

void sendBasicSlot(uint8_t slot) {
	if (dumpSerialBaud != 9600) {
		transferStatus = "eBASIC LOAD: am ESP 9600 Baud einstellen.";
		return;
	}
	if (!synchronizeReceiver()) {
		transferStatus = "eBASIC LOAD: keine Synchronisationsquittung vom 6000er.";
		return;
	}
	if (!filesystemReady || !recoverBasicSlot(slot)) {
		transferStatus = "eBASIC LOAD: Dateisystem nicht bereit.";
		delay(20);
		sendBasicLine("ERR\n");
		return;
	}
	File f = LittleFS.open(basicSlotPath(slot), "r");
	if (!f || f.size() < 3 || f.size() > 0x0d00) {
		if (f) f.close();
		transferStatus = "eBASIC LOAD: Slot fehlt oder hat eine ungueltige Groesse.";
		delay(20);
		sendBasicLine("ERR\n");
		return;
	}
	uint16_t length = f.size(), offset = 0;
	char line[273];
	delay(20);
	snprintf(line, sizeof(line), "H%04X\n", length);
	bool ok = sendBasicLine(line);
	while (ok && offset < length) {
		uint8_t block[128];
		uint16_t count = min((uint16_t)sizeof(block), (uint16_t)(length - offset));
		if (f.read(block, count) != count) { ok = false; break; }
		uint16_t crc = 0xffff;
		snprintf(line, sizeof(line), "B%04X%02X", offset, count);
		const char *digits = "0123456789ABCDEF";
		for (uint16_t i = 0; i < count; i++) {
			crc = romCrcStep(crc, block[i]);
			line[7 + 2 * i] = digits[block[i] >> 4];
			line[8 + 2 * i] = digits[block[i] & 15];
		}
		snprintf(line + 7 + 2 * count, sizeof(line) - 7 - 2 * count, "%04X\n", crc);
		ok = sendBasicLine(line);
		offset += count;
	}
	if (ok) ok = sendBasicLine("END\n");
	f.close();
	transferStatus = ok ? "eBASIC LOAD Slot " + String(slot) + " gesendet." :
	                      "eBASIC LOAD: Uebertragung oder Quittung fehlgeschlagen.";
}

void processDumpLine() {
	if (basicCaptureActive) {
		processBasicLine();
		return;
	}
	if (serialTestPending) {
		if (dumpLineLength != SERIAL_TEST_LINE_SIZE || dumpLine[0] != 'T' ||
		    dumpLine[SERIAL_TEST_LINE_SIZE - 1] != '\n') {
			serialTestPending = false;
			transferStatus = "Serielltest fehlgeschlagen: Testdaten oder Baudrate ungueltig.";
			return;
		}
		uint16_t sentCrc;
		if (!parseHex(dumpLine + 1 + SERIAL_TEST_BYTES * 2, 4, sentCrc)) {
			serialTestPending = false;
			transferStatus = "Serielltest fehlgeschlagen: CRC-Feld ungueltig.";
			return;
		}
		uint16_t actualCrc = 0xffff;
		for (uint16_t i = 0; i < SERIAL_TEST_BYTES; i++) {
			uint16_t value;
			if (!parseHex(dumpLine + 1 + i * 2, 2, value) ||
			    value != (uint8_t)(i ^ 0xa5)) {
				serialTestPending = false;
				transferStatus = "Serielltest fehlgeschlagen: Datenmuster oder Baudrate ungueltig.";
				return;
			}
			actualCrc = romCrcStep(actualCrc, (uint8_t)value);
		}
		serialTestPending = false;
		if (actualCrc != sentCrc) {
			transferStatus = "Serielltest fehlgeschlagen: CRC stimmt nicht.";
			return;
		}
		transferStatus = "Serielltest erfolgreich: 128 Bytes bei " +
		                 String(dumpSerialBaud) + " Baud, Muster und CRC OK.";
		return;
	}

	if (!dumpCaptureActive) {
		if (dumpLineLength == 7 && memcmp(dumpLine, "GL6B", 4) == 0 &&
		    (dumpLine[4] == 'S' || dumpLine[4] == 'L') &&
		    dumpLine[5] >= '0' && dumpLine[5] <= '9' && dumpLine[6] == '\n') {
			uint8_t slot = dumpLine[5] - '0';
			if (dumpLine[4] == 'S') beginBasicCapture(slot);
			else sendBasicSlot(slot);
			return;
		}
		if (dumpLineLength != 8) return;
		if (memcmp(dumpLine, "GL6ROM1\n", 8) == 0)
			beginDumpCapture(DUMP_VISIBLE_ROM, 1);
		else if (memcmp(dumpLine, "GL6ROM2\n", 8) == 0)
			beginDumpCapture(DUMP_INTERNAL_ROM, ROM_MAX_BANKS);
		else if (memcmp(dumpLine, "GL6RAM1\n", 8) == 0)
			beginDumpCapture(DUMP_RAM, 4);
		else if (memcmp(dumpLine, "GL6CRT1\n", 8) == 0)
			beginDumpCapture(DUMP_CART, 4);
		else if (memcmp(dumpLine, "GL6TST1\n", 8) == 0) {
			serialTestPending = true;
			transferStatus = "Serielltest-Header erkannt; Testdaten werden erwartet.";
		}
		return;
	}

	if (dumpCaptureBlocks < dumpCaptureTotalBlocks) {
		uint16_t bank = 0, offset, sentCrc, repeatedCrc;
		uint8_t block[ROM_BLOCK_SIZE];
		const bool banked = dumpCaptureKind != DUMP_VISIBLE_ROM;
		const uint16_t expectedLineSize = banked ? ROM_V2_LINE_SIZE : ROM_V1_LINE_SIZE;
		const uint16_t dataOffset = banked ? 7 : 5;
		const uint16_t crcOffset = dataOffset + ROM_BLOCK_SIZE * 2;
		const uint16_t blocksPerBank = dumpCaptureKind == DUMP_RAM ?
		                               RAM_BLOCKS_PER_BANK : ROM_BLOCKS_PER_BANK;
		if (dumpLineLength != expectedLineSize || dumpLine[0] != 'B' ||
		    dumpLine[expectedLineSize - 1] != '\n' ||
		    (banked && !parseHex(dumpLine + 1, 2, bank)) ||
		    !parseHex(dumpLine + (banked ? 3 : 1), 4, offset) ||
		    bank != dumpCaptureBlocks / blocksPerBank ||
		    offset != (dumpCaptureBlocks % blocksPerBank) * ROM_BLOCK_SIZE) {
			abortDumpCapture("Dump abgebrochen: Block, Bank oder Adresse ungueltig.");
			return;
		}
		for (uint16_t i = 0; i < ROM_BLOCK_SIZE; i++) {
			uint16_t value;
			if (!parseHex(dumpLine + dataOffset + i * 2, 2, value)) {
				abortDumpCapture("Dump abgebrochen: Datenblock enthaelt ungueltige Zeichen.");
				return;
			}
			block[i] = (uint8_t)value;
		}
		if (!parseHex(dumpLine + crcOffset, 4, sentCrc) ||
		    !parseHex(dumpLine + crcOffset + 4, 4, repeatedCrc)) {
			abortDumpCapture("Dump abgebrochen: CRC-Feld ungueltig.");
			return;
		}
		uint16_t actualCrc = 0xffff;
		for (uint16_t i = 0; i < ROM_BLOCK_SIZE; i++)
			actualCrc = romCrcStep(actualCrc, block[i]);
		if (actualCrc != sentCrc || sentCrc != repeatedCrc) {
			abortDumpCapture("Dump abgebrochen: CRC-Pruefung fehlgeschlagen.");
			return;
		}
		if (dumpCaptureFile.write(block, sizeof(block)) != sizeof(block)) {
			abortDumpCapture("Dump abgebrochen: LittleFS-Schreibfehler.");
			return;
		}
		dumpCaptureBlocks++;
		return;
	}

	if (dumpLineLength != 4 || memcmp(dumpLine, "END\n", 4) != 0) {
		abortDumpCapture("Dump abgebrochen: Endmarkierung fehlt.");
		return;
	}
	dumpCaptureFile.close();
	if (LittleFS.exists(dumpCapturePath) || !LittleFS.rename(ROM_TEMP_FILE, dumpCapturePath)) {
		abortDumpCapture("Dump vollstaendig, aber Datei konnte nicht veroeffentlicht werden.");
		return;
	}
	String completedPath = dumpCapturePath;
	uint8_t completedKind = dumpCaptureKind;
	dumpCaptureActive = false;
	dumpCaptureCandidate = false;
	dumpCaptureBlocks = 0;
	dumpCaptureTotalBlocks = 0;
	dumpLineLength = 0;
	dumpCaptureKind = DUMP_NONE;
	dumpCapturePath = "";
	transferStatus = String(dumpLabel(completedKind)) + " gespeichert: " + completedPath.substring(1);
}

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
	h += "<nav><a href='/'>Start</a> | <a href='/ebasic'>eBASIC</a> | <a href='/dumps'>Dumps</a> | <a href='/compare'>Vergleichen</a> | <a href='/retention'>RAM-Erhalt</a> | <a href='/console'>Konsole</a> | <a href='/serial'>Seriell</a> | <a href='/wifi'>WLAN</a> | "
	     "<a href='/hilfe'>BASIC und Anschluss</a></nav>";
	return h;
}

void handleRoot() {
	String h = htmlHeader("MegaCart ESP");

	h += "<p>AP: <b>" AP_SSID "</b> (" + WiFi.softAPIP().toString() + ")";
	if (WiFi.status() == WL_CONNECTED) {
		h += " | WLAN: <b>" + escapeHtml(WiFi.SSID()) + "</b> (" + WiFi.localIP().toString() + ")";
	} else {
		h += " | WLAN: not connected (<a href='/wifi'>set up</a>)";
	}
	h += " | Dump-UART: <b>" + String(dumpSerialBaud) + " Baud</b>";
	h += "</p><p>Letzte Uebertragung: " + escapeHtml(transferStatus) + "</p>";
	h += "<p><a href='/ebasic'>eBASIC-Programme</a></p>";
	h += "<p><a href='/dumps'>Empfangene ROM-/RAM-Dumps ansehen</a> | "
	     "<a href='/compare'>Zwei Dumps vergleichen</a></p>";
	h += "</body></html>";
	server.send(200, "text/html", h);
}

void handleEbasicSlots() {
	if (!filesystemReady || basicCaptureActive) {
		server.send(409, "text/plain", "Dateisystem nicht bereit oder eBASIC-Transfer aktiv.");
		return;
	}
	String h = htmlHeader("eBASIC-Programmplaetze");
	h += "<p>eBASIC-Programme werden binaer gespeichert und im Browser als Text bearbeitet. "
	     "Auf dem 6000er: SAVE &quot;0&quot; bzw. LOAD &quot;0&quot; (0 bis 9), 9600 Baud. "
	     "Beim ersten Start werden leere Slots 6-9 einmalig mit Beispielen gefuellt.</p>"
	     "<table><tr><th>Slot</th><th>Beispiel</th><th>Groesse</th><th>Aktion</th></tr>";
	for (int i = 0; i < NUM_SLOTS; i++) {
		if (!recoverBasicSlot(i)) {
			server.send(500, "text/plain", "eBASIC-Sicherung konnte nicht wiederhergestellt werden.");
			return;
		}
		File f = LittleFS.open(basicSlotPath(i), "r");
		size_t length = f ? f.size() : 0;
		if (f) f.close();
		const char *example = i == 6 ? "RAM-Byte-Test" : i == 7 ? "Shooter" : i == 8 ? "Maus-Test" :
		                      i == 9 ? "8-Sprite Dodge" : "";
		h += "<tr><td>" + String(i) + "</td><td>" + example + "</td><td>" +
		     String(length) + " Bytes</td><td>";
		h += "<a href='/ebasic-edit?n=" + String(i) + "'>Bearbeiten</a> ";
		if (length) {
			h += "<a href='/ebasic-slot?n=" + String(i) + "'>Download</a> "
			     "<form style='display:inline' method='POST' action='/ebasic-delete?n=" + String(i) +
			     "' onsubmit=\"return confirm('eBASIC-Slot loeschen?')\"><button>Loeschen</button></form>";
		}
		h += "</td></tr>";
	}
	h += "</table><h3>RAM-Byte-Test als Quelltext</h3>"
	     "<p>Slot 6 ist bereits als eBASIC-Programm vorbereitet: "
	     "<code>LOAD &quot;6&quot;</code>, danach <code>RUN</code>. "
	     "Der Test prueft einen mit DIM reservierten 16-Byte-Block. "
	     "Der Quelltext kann hier kopiert werden:</p><textarea readonly rows='10'>";
	String source;
	for (const char *p = example_source_ram_probe;; p++) {
		char value = (char)pgm_read_byte((const uint8_t *)p);
		if (!value) break;
		source += value;
	}
	h += escapeHtml(source);
	h += "</textarea></body></html>";
	server.send(200, "text/html; charset=utf-8", h);
}

bool basicHexByte(const String &hex, size_t index, uint8_t &value) {
	uint16_t parsed;
	if (index * 2 + 2 > hex.length() || !parseHex(hex.c_str() + index * 2, 2, parsed))
		return false;
	value = (uint8_t)parsed;
	return true;
}

bool validBasicHex(const String &hex) {
	if (hex.length() < 6 || (hex.length() & 1) || hex.length() > 0x0d00 * 2) return false;
	size_t size = hex.length() / 2, pos = 0;
	uint16_t previous = 0;
	uint8_t n, lo, hi, end;
	while (pos < size) {
		if (!basicHexByte(hex, pos, n)) return false;
		if (!n) {
			return pos + 3 == size && basicHexByte(hex, pos + 1, lo) &&
			       basicHexByte(hex, pos + 2, hi) && lo == 255 && hi == 255;
		}
		if (n < 4 || pos + n >= size || !basicHexByte(hex, pos + 1, lo) ||
		    !basicHexByte(hex, pos + 2, hi) || !basicHexByte(hex, pos + n - 1, end) || end != 13)
			return false;
		uint16_t number = (uint16_t)lo | ((uint16_t)hi << 8);
		if (!number || number <= previous) return false;
		previous = number;
		for (size_t i = pos + 3; i < pos + n - 1; i++)
			if (!basicHexByte(hex, i, end) || end == 13) return false;
		pos += n;
	}
	return false;
}

void handleEbasicEditor() {
	int n = requestedSlot();
	if (n < 0) { server.send(400, "text/plain", "Ungueltiger Slot."); return; }
	if (!filesystemReady || basicCaptureActive) {
		server.send(409, "text/plain", "Dateisystem nicht bereit oder eBASIC-Transfer aktiv.");
		return;
	}
	String h = htmlHeader("eBASIC Slot " + String(n));
	h += "<p>Zeilen nummerieren und aufsteigend eingeben. Speichern ersetzt den Slot. "
	     "Unbekannte Zeichen werden nicht veraendert, sondern als Fehler gemeldet.</p>";
	h += "<input id='slot' type='hidden' value='" + String(n) + "'>"
	     "<textarea id='program' rows='20'></textarea><br>"
	     "<button id='save' type='button'>Speichern</button> <span id='message'></span>"
	     "<script src='/ebasic-editor.js'></script></body></html>";
	server.send(200, "text/html; charset=utf-8", h);
}

void handleEbasicEditorScript() {
	server.send_P(200, "application/javascript; charset=utf-8", ebasicEditorJs);
}

void handleEbasicEditorSave() {
	int n = requestedSlot();
	if (n < 0) { server.send(400, "text/plain", "Ungueltiger Slot."); return; }
	if (!filesystemReady || basicCaptureActive || dumpCaptureActive ||
	    dumpCaptureCandidate || serialTestPending) {
		server.send(409, "text/plain", "Dateisystem nicht bereit oder serieller Transfer aktiv.");
		return;
	}
	String hex = server.arg("content");
	if (!validBasicHex(hex)) {
		server.send(400, "text/plain", "Ungueltiges eBASIC-Programm.");
		return;
	}
	if (!recoverBasicSlot(n) ||
	    (LittleFS.exists(BASIC_TEMP_FILE) && !LittleFS.remove(BASIC_TEMP_FILE))) {
		server.send(500, "text/plain", "Sicherung oder temporaere Datei konnte nicht vorbereitet werden.");
		return;
	}
	File f = LittleFS.open(BASIC_TEMP_FILE, "w");
	if (!f) { server.send(500, "text/plain", "Temporaere Datei konnte nicht angelegt werden."); return; }
	bool ok = true;
	uint8_t block[128];
	for (size_t offset = 0; offset < hex.length() / 2 && ok;) {
		size_t count = min(sizeof(block), hex.length() / 2 - offset);
		for (size_t i = 0; i < count; i++) ok = basicHexByte(hex, offset + i, block[i]) && ok;
		if (ok) ok = f.write(block, count) == count;
		offset += count;
	}
	f.close();
	String error;
	if (ok) ok = publishBasicTemp(n, error);
	if (!ok) {
		if (!error.length()) error = "Schreibfehler.";
		if (LittleFS.exists(BASIC_TEMP_FILE) && !LittleFS.remove(BASIC_TEMP_FILE))
			error += " Temporaere Datei konnte nicht geloescht werden.";
		server.send(500, "text/plain", error);
		return;
	}
	transferStatus = "eBASIC Slot " + String(n) + " im Editor gespeichert.";
	server.send(200, "text/plain", "Gespeichert.");
}

void handleEbasicDownload() {
	int n = requestedSlot();
	if (n < 0) { server.send(400, "text/plain", "Ungueltiger Slot."); return; }
	if (!filesystemReady || basicCaptureActive) {
		server.send(409, "text/plain", "Dateisystem nicht bereit oder eBASIC-Transfer aktiv.");
		return;
	}
	if (!recoverBasicSlot(n)) {
		server.send(500, "text/plain", "eBASIC-Sicherung konnte nicht wiederhergestellt werden.");
		return;
	}
	File f = LittleFS.open(basicSlotPath(n), "r");
	if (!f) { server.send(404, "text/plain", "Slot ist leer."); return; }
	server.streamFile(f, "application/octet-stream");
	f.close();
}

void handleEbasicDelete() {
	int n = requestedSlot();
	if (n < 0) { server.send(400, "text/plain", "Ungueltiger Slot."); return; }
	if (!filesystemReady || basicCaptureActive) {
		server.send(409, "text/plain", "Dateisystem nicht bereit oder eBASIC-Transfer aktiv.");
		return;
	}
	if (!recoverBasicSlot(n) || !LittleFS.remove(basicSlotPath(n))) {
		server.send(500, "text/plain", "eBASIC-Slot konnte nicht geloescht werden.");
		return;
	}
	server.sendHeader("Location", "/ebasic");
	server.send(303);
}

uint8_t dumpKindFromName(const String &name) {
	if (name.startsWith("rom-v-") || name.startsWith("rom-visible-")) return DUMP_VISIBLE_ROM;
	if (name.startsWith("rom-i-") || name.startsWith("rom-internal-")) return DUMP_INTERNAL_ROM;
	if (name.startsWith("ram-")) return DUMP_RAM;
	if (name.startsWith("rom-c-")) return DUMP_CART;
	return DUMP_NONE;
}

bool validDumpName(const String &name) {
	if (dumpKindFromName(name) == DUMP_NONE || !name.endsWith(".bin")) return false;
	for (size_t i = 0; i < name.length(); i++) {
		char c = name[i];
		if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
		      (c >= '0' && c <= '9') || c == '-' || c == '.'))
			return false;
	}
	return name.indexOf("..") < 0;
}

// ESP8266 LittleFS permits renaming to 32-character names but refuses to open them.
bool recoverDumpName(String &name) {
	if (name.length() < 32) return true;
	String prefix;
	size_t oldPrefixLength;
	if (name.startsWith("rom-visible-")) {
		prefix = "rom-v-";
		oldPrefixLength = 12;
	} else if (name.startsWith("rom-internal-")) {
		prefix = "rom-i-";
		oldPrefixLength = 13;
	} else return false;
	if (!LittleFS.exists("/" + name)) return false;
	String stem = prefix + name.substring(oldPrefixLength, name.length() - 4);
	for (uint8_t i = 0; i < 100; i++) {
		String replacement = stem + (i ? "-" + String(i) : String("")) + ".bin";
		if (replacement.length() >= 32) return false;
		if (LittleFS.exists("/" + replacement)) continue;
		if (!LittleFS.rename("/" + name, "/" + replacement)) return false;
		name = replacement;
		return true;
	}
	return false;
}

void appendDumpLink(String &html, String name, size_t size) {
	if (name.startsWith("/")) name.remove(0, 1);
	if (!validDumpName(name)) return;
	html += "<tr><td><a href='/dump?name=" + escapeHtml(name) + "'>" + escapeHtml(name) +
	        "</a></td><td>" + String(size) + " bytes</td><td>"
	        "<form style='display:inline' method='POST' action='/delete-dump'>"
	        "<input type='hidden' name='name' value='" + escapeHtml(name) + "'>"
	        "<button>Loeschen</button></form></td></tr>";
}

void handleDumps() {
	String h = htmlHeader("ROM- und RAM-Dumps");
	h += "<p>Dumps werden erst nach vollstaendig geprueften Bloecken "
	     "und gueltiger Endmarkierung veroeffentlicht.</p>";
	h += "<p>Transferstatus: " + escapeHtml(transferStatus) + "</p>";
	h += "<table><tr><th>Datei</th><th>Groesse</th><th>Aktion</th></tr>";
	#if defined(ESP8266)
		Dir dir = LittleFS.openDir("/");
		while (dir.next()) appendDumpLink(h, dir.fileName(), dir.fileSize());
	#else
		File root = LittleFS.open("/");
		if (root) {
			File entry = root.openNextFile();
			while (entry) {
				appendDumpLink(h, String(entry.name()), entry.size());
				entry = root.openNextFile();
			}
		}
	#endif
	h += "</table><p><a href='/'>&laquo; Zurueck</a></p></body></html>";
	server.send(200, "text/html; charset=utf-8", h);
}

void appendDumpOptions(String &html, const char *field) {
	html += "<select name='" + String(field) + "' required><option value=''>Auswaehlen</option>";
	#if defined(ESP8266)
		Dir dir = LittleFS.openDir("/");
		while (dir.next()) {
			String name = dir.fileName();
			if (name.startsWith("/")) name.remove(0, 1);
			if (validDumpName(name))
				html += "<option value='" + escapeHtml(name) + "'>" + escapeHtml(name) + "</option>";
		}
	#else
		File root = LittleFS.open("/");
		if (root) {
			File entry = root.openNextFile();
			while (entry) {
				String name = entry.name();
				if (name.startsWith("/")) name.remove(0, 1);
				if (validDumpName(name))
					html += "<option value='" + escapeHtml(name) + "'>" + escapeHtml(name) + "</option>";
				entry = root.openNextFile();
			}
		}
	#endif
	html += "</select>";
}

void handleCompareForm() {
	String h = htmlHeader("Dumps vergleichen");
	h += "<p>Es werden zwei gespeicherte Dateien desselben Dump-Typs und "
	     "derselben Groesse byteweise verglichen.</p>";
	h += "<form method='POST' action='/compare'>Erster Dump: ";
	appendDumpOptions(h, "first");
	h += "<br>Zweiter Dump: ";
	appendDumpOptions(h, "second");
	h += "<br><button>Vergleichen</button></form>";
	h += "<p><a href='/dumps'>Dumps ansehen</a></p></body></html>";
	server.send(200, "text/html; charset=utf-8", h);
}

String dumpAddress(uint8_t kind, uint32_t offset) {
	uint32_t bankSize = kind == DUMP_RAM ? 0x2000UL : 0x4000UL;
	if (kind == DUMP_VISIBLE_ROM) {
		char address[12];
		snprintf(address, sizeof(address), "0x%04lX", (unsigned long)offset);
		return String(address);
	}
	uint32_t bank = offset / bankSize;
	uint32_t addressValue = (kind == DUMP_RAM ? 0xc000UL :
	                         kind == DUMP_CART ? 0x8000UL : 0UL) + offset % bankSize;
	char location[40];
	snprintf(location, sizeof(location), "Bank %lu, Adresse 0x%04lX",
	         (unsigned long)bank, (unsigned long)addressValue);
	return String(location);
}

void handleCompare() {
	String first = server.arg("first");
	String second = server.arg("second");
	if (!validDumpName(first) || !validDumpName(second) ||
	    dumpKindFromName(first) != dumpKindFromName(second)) {
		server.send(400, "text/plain", "Bitte zwei gueltige Dumps desselben Typs auswaehlen.");
		return;
	}
	bool sameName = first == second;
	if (!recoverDumpName(first) || (!sameName && !recoverDumpName(second))) {
		server.send(500, "text/plain", "Langer Dump-Name konnte nicht sicher umbenannt werden. Datei bleibt erhalten.");
		return;
	}
	if (sameName) second = first;
	File a = LittleFS.open("/" + first, "r");
	File b = LittleFS.open("/" + second, "r");
	if (!a || !b) {
		if (a) a.close();
		if (b) b.close();
		server.send(404, "text/plain", "Mindestens ein Dump wurde nicht gefunden.");
		return;
	}
	uint32_t sizeA = a.size(), sizeB = b.size();
	if (sizeA != sizeB) {
		a.close();
		b.close();
		server.send(400, "text/plain", "Dateigroessen unterscheiden sich: " +
		            String(sizeA) + " und " + String(sizeB) + " Bytes.");
		return;
	}

	uint32_t differences = 0, firstDifference = 0;
	bool foundDifference = false, readError = false;
	for (uint32_t offset = 0; offset < sizeA; offset++) {
		int valueA = a.read(), valueB = b.read();
		if (valueA < 0 || valueB < 0) {
			readError = true;
			break;
		}
		if ((offset & 0x3ff) == 0) yield();
		if (valueA != valueB) {
			if (!foundDifference) {
				firstDifference = offset;
				foundDifference = true;
			}
			differences++;
		}
	}
	a.close();
	b.close();
	if (readError) {
		server.send(500, "text/plain", "Datei konnte waehrend des Vergleichs nicht vollstaendig gelesen werden.");
		return;
	}

	String h = htmlHeader("Vergleichsergebnis");
	h += "<p>" + escapeHtml(first) + " vs. " + escapeHtml(second) + "</p>";
	h += "<p>Groesse: " + String(sizeA) + " Bytes</p>";
	if (!foundDifference) {
		h += "<p>Die Dateien sind bytegenau identisch.</p>";
	} else {
		h += "<p>Abweichende Bytes: " + String(differences) + "<br>Erste Abweichung: "
		     + escapeHtml(dumpAddress(dumpKindFromName(first), firstDifference))
		     + " (Dateioffset " + String(firstDifference) + ").</p>";
	}
	h += "<p><a href='/compare-view?first=" + escapeHtml(first) + "&amp;second=" +
	     escapeHtml(second) + "&amp;offset=" +
	     String(foundDifference ? (firstDifference / COMPARE_PAGE_BYTES) * COMPARE_PAGE_BYTES : 0) +
	     "'>Hex-/Textansicht" + String(foundDifference ? " ab erster Abweichung" : "") + "</a></p>";
	h += "<p><a href='/compare'>Weitere vergleichen</a></p></body></html>";
	server.send(200, "text/html; charset=utf-8", h);
}

void appendDumpRow(String &html, const uint8_t *data, const uint8_t *other, size_t count) {
	const char *digits = "0123456789ABCDEF";
	for (size_t i = 0; i < 16; i++) {
		if (i >= count) {
			html += "   ";
			continue;
		}
		bool changed = data[i] != other[i];
		if (changed) html += "<mark>";
		html += digits[data[i] >> 4];
		html += digits[data[i] & 15];
		if (changed) html += "</mark>";
		html += ' ';
	}
	html += " |";
	for (size_t i = 0; i < count; i++) {
		bool changed = data[i] != other[i];
		if (changed) html += "<mark>";
		char c = data[i] >= 32 && data[i] <= 126 ? (char)data[i] : '.';
		html += escapeHtml(String(c));
		if (changed) html += "</mark>";
	}
	html += "|";
}

struct DifferenceIndex {
	uint32_t first, last, previous, next, pageCount;
	bool found, hasPrevious, hasNext;
};

bool indexDifferences(File &a, File &b, uint32_t size, uint32_t page,
                      DifferenceIndex &index);

bool indexDifferences(File &a, File &b, uint32_t size, uint32_t page,
                      DifferenceIndex &index) {
	index = {};
	if (!a.seek(0, SeekSet) || !b.seek(0, SeekSet)) return false;
	uint8_t left[128], right[128];
	for (uint32_t offset = 0; offset < size;) {
		size_t count = size - offset < sizeof(left) ? size - offset : sizeof(left);
		if (a.read(left, count) != count || b.read(right, count) != count) return false;
		for (size_t i = 0; i < count; i++) {
			if (left[i] == right[i]) continue;
			uint32_t position = offset + i;
			if (!index.found) {
				index.first = position;
				index.found = true;
			}
			index.last = position;
			if (position < page) {
				index.previous = position;
				index.hasPrevious = true;
			} else if (position - page < COMPARE_PAGE_BYTES) {
				index.pageCount++;
			} else if (!index.hasNext) {
				index.next = position;
				index.hasNext = true;
			}
		}
		offset += count;
		yield();
	}
	return true;
}

void appendDifferenceLink(String &html, const String &args, const char *label, uint32_t offset) {
	html += "<a href='/compare-view?" + args + "&amp;offset=" + String(offset) + "'>" +
	        String(label) + "</a> ";
}

void handleCompareView() {
	String first = server.arg("first"), second = server.arg("second");
	if (!validDumpName(first) || !validDumpName(second) ||
	    dumpKindFromName(first) != dumpKindFromName(second)) {
		server.send(400, "text/plain", "Bitte zwei gueltige Dumps desselben Typs auswaehlen.");
		return;
	}
	bool sameName = first == second;
	if (!recoverDumpName(first) || (!sameName && !recoverDumpName(second))) {
		server.send(500, "text/plain", "Langer Dump-Name konnte nicht sicher umbenannt werden. Datei bleibt erhalten.");
		return;
	}
	if (sameName) second = first;
	String offsetText = server.arg("offset");
	uint32_t offset = (uint32_t)offsetText.toInt();
	if (!offsetText.length() || String(offset) != offsetText) {
		server.send(400, "text/plain", "Dateioffset muss eine nichtnegative Dezimalzahl sein.");
		return;
	}
	File a = LittleFS.open("/" + first, "r");
	File b = LittleFS.open("/" + second, "r");
	if (!a || !b) {
		server.send(404, "text/plain", "Mindestens ein Dump wurde nicht gefunden.");
		return;
	}
	uint32_t size = a.size();
	if (size != b.size() || offset >= size) {
		server.send(400, "text/plain", "Dateigroessen unterscheiden sich oder Offset liegt ausserhalb des Dumps.");
		return;
	}
	offset = (offset / COMPARE_PAGE_BYTES) * COMPARE_PAGE_BYTES;
	size_t count = size - offset < COMPARE_PAGE_BYTES ? size - offset : COMPARE_PAGE_BYTES;
	uint8_t bytesA[COMPARE_PAGE_BYTES], bytesB[COMPARE_PAGE_BYTES];
	if (!a.seek(offset, SeekSet) || !b.seek(offset, SeekSet) ||
	    a.read(bytesA, count) != count || b.read(bytesB, count) != count) {
		server.send(500, "text/plain", "Dump-Seite konnte nicht gelesen werden.");
		return;
	}
	DifferenceIndex differences;
	if (!indexDifferences(a, b, size, offset, differences)) {
		server.send(500, "text/plain", "Unterschiede konnten nicht vollstaendig gelesen werden.");
		return;
	}
	a.close();
	b.close();
	String h = htmlHeader("Dump-Vergleich: Hex und Text");
	h += "<p>A: " + escapeHtml(first) + "<br>B: " + escapeHtml(second) +
	     "</p><p>Gelb: abweichende Bytes. Text: druckbares ASCII, sonst Punkt; "
	     "andere Kodierungen und BASIC-Tokens werden nicht dekodiert.</p>";
	String args = "first=" + escapeHtml(first) + "&amp;second=" + escapeHtml(second);
	if (offset >= COMPARE_PAGE_BYTES)
		h += "<a href='/compare-view?" + args + "&amp;offset=" + String(offset - COMPARE_PAGE_BYTES) + "'>Vorherige</a> ";
	if (offset + count < size)
		h += "<a href='/compare-view?" + args + "&amp;offset=" + String(offset + COMPARE_PAGE_BYTES) + "'>Naechste</a>";
	if (differences.found) {
		h += "<p>";
		appendDifferenceLink(h, args, "Erster Unterschied", differences.first);
		if (differences.hasPrevious)
			appendDifferenceLink(h, args, "Vorheriger Unterschied", differences.previous);
		if (differences.hasNext)
			appendDifferenceLink(h, args, "Naechster Unterschied", differences.next);
		appendDifferenceLink(h, args, "Letzter Unterschied", differences.last);
		h += "</p>";
	}
	h += "<form action='/compare-view' method='GET'>"
	     "<input type='hidden' name='first' value='" + escapeHtml(first) + "'>"
	     "<input type='hidden' name='second' value='" + escapeHtml(second) + "'>"
	     "Dateioffset (dezimal): <input name='offset' type='number' min='0' max='" +
	     String(size - 1) + "' value='" + String(offset) + "'><button>Gehe zu</button></form>";
	h += "<div style='overflow-x:auto'><pre>";
	for (size_t i = 0; i < count; i += 16) {
		size_t lineCount = count - i < 16 ? count - i : 16;
		h += escapeHtml(dumpAddress(dumpKindFromName(first), offset + i));
		h += " (Offset " + String(offset + i) + ")\nA: ";
		appendDumpRow(h, bytesA + i, bytesB + i, lineCount);
		h += "\nB: ";
		appendDumpRow(h, bytesB + i, bytesA + i, lineCount);
		h += "\n\n";
	}
	h += "</pre></div><h3>Unterschiede auf dieser Seite: " + String(differences.pageCount) + "</h3>";
	if (differences.pageCount) {
		h += "<ul>";
		unsigned shown = 0;
		for (size_t i = 0; i < count && shown < 16; i++) {
			if (bytesA[i] == bytesB[i]) continue;
			char values[8];
			snprintf(values, sizeof(values), "%02X/%02X", bytesA[i], bytesB[i]);
			h += "<li>" + escapeHtml(dumpAddress(dumpKindFromName(first), offset + i)) +
			     " (Offset " + String(offset + i) + "): " + String(values) + "</li>";
			shown++;
		}
		h += "</ul>";
		if (differences.pageCount > shown) h += "<p>Weitere Unterschiede sind oben markiert.</p>";
	}
	h += "<p><a href='/compare'>Weitere vergleichen</a></p></body></html>";
	server.send(200, "text/html; charset=utf-8", h);
}

void handleDumpDownload() {
	String name = server.arg("name");
	if (!validDumpName(name)) {
		server.send(400, "text/plain", "Ungueltiger Dump-Name");
		return;
	}
	if (!recoverDumpName(name)) {
		server.send(500, "text/plain", "Langer Dump-Name konnte nicht sicher umbenannt werden. Datei bleibt erhalten.");
		return;
	}
	File f = LittleFS.open("/" + name, "r");
	if (!f) {
		server.send(404, "text/plain", "Dump nicht gefunden");
		return;
	}
	server.sendHeader("Content-Disposition", "attachment; filename=\"" + name + "\"");
	server.streamFile(f, "application/octet-stream");
	f.close();
}

void handleDeleteDump() {
	String name = server.arg("name");
	if (!validDumpName(name)) {
		server.send(400, "text/plain", "Ungueltiger Dump-Name");
		return;
	}
	if (!LittleFS.exists("/" + name) || !LittleFS.remove("/" + name)) {
		server.send(500, "text/plain", "Dump konnte nicht geloescht werden.");
		return;
	}
	server.sendHeader("Location", "/dumps");
	server.send(303);
}

static const char *RETENTION_TEMP = "/retention.tmp";
static const uint32_t RETENTION_BYTES = 4UL * 8192;

bool validRetentionReportName(const String &name) {
	if (!name.startsWith("ret-") || !name.endsWith(".txt") || name.length() > 31)
		return false;
	for (size_t i = 4; i < name.length() - 4; i++)
		if (!((name[i] >= '0' && name[i] <= '9') || name[i] == '-')) return false;
	return name.length() > 8;
}

void appendRetentionReport(String &html, String name) {
	if (name.startsWith("/")) name.remove(0, 1);
	if (validRetentionReportName(name))
		html += "<li><a href='/retention-report?name=" + escapeHtml(name) + "'>" +
		        escapeHtml(name) + "</a></li>";
}

void handleRetentionForm() {
	String h = htmlHeader("RAM-Erhaltung auswerten");
	h += "<p>Je Durchlauf den unmittelbar nach dem Schreiben empfangenen Referenz-Dump "
	     "und den danach aufgenommenen Dump auswaehlen. Fuer jeden Lauf neu schreiben. "
	     "Alle 12 Dateien muessen verschieden und vollstaendig sein.</p>"
	     "<p>Nur Bytes, die in allen sechs Referenzen und Folgedumps zum jeweiligen "
	     "Muster passen, werden aufgefuehrt. Das sind Kandidaten, kein Nachweis fuer "
	     "freie oder batteriegepufferte Speicherbereiche.</p>"
	     "<form method='POST' action='/retention'>";
	for (uint8_t i = 0; i < 6; i++) {
		h += "<h3>Muster " + String(i / 2 + 1) + (i % 2 ? ": interne Programme" : ": OFF/ON") + "</h3>";
		h += "Referenz: ";
		String first = "first" + String(i);
		appendDumpOptions(h, first.c_str());
		h += " Danach: ";
		String second = "second" + String(i);
		appendDumpOptions(h, second.c_str());
	}
	h += "<p><button>Auswerten und Bericht speichern</button></p></form><h3>Gespeicherte Berichte</h3><ul>";
	#if defined(ESP8266)
		Dir dir = LittleFS.openDir("/");
		while (dir.next()) appendRetentionReport(h, dir.fileName());
	#else
		File root = LittleFS.open("/");
		if (root) {
			File entry = root.openNextFile();
			while (entry) {
				appendRetentionReport(h, String(entry.name()));
				entry = root.openNextFile();
			}
		}
	#endif
	h += "</ul></body></html>";
	server.send(200, "text/html; charset=utf-8", h);
}

uint8_t retentionExpected(uint32_t offset, uint8_t run) {
	const uint8_t patterns[] = {0x00, 0x55, 0xaa};
	uint16_t address = 0xc000 + offset % 8192;
	return (uint8_t)((address >> 8) ^ address ^ (offset / 8192) ^ patterns[run / 2]);
}

bool retentionReportLine(File &file, const String &line) {
	return file.print(line) == line.length();
}

void handleRetentionAnalysis() {
	if (!filesystemReady || dumpCaptureActive || dumpCaptureCandidate || basicCaptureActive ||
	    serialTestPending || serialConsoleActive) {
		server.send(409, "text/plain", "Dateisystem nicht bereit oder serielle Funktion aktiv.");
		return;
	}
	String names[12];
	for (uint8_t i = 0; i < 6; i++) {
		names[2 * i] = server.arg("first" + String(i));
		names[2 * i + 1] = server.arg("second" + String(i));
	}
	for (uint8_t i = 0; i < 12; i++) {
		if (!validDumpName(names[i]) || dumpKindFromName(names[i]) != DUMP_RAM) {
			server.send(400, "text/plain", "Bitte fuer jeden Durchlauf zwei gueltige RAM-Dumps auswaehlen.");
			return;
		}
		for (uint8_t j = 0; j < i; j++) {
			if (names[i] == names[j]) {
				server.send(400, "text/plain", "Alle 12 RAM-Dumps muessen verschieden sein.");
				return;
			}
		}
	}
	uint8_t *matches = (uint8_t *)malloc(RETENTION_BYTES / 8);
	if (!matches) {
		server.send(500, "text/plain", "Nicht genug ESP-Arbeitsspeicher fuer die Auswertung.");
		return;
	}
	memset(matches, 0xff, RETENTION_BYTES / 8);
	uint32_t beforeCounts[6] = {}, afterCounts[6] = {};
	bool ok = true;
	for (uint8_t run = 0; run < 6 && ok; run++) {
		File before = LittleFS.open("/" + names[2 * run], "r");
		File after = LittleFS.open("/" + names[2 * run + 1], "r");
		if (!before || !after || before.size() != RETENTION_BYTES || after.size() != RETENTION_BYTES) {
			ok = false;
		} else {
			for (uint32_t pos = 0; pos < RETENTION_BYTES; pos++) {
				int a = before.read(), b = after.read();
				if (a < 0 || b < 0) { ok = false; break; }
				uint8_t expected = retentionExpected(pos, run);
				if (a == expected) beforeCounts[run]++;
				if (a == expected && b == expected) afterCounts[run]++;
				else matches[pos / 8] &= ~(1u << (pos % 8));
				if ((pos & 1023) == 0) yield();
			}
		}
		if (before) before.close();
		if (after) after.close();
	}
	if (!ok) {
		free(matches);
		server.send(400, "text/plain", "RAM-Dump fehlt, ist unvollstaendig oder konnte nicht gelesen werden.");
		return;
	}
	String report;
	for (uint8_t i = 0; i < 100; i++) {
		report = "/ret-" + String(millis()) + "-" + String(i) + ".txt";
		if (!LittleFS.exists(report)) break;
		report = "";
	}
	if (!report.length() || (LittleFS.exists(RETENTION_TEMP) && !LittleFS.remove(RETENTION_TEMP))) {
		free(matches);
		server.send(500, "text/plain", "Bericht konnte nicht vorbereitet werden.");
		return;
	}
	File out = LittleFS.open(RETENTION_TEMP, "w");
	if (!out) {
		free(matches);
		server.send(500, "text/plain", "Temporaerer Bericht konnte nicht angelegt werden.");
		return;
	}
	ok = retentionReportLine(out, "RAM-ERHALTUNG: EXPERIMENTELLE KANDIDATEN\n"
		"Kein Nachweis fuer freie, unabhaengige oder batteriegepufferte Bereiche.\n"
		"Cartridge-Start, Aliase und interne Programme beeinflussen die Messung.\n\n");
	for (uint8_t run = 0; run < 6 && ok; run++) {
		ok = retentionReportLine(out, "Muster " + String(run / 2 + 1) +
			(run % 2 ? " intern: " : " OFF/ON: ") + names[2 * run] + " -> " +
			names[2 * run + 1] + "\nReferenz passend: " + String(beforeCounts[run]) +
			"; danach weiterhin passend: " + String(afterCounts[run]) + " von 32768\n");
	}
	uint32_t total = 0;
	for (uint8_t bank = 0; bank < 4 && ok; bank++) {
		uint32_t begin = (uint32_t)bank * 8192, end = begin + 8192, count = 0;
		for (uint32_t pos = begin; pos < end; pos++)
			if (matches[pos / 8] & (1u << (pos % 8))) count++;
		total += count;
		ok = retentionReportLine(out, "\nBank " + String(bank) + ": " + String(count) +
			" / 8192 Bytes in allen sechs Laeufen passend\n");
		for (uint32_t pos = begin; pos < end && ok;) {
			if (!(matches[pos / 8] & (1u << (pos % 8)))) { pos++; continue; }
			uint32_t start = pos++;
			while (pos < end && (matches[pos / 8] & (1u << (pos % 8)))) pos++;
			char range[48];
			snprintf(range, sizeof(range), "  %04lX-%04lX (%lu Bytes)\n",
			         (unsigned long)(0xc000 + start - begin),
			         (unsigned long)(0xc000 + pos - 1 - begin),
			         (unsigned long)(pos - start));
			ok = retentionReportLine(out, String(range));
			yield();
		}
	}
	if (ok) ok = retentionReportLine(out, "\nGesamt: " + String(total) + " / 32768 Bytes\n");
	out.close();
	free(matches);
	if (!ok || !LittleFS.rename(RETENTION_TEMP, report)) {
		bool removed = !LittleFS.exists(RETENTION_TEMP) || LittleFS.remove(RETENTION_TEMP);
		server.send(500, "text/plain", removed ? "Bericht konnte nicht gespeichert werden." :
		            "Bericht konnte nicht gespeichert und Tempdatei nicht entfernt werden.");
		return;
	}
	String h = htmlHeader("RAM-Erhaltung: Ergebnis");
	h += "<p>In allen sechs Laeufen passend: " + String(total) +
	     " / 32768 Bytes. Nur experimentelle Kandidaten; Bankspiegelungen moeglich.</p>"
	     "<p><a href='/retention-report?name=" + escapeHtml(report.substring(1)) +
	     "'>Gespeicherten Bericht mit allen Bereichen herunterladen</a></p>"
	     "<p><a href='/retention'>Weitere Auswertung</a></p></body></html>";
	server.send(200, "text/html; charset=utf-8", h);
}

void handleRetentionReport() {
	String name = server.arg("name");
	if (!validRetentionReportName(name)) {
		server.send(400, "text/plain", "Ungueltiger Berichtsname.");
		return;
	}
	File f = LittleFS.open("/" + name, "r");
	if (!f) { server.send(404, "text/plain", "Bericht nicht gefunden."); return; }
	server.streamFile(f, "text/plain; charset=utf-8");
	f.close();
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

void handleSerialConfigForm() {
	String h = htmlHeader("Dump-Uebertragungsgeschwindigkeit");
	h += "<p>Diese Baudrate muss mit der an der Cartridge gewaehlten Rate "
	     "uebereinstimmen. Aktuell: <b>" + String(dumpSerialBaud) + " Baud</b>.</p>";
	h += "<form method='POST' action='/serial'><label>Baudrate: <select name='baud'>";
	for (size_t i = 0; i < SERIAL_BAUD_OPTION_COUNT; i++) {
		uint32_t baud = SERIAL_BAUD_OPTIONS[i];
		h += "<option value='" + String(baud) + "'";
		if (baud == dumpSerialBaud) h += " selected";
		h += ">" + String(baud) + "</option>";
	}
	h += "</select></label> <button>Speichern und anwenden</button></form>";
	h += "<p>Die Einstellung wird gespeichert und sofort fuer die serielle "
	     "Verbindung aktiviert. Fuer eBASIC SAVE/LOAD muss 9600 Baud "
	     "ausgewaehlt sein, da die BASIC-Cartridge weiterhin fest auf 9600 "
	     "Baud sendet.</p>";
	h += "<p>Nach dem Einstellen am GL6000SL im Multi-Test-Menue dieselbe "
	     "Rate mit <b>B</b> einstellen und <b>T</b> fuer den 128-Byte-Test "
	     "druecken. Die Erfolgsmeldung erscheint hier auf der Startseite.</p>";
	h += "<p><a href='/'>Zurueck</a></p></body></html>";
	server.send(200, "text/html; charset=utf-8", h);
}

void handleSerialConfigSave() {
	if (dumpCaptureActive || dumpCaptureCandidate || basicCaptureActive || serialTestPending || serialConsoleActive) {
		server.send(409, "text/plain", "Baudrate waehrend eines seriellen Transfers nicht aenderbar.");
		return;
	}
	if (!filesystemReady) {
		server.send(500, "text/plain", "Dateisystem nicht verfuegbar; Baudrate nicht gespeichert.");
		return;
	}
	String value = server.arg("baud");
	uint32_t baud = (uint32_t)value.toInt();
	if (!supportedSerialBaud(baud) || String(baud) != value) {
		server.send(400, "text/plain", "Baudrate muss 9600, 14400, 19200 oder 23040 sein.");
		return;
	}
	if (!saveDumpSerialBaud(baud)) {
		server.send(500, "text/plain", "Baudrate konnte nicht gespeichert werden.");
		return;
	}
	dumpSerialBaud = baud;
	transferStatus = "Dump-UART auf " + String(dumpSerialBaud) + " Baud gesetzt.";
	server.sendHeader("Location", "/serial");
	server.send(303);
	Serial.end();
	Serial.begin(dumpSerialBaud);
}

void appendConsoleByte(char value) {
	if (value != '\n' && value != '\r' && value != '\t' &&
	    (value < 32 || value > 126)) value = '.';
	if (serialConsoleLength == sizeof(serialConsoleBuffer)) {
		serialConsoleStart = (serialConsoleStart + 1) % sizeof(serialConsoleBuffer);
		serialConsoleLength--;
	}
	serialConsoleBuffer[(serialConsoleStart + serialConsoleLength) % sizeof(serialConsoleBuffer)] = value;
	serialConsoleLength++;
}

void handleConsole() {
	String h = htmlHeader("Serielle Konsole");
	h += serialConsoleActive ? "<p>Konsole aktiv.</p>" : "<p>Konsole aus.</p>";
	h += "<p>Im Konsolenmodus sind Dump-Empfang und BASIC-Speicherung deaktiviert. "
	     "Empfang zeigt nur die letzten 1024 Zeichen; keine binaere Protokollanalyse. "
	     "Zum Aktualisieren Seite neu laden.</p>";
	h += "<form method='POST' action='/console-mode'><button name='mode' value='";
	h += serialConsoleActive ? "off'>Konsole ausschalten" : "on'>Konsole einschalten";
	h += "</button></form><pre style='white-space:pre-wrap'>";
	String text;
	for (uint16_t i = 0; i < serialConsoleLength; i++)
		text += serialConsoleBuffer[(serialConsoleStart + i) % sizeof(serialConsoleBuffer)];
	h += escapeHtml(text);
	h += "</pre>";
	if (serialConsoleActive) {
		h += "<form method='POST' action='/console-send'><input name='text' maxlength='128'>"
		     "<button name='mode' value='ack'>An MegaCart (Quittung)</button>"
		     "<button name='mode' value='raw'>Roh senden (nicht MegaCart)</button></form>"
		     "<p>MegaCart-Konsole: 9600 Baud, auf dem 6000er zuerst S starten. "
		     "Quittung bestaetigt ein empfangenes Zeichen, nicht dessen Inhalt.</p>";
	}
	h += "</body></html>";
	server.send(200, "text/html; charset=utf-8", h);
}

void handleConsoleMode() {
	String mode = server.arg("mode");
	if (mode != "on" && mode != "off") {
		server.send(400, "text/plain", "Ungueltiger Konsolenmodus.");
		return;
	}
	if (mode == "on" && (dumpCaptureActive || dumpCaptureCandidate || basicCaptureActive || serialTestPending)) {
		server.send(409, "text/plain", "Serieller Transfer aktiv; Konsole nicht einschaltbar.");
		return;
	}
	if (serialConsoleActive && mode == "off")
		while (Serial.available()) appendConsoleByte((char)Serial.read());
	serialConsoleActive = mode == "on";
	transferStatus = serialConsoleActive ? "Serielle Konsole aktiv; Dumps und BASIC pausiert." :
	                                     "Serielle Konsole aus; Dumps und BASIC aktiv.";
	server.sendHeader("Location", "/console");
	server.send(303);
}

void handleConsoleSend() {
	if (!serialConsoleActive) {
		server.send(409, "text/plain", "Serielle Konsole ist nicht aktiv.");
		return;
	}
	String text = server.arg("text");
	if (!text.length() || text.length() > 128) {
		server.send(400, "text/plain", "Text muss 1 bis 128 ASCII-Zeichen enthalten.");
		return;
	}
	for (size_t i = 0; i < text.length(); i++) {
		if (text[i] < 32 || text[i] > 126) {
			server.send(400, "text/plain", "Nur druckbares ASCII ist erlaubt.");
			return;
		}
	}
	if (server.arg("mode") == "ack") {
		if (dumpSerialBaud != 9600) {
			server.send(409, "text/plain", "MegaCart-Konsole benoetigt 9600 Baud.");
			return;
		}
		while (Serial.available()) appendConsoleByte((char)Serial.read());
		if (!synchronizeReceiver()) {
			server.send(504, "text/plain", "Keine Synchronisationsquittung vom 6000er; kein Text gesendet.");
			return;
		}
		for (size_t i = 0; i <= text.length(); i++) {
			uint8_t value = i == text.length() ? '\n' : (uint8_t)text[i];
			if (Serial.write(value) != 1) {
				server.send(500, "text/plain", "Senden fehlgeschlagen; Text kann teilweise uebertragen sein.");
				return;
			}
			uint32_t started = millis();
			bool acknowledged = false;
			while ((uint32_t)(millis() - started) < 1500) {
				if (Serial.available()) {
					int response = Serial.read();
					if (response == 6) { acknowledged = true; break; }
					if (response == 21) {
						server.send(409, "text/plain", "6000er meldet ungueltige Eingabe; Text kann teilweise uebertragen sein.");
						return;
					}
					appendConsoleByte((char)response);
				}
				yield();
			}
			if (!acknowledged) {
				server.send(504, "text/plain", "Keine Quittung vom 6000er; Text kann teilweise uebertragen sein.");
				return;
			}
			delay(20);
		}
		server.sendHeader("Location", "/console");
		server.send(303);
		return;
	}
	if (server.arg("mode") != "raw" && server.arg("mode").length()) {
		server.send(400, "text/plain", "Ungueltige Sendeart.");
		return;
	}
	if (Serial.write((const uint8_t *)text.c_str(), text.length()) != text.length() ||
	    Serial.write((uint8_t)'\n') != 1) {
		server.send(500, "text/plain", "Senden fehlgeschlagen; Text kann teilweise uebertragen sein.");
		return;
	}
	server.sendHeader("Location", "/console");
	server.send(303);
}

void handleHelp() {
	String h = htmlHeader("eBASIC und Anschluss");
	h += F("<p>eBASIC: <code>SAVE &quot;0&quot;</code> und <code>LOAD &quot;0&quot;</code> "
	       "speichern und laden die Slots 0-9. <a href='/ebasic'>Programme</a>.</p>"
	       "<h3>Wemos D1 mini und SparkFun BOB-12009</h3><p>Nur spannungsfrei verbinden. "
	       "Vorher DB25-Nummerierung, Platinenbeschriftung, Pegel und gemeinsame Masse pruefen.</p>"
	       "<table><tr><th>Quelle</th><th>Pegelwandler</th><th>Ziel</th></tr>"
	       "<tr><td>Wemos 5V (USB)</td><td>HV</td><td>High-Referenz</td></tr>"
	       "<tr><td>Wemos 3V3</td><td>LV</td><td>Low-Referenz</td></tr>"
	       "<tr><td>Wemos GND</td><td>GND</td><td>GL DB25 Pin 18-25 (GND)</td></tr>"
	       "<tr><td>GL DB25 Pin 2 (D0)</td><td>HV1 zu LV1</td><td>Wemos RX/GPIO3</td></tr>"
	       "<tr><td>Wemos TX/GPIO1</td><td>LV2 zu HV2</td><td>GL DB25 Pin 11 (BUSY)</td></tr></table>"
	       "<p>ESP-Eingaenge sind nicht 5V-tolerant! Wemos separat ueber USB versorgen. "
	       "Den 1k-Pulldown aus FTDI-Anleitungen nicht zusaetzlich an BUSY anschliessen: "
	       "er kann den Pull-up des BOB-12009 herunterziehen. TX/RX beim Flashen abziehen. "
	       "Wandler nicht an ausgeschalteten GL angeschlossen lassen, solange Rueckspeisung "
	       "nicht ausgeschlossen ist. Keine Statusausgaben auf TX: das ist die BASIC-Datenleitung.</p>"
	       "<p>Uebertragung und Pinout sind mit dieser Firmware noch nicht auf echter Hardware verifiziert; "
	       "bei einem Fehler kann vorhandener RAM-Inhalt verloren gehen. Keine WLAN-Scans oder Webzugriffe waehrend Transfers.</p>"
	       "<h3>ROM-/RAM-Diagnose-Cartridge</h3><p>D startet den sichtbaren 16-KiB-ROM-Dump, "
	       "I den experimentellen 1-MiB-internen ROM-Dump ueber die 64 im MAME-Modell "
	       "beschriebenen Bankwerte 0-63 und R einen Snapshot der vier 8-KiB-RAM-Banken "
	       "C000-DFFF. Die interne ROM-Bankzuordnung ist auf echter Hardware ungetestet. "
	       "RAM-Aufnahmen enthalten auch Arbeitsspeicher der laufenden Cartridge; fuer "
	       "einen moeglichst aussagekraeftigen Vorher/Nachher-Vergleich zuerst R, dann "
	       "den RAM-Test und nochmals R starten. Unter <a href='/dumps'>Dumps</a> laden "
	       "oder unter <a href='/compare'>Vergleichen</a> zwei gleichartige Dateien "
	       "byteweise vergleichen. Waerend eines Transfers keine Webseiten laden oder "
	       "WLAN-Scans starten.</p>");
	h += "</body></html>";
	server.send(200, "text/html; charset=utf-8", h);
}

void setupWeb() {
	server.on("/", handleRoot);
	server.on("/ebasic", HTTP_GET, handleEbasicSlots);
	server.on("/ebasic-edit", HTTP_GET, handleEbasicEditor);
	server.on("/ebasic-edit", HTTP_POST, handleEbasicEditorSave);
	server.on("/ebasic-editor.js", HTTP_GET, handleEbasicEditorScript);
	server.on("/ebasic-slot", HTTP_GET, handleEbasicDownload);
	server.on("/ebasic-delete", HTTP_POST, handleEbasicDelete);
	server.on("/dumps", HTTP_GET, handleDumps);
	server.on("/dump", HTTP_GET, handleDumpDownload);
	server.on("/delete-dump", HTTP_POST, handleDeleteDump);
	server.on("/compare", HTTP_GET, handleCompareForm);
	server.on("/compare", HTTP_POST, handleCompare);
	server.on("/compare-view", HTTP_GET, handleCompareView);
	server.on("/retention", HTTP_GET, handleRetentionForm);
	server.on("/retention", HTTP_POST, handleRetentionAnalysis);
	server.on("/retention-report", HTTP_GET, handleRetentionReport);
	server.on("/console", HTTP_GET, handleConsole);
	server.on("/console-mode", HTTP_POST, handleConsoleMode);
	server.on("/console-send", HTTP_POST, handleConsoleSend);
	server.on("/wifi", HTTP_GET, handleWifiForm);
	server.on("/wifi", HTTP_POST, handleWifiSave);
	server.on("/serial", HTTP_GET, handleSerialConfigForm);
	server.on("/serial", HTTP_POST, handleSerialConfigSave);
	server.on("/hilfe", HTTP_GET, handleHelp);
	server.begin();
}

void handleSerialProtocol() {
	if (serialConsoleActive) {
		while (Serial.available()) appendConsoleByte((char)Serial.read());
		return;
	}
	if ((dumpCaptureActive || serialTestPending) &&
	    millis() - dumpLastByteAt > ROM_CAPTURE_TIMEOUT_MS)
		abortDumpCapture("Dump abgebrochen: Zeitlimit; unvollstaendige Datei verworfen.");
	if (basicCaptureActive && millis() - dumpLastByteAt > 30000UL)
		abortBasicCapture("eBASIC SAVE: Zeitlimit; unvollstaendige Datei verworfen.");

	while (Serial.available()) {
		int value = Serial.read();
		if (dumpCaptureActive || dumpCaptureCandidate || basicCaptureActive) {
			dumpLastByteAt = millis();
			if (value == '\n') {
				if (dumpLineLength >= sizeof(dumpLine)) {
					if (basicCaptureActive) abortBasicCapture("eBASIC SAVE: Zeile zu lang.");
					else abortDumpCapture("Dump abgebrochen: Zeile zu lang.");
					continue;
				}
				dumpLine[dumpLineLength++] = '\n';
				processDumpLine();
				dumpCaptureCandidate = dumpCaptureActive || basicCaptureActive || serialTestPending;
				dumpLineLength = 0;
			} else if (dumpLineLength >= sizeof(dumpLine) - 1) {
				if (basicCaptureActive) abortBasicCapture("eBASIC SAVE: Zeile zu lang.");
				else abortDumpCapture("Dump abgebrochen: Zeile zu lang.");
			} else {
				dumpLine[dumpLineLength++] = (char)value;
			}
			continue;
		}

		if (value == 'G') {
			dumpCaptureCandidate = true;
			dumpLineLength = 0;
			dumpLine[dumpLineLength++] = 'G';
			dumpLastByteAt = millis();
			continue;
		}
	}
}

void setup() {
	Serial.begin(dumpSerialBaud);
	WiFi.mode(WIFI_AP_STA);
	WiFi.softAP(AP_SSID, AP_PASS);
	filesystemReady = LittleFS.begin();
	if (!filesystemReady) {
		transferStatus = "Dateisystem konnte nicht gestartet werden.";
		setupWeb();
		return;
	}
	loadDumpSerialBaud();
	seedEbasicExamples();
	loadAndConnectWifi();
	configTime(0, 0, "pool.ntp.org", "time.nist.gov");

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
