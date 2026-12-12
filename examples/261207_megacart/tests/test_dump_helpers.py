#!/usr/bin/env python3
"""Exercise the sketch's dump naming and display helpers with a host filesystem stub."""

import subprocess
import tempfile
import unittest
from pathlib import Path

from build_utils import prune_timestamped_bins

SKETCH = (Path(__file__).resolve().parents[1] / "esp_megacart" / "esp_megacart.ino").read_text()


def section(start, end):
    return SKETCH[SKETCH.index(start):SKETCH.index(end)]


class DumpHelpersTest(unittest.TestCase):
    def test_build_retention_keeps_only_current_matching_image(self):
        with tempfile.TemporaryDirectory() as temporary:
            output = Path(temporary)
            keep = output / "megacart-64k-20261207-100000Z.bin"
            old = output / "megacart-64k-20261207-090000Z.bin"
            other = output / "megacart-esp8266-20261207-090000Z.bin"
            unrelated = output / "notes.bin"
            for path in (keep, old, other, unrelated):
                path.write_bytes(b"test")
            prune_timestamped_bins(output, "megacart-64k", keep)
            self.assertTrue(keep.exists())
            self.assertFalse(old.exists())
            self.assertTrue(other.exists())
            self.assertTrue(unrelated.exists())

    def test_names_recovery_and_display(self):
        helpers = "\n".join((
            section("uint16_t romCrcStep(", "bool supportedSerialBaud("),
            section("bool supportedSerialBaud(", "bool saveDumpSerialBaud("),
            section("const char *dumpPrefix(", "String escapeHtml("),
            section("String escapeHtml(", "int requestedSlot("),
            section("int requestedSlot(", "// ---- WiFi"),
            section("void handleEbasicSlots()", "uint8_t dumpKindFromName("),
            section("uint8_t dumpKindFromName(", "void appendDumpLink("),
            section("String dumpAddress(", "void handleCompare("),
            section("void handleCompare(", "void handleDeleteDump("),
            section("static const char *RETENTION_TEMP", "void appendRetentionReport("),
            section("uint8_t retentionExpected(", "void handleRetentionReport()"),
            section("void appendConsoleByte(", "void handleHelp("),
            section("void handleSerialProtocol()", "void setup() {"),
        ))
        harness = r"""
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <map>
#include <string>
#include <algorithm>
#include <vector>
using std::min;

class String : public std::string {
public:
    using std::string::string;
    String() = default;
    String(const std::string &s) : std::string(s) {}
    String(char c) : std::string(1, c) {}
    String(unsigned char n) : std::string(std::to_string(n)) {}
    String(unsigned short n) : std::string(std::to_string(n)) {}
    String(unsigned long n) : std::string(std::to_string(n)) {}
    String(unsigned int n) : std::string(std::to_string(n)) {}
    String(int n) : std::string(std::to_string(n)) {}
    bool startsWith(const char *s) const { return rfind(s, 0) == 0; }
    bool endsWith(const char *s) const {
        std::string suffix(s);
        return size() >= suffix.size() && compare(size() - suffix.size(), suffix.size(), suffix) == 0;
    }
    int indexOf(const char *s) const {
        auto pos = find(s);
        return pos == npos ? -1 : (int)pos;
    }
    String substring(size_t start, size_t end) const { return substr(start, end - start); }
    String substring(size_t start) const { return substr(start); }
    long toInt() const { return strtol(c_str(), nullptr, 10); }
    void trim() {
        while (!empty() && (back() == '\n' || back() == '\r' || back() == ' ')) pop_back();
    }
};

enum { SeekSet };
struct File {
    std::string *data = nullptr;
    size_t pos = 0;
    explicit operator bool() const { return data != nullptr; }
    size_t size() const { return data->size(); }
    void close() {}
    String readStringUntil(char delimiter) {
        auto end = data->find(delimiter, pos);
        if (end == std::string::npos) end = data->size();
        String result = data->substr(pos, end - pos);
        pos = end < data->size() ? end + 1 : end;
        return result;
    }
    int read() { return pos < data->size() ? (unsigned char)(*data)[pos++] : -1; }
    size_t read(uint8_t *buffer, size_t n) {
        n = std::min(n, data->size() - pos);
        for (size_t i = 0; i < n; i++) buffer[i] = (uint8_t)(*data)[pos++];
        return n;
    }
    size_t write(const uint8_t *buffer, size_t n) {
        data->append(reinterpret_cast<const char *>(buffer), n);
        return n;
    }
    size_t print(const String &text) { data->append(text); return text.size(); }
    bool seek(size_t at, int) {
        if (at > data->size()) return false;
        pos = at;
        return true;
    }
};

struct FakeFS {
    std::map<std::string, std::string> files;
    bool renameFails = false;
    std::string failFrom;
    bool exists(const String &path) { return files.count(path) != 0; }
    File open(const String &path, const char *mode) {
        File result;
        if (mode[0] == 'w') files[path] = "";
        if (path.size() <= 32 && exists(path)) result.data = &files[path];
        return result;
    }
    bool remove(const String &path) { return files.erase(path) != 0; }
    bool rename(const String &from, const String &to) {
        if (renameFails || from == failFrom || !exists(from) || exists(to)) return false;
        files[to] = files[from];
        files.erase(from);
        return true;
    }
} LittleFS;

struct EbasicExample { uint8_t slot; const uint8_t *data; uint16_t size; };
const uint8_t example6[] = {0x01, 0x02, 0x03};
const uint8_t example7[] = {0x10, 0x20, 0x30};
const uint8_t example8[] = {0x40, 0x50};
const uint8_t example9[] = {0x60, 0x70};
const char ebasicEditorJs[] = "editor";
const char example_source_ram_probe[] = "10 DIM M% 15\n40 IF M%?I%<>I%*13+7 THEN PRINT \"RAM TEST FAILED\"\n";
const EbasicExample ebasicExamples[] = {
    {6, example6, sizeof(example6)}, {7, example7, sizeof(example7)},
    {8, example8, sizeof(example8)}, {9, example9, sizeof(example9)}
};
void *memcpy_P(void *destination, const void *source, size_t count) {
    return memcpy(destination, source, count);
}
uint8_t pgm_read_byte(const uint8_t *address) { return *address; }

enum { DUMP_NONE, DUMP_VISIBLE_ROM, DUMP_INTERNAL_ROM, DUMP_RAM, DUMP_CART };
#define F(s) s
#define COMPARE_PAGE_BYTES 128
#define SERIAL_BAUD_FILE "/dump-baud.txt"
#define NUM_SLOTS 10
#define ROM_TEMP_FILE "/dump-capture.tmp"
#define ROM_BLOCK_SIZE 128
#define ROM_BLOCKS_PER_BANK 128
#define RAM_BLOCKS_PER_BANK 64
#define ROM_MAX_BANKS 64
#define ROM_V1_LINE_SIZE 270
#define ROM_V2_LINE_SIZE 272
#define SERIAL_TEST_BYTES 128
#define SERIAL_TEST_LINE_SIZE 262
#define ROM_CAPTURE_TIMEOUT_MS 3600000UL
const uint32_t SERIAL_BAUD_OPTIONS[] = {9600, 14400, 19200, 23040};
const size_t SERIAL_BAUD_OPTION_COUNT = sizeof(SERIAL_BAUD_OPTIONS) / sizeof(SERIAL_BAUD_OPTIONS[0]);
uint32_t dumpSerialBaud = 9600;
String transferStatus;
struct FakeSerial {
    uint32_t baud = 9600;
    std::string sent;
    std::string incoming;
    size_t readPos = 0;
    int autoResponse = 0;
    int skipResponses = 0;
    int nakAfterWrites = -1;
    bool extraOnNewline = false;
    bool syncResponse = false;
    void end() {}
    void begin(uint32_t value) { baud = value; }
    size_t write(const uint8_t *data, size_t count) {
        sent.append(reinterpret_cast<const char *>(data), count);
        return count;
    }
    size_t write(uint8_t value) {
        sent.push_back((char)value);
        if (skipResponses) skipResponses--;
        else if (nakAfterWrites == 0) incoming.push_back((char)21);
        else if (syncResponse && value == 0x55) incoming.push_back((char)6);
        else if (autoResponse) incoming.push_back((char)autoResponse);
        if (nakAfterWrites > 0) nakAfterWrites--;
        if (autoResponse && extraOnNewline && value == '\n') incoming.push_back((char)autoResponse);
        return 1;
    }
    int available() { return (int)(incoming.size() - readPos); }
    int read() { return available() ? (unsigned char)incoming[readPos++] : -1; }
} Serial;
bool serialConsoleActive = false;
bool dumpCaptureActive = false, dumpCaptureCandidate = false, serialTestPending = false;
bool basicCaptureActive = false, basicHeaderReceived = false;
uint16_t basicExpected = 0, basicReceived = 0;
uint8_t basicSlot = 0;
File basicCaptureFile;
bool filesystemReady = true;
uint16_t dumpCaptureBlocks = 0, dumpCaptureTotalBlocks = 0, dumpLineLength = 0;
uint8_t dumpCaptureKind = DUMP_NONE;
uint32_t dumpLastByteAt = 0;
char dumpLine[ROM_V2_LINE_SIZE];
File dumpCaptureFile;
String dumpCapturePath;
char serialConsoleBuffer[1024];
uint16_t serialConsoleStart = 0, serialConsoleLength = 0;
struct FakeServer {
    std::map<std::string, String> args;
    int status = 0;
    String body;
    String arg(const char *key) { return args[key]; }
    String arg(const String &key) { return args[key]; }
    bool hasArg(const char *key) { return args.count(key) != 0; }
    void send(int code, const char *, const String &text) { status = code; body = text; }
    void send_P(int code, const char *type, const char *text) { send(code, type, text); }
    void send(int code) { status = code; }
    void sendHeader(const char *, const String &) {}
    void streamFile(File &file, const char *) { status = 200; body = *file.data; }
} server;
String htmlHeader(const String &) { return "<html>"; }
void yield() {}
std::vector<unsigned long> delays;
void delay(unsigned long ms) { delays.push_back(ms); }
unsigned long millis() { static uint32_t tick = 0; return tick++; }
time_t testTime(time_t *) { return 1765100000; }
#define time testTime
""" + helpers + r"""

int main() {
    LittleFS.files["/ebasic7.bin"] = "keep";
    assert(seedEbasicExamples());
    assert(LittleFS.files["/ebasic7.bin"] == "keep");
    assert(LittleFS.files["/ebasic6.bin"] == std::string("\x01\x02\x03", 3));
    assert(LittleFS.files["/ebasic8.bin"] == std::string("\x40\x50", 2));
    assert(LittleFS.files["/ebasic9.bin"] == std::string("\x60\x70", 2));
    assert(LittleFS.exists(EBASIC_EXAMPLE_MARKER));
    LittleFS.files["/ebasic8.bin"] = "user program";
    assert(seedEbasicExamples());
    assert(LittleFS.files["/ebasic8.bin"] == "user program");
    handleEbasicSlots();
    assert(server.status == 200);
    assert(server.body.find("RAM-Byte-Test") != std::string::npos);
    assert(server.body.find("M%?I%&lt;&gt;") != std::string::npos);

    server.args["n"] = "1";
    server.args["content"] = "050A00F10D00FFFF";
    handleEbasicEditorSave();
    assert(server.status == 200);
    assert(LittleFS.files["/ebasic1.bin"] == std::string("\x05\x0a\x00\xf1\x0d\x00\xff\xff", 8));
    server.args["content"] = "050A00F10D00FF00";
    handleEbasicEditorSave();
    assert(server.status == 400 && LittleFS.files["/ebasic1.bin"].size() == 8);
    server.args["content"] = "050A00F10D00FFFF";
    LittleFS.failFrom = BASIC_TEMP_FILE;
    handleEbasicEditorSave();
    assert(server.status == 500 && LittleFS.files["/ebasic1.bin"].size() == 8);
    LittleFS.failFrom.clear();
    server.args.clear();

    LittleFS.files.clear();
    LittleFS.files[EBASIC_EXAMPLE_MARKER_V1] = "1";
    LittleFS.files["/ebasic7.bin"] = "keep";
    assert(seedEbasicExamples());
    assert(LittleFS.files["/ebasic6.bin"] == std::string("\x01\x02\x03", 3));
    assert(!LittleFS.exists("/ebasic8.bin"));
    assert(LittleFS.files["/ebasic7.bin"] == "keep");
    assert(loadDumpSerialBaud() && dumpSerialBaud == 9600 && Serial.baud == 9600);
    LittleFS.files[SERIAL_BAUD_FILE] = "19200\n";
    assert(loadDumpSerialBaud() && dumpSerialBaud == 19200 && Serial.baud == 19200);
    LittleFS.files[SERIAL_BAUD_FILE] = "bad\n";
    dumpSerialBaud = 9600;
    Serial.begin(dumpSerialBaud);
    assert(!loadDumpSerialBaud() && dumpSerialBaud == 9600 && Serial.baud == 9600);
    assert(transferStatus.find("9600") != String::npos);
    String path = newDumpCapturePath(DUMP_VISIBLE_ROM);
    assert(path.length() <= 32 && validDumpName(path.substr(1)));
    LittleFS.files[path] = "existing";
    String another = newDumpCapturePath(DUMP_VISIBLE_ROM);
    assert(another != path && another.length() <= 32);
    assert(newDumpCapturePath(DUMP_INTERNAL_ROM).length() <= 32);
    assert(newDumpCapturePath(DUMP_RAM).length() <= 32);
    assert(!validDumpName("rom-v-../slot.bin"));

    String old = "rom-visible-20261206-225756Z.bin";
    LittleFS.files["/" + old] = "original";
    String shortName = "rom-v-20261206-225756Z.bin";
    LittleFS.files["/" + shortName] = "different";
    assert(recoverDumpName(old));
    assert(old == "rom-v-20261206-225756Z-1.bin");
    assert(LittleFS.files["/" + old] == "original");
    assert(LittleFS.files["/" + shortName] == "different");
    assert(dumpKindFromName(old) == DUMP_VISIBLE_ROM);

    String failed = "rom-internal-20261206-225756Z.bin";
    LittleFS.files["/" + failed] = "keep";
    LittleFS.renameFails = true;
    assert(!recoverDumpName(failed));
    assert(LittleFS.files["/" + failed] == "keep");
    LittleFS.renameFails = false;
    assert(recoverDumpName(failed));
    assert(LittleFS.files["/" + failed] == "keep");
    assert(dumpKindFromName(failed) == DUMP_INTERNAL_ROM);
    String download = "rom-visible-20261206-225757Z.bin";
    LittleFS.files["/" + download] = "rom data";
    server.args["name"] = download;
    handleDumpDownload();
    assert(server.status == 200 && server.body == "rom data");
    assert(!LittleFS.exists("/" + download));
    assert(LittleFS.files["/rom-v-20261206-225757Z.bin"] == "rom data");
    server.args["name"] = "rom-v-missing.bin";
    handleDumpDownload();
    assert(server.status == 404);
    assert(dumpAddress(DUMP_RAM, 8192) == "Bank 1, Adresse 0xC000");
    assert(dumpAddress(DUMP_INTERNAL_ROM, 16384) == "Bank 1, Adresse 0x0000");
    assert(dumpAddress(DUMP_CART, 16384) == "Bank 1, Adresse 0x8000");
    assert(dumpKindFromName("rom-c-test.bin") == DUMP_CART);
    memcpy(dumpLine, "GL6CRT1\n", 8);
    dumpLineLength = 8;
    processDumpLine();
    assert(dumpCaptureActive && dumpCaptureKind == DUMP_CART && dumpCaptureTotalBlocks == 512);
    String cartPath = dumpCapturePath;
    std::string expected;
    for (unsigned bank = 0; bank < 4; ++bank) {
        for (unsigned offset = 0; offset < 0x4000; offset += 128) {
            std::string line = "B";
            char hex[9];
            snprintf(hex, sizeof(hex), "%02X%04X", bank, offset);
            line += hex;
            uint16_t crc = 0xffff;
            for (unsigned i = 0; i < 128; ++i) {
                uint8_t b = (uint8_t)(bank ^ offset ^ i);
                expected += (char)b;
                crc = romCrcStep(crc, b);
                snprintf(hex, sizeof(hex), "%02X", b);
                line += hex;
            }
            snprintf(hex, sizeof(hex), "%04X%04X", crc, crc);
            line += hex;
            line += '\n';
            assert(line.size() == sizeof(dumpLine));
            memcpy(dumpLine, line.data(), line.size());
            dumpLineLength = line.size();
            processDumpLine();
            assert(dumpCaptureActive);
        }
    }
    memcpy(dumpLine, "END\n", 4);
    dumpLineLength = 4;
    processDumpLine();
    assert(!dumpCaptureActive && LittleFS.files[cartPath] == expected);
    dumpSerialBaud = 9600;
    Serial.sent.clear();
    Serial.incoming.clear();
    Serial.readPos = 0;
    Serial.syncResponse = true;
    LittleFS.files["/ebasic2.bin"] = "previous";
    memcpy(dumpLine, "GL6BS2\n", 7);
    dumpLineLength = 7;
    processDumpLine();
    assert(basicCaptureActive && Serial.sent == "U\x06");
    memcpy(dumpLine, "H0003\n", 6);
    dumpLineLength = 6;
    processDumpLine();
    const unsigned char basicData[] = {0, 255, 255};
    uint16_t basicCrc = 0xffff;
    for (unsigned char c : basicData) basicCrc = romCrcStep(basicCrc, c);
    char basicFrame[32];
    snprintf(basicFrame, sizeof(basicFrame), "B00000300FFFF%04X\n", basicCrc);
    dumpLineLength = strlen(basicFrame);
    memcpy(dumpLine, basicFrame, dumpLineLength);
    processDumpLine();
    memcpy(dumpLine, "END\n", 4);
    dumpLineLength = 4;
    processDumpLine();
    assert(!basicCaptureActive && LittleFS.files["/ebasic2.bin"] == std::string("\0\xff\xff", 3));
    assert(Serial.sent == "U\x06\x06\x06\x06");
    assert(!LittleFS.exists("/ebasic2.bak"));
    Serial.sent.clear();
    Serial.incoming = "GL6BS3\n";
    Serial.readPos = 0;
    handleSerialProtocol();
    Serial.incoming += std::string("H0003\n") + basicFrame + "END\n";
    handleSerialProtocol();
    assert(!basicCaptureActive && !dumpCaptureCandidate);
    assert(LittleFS.files["/ebasic3.bin"] == std::string("\0\xff\xff", 3));
    assert(Serial.sent == "U\x06\x06\x06\x06");
    server.args["n"] = "3";
    handleEbasicSlots();
    assert(server.status == 200 && server.body.find("ebasic-slot?n=3") != String::npos);
    handleEbasicDownload();
    assert(server.status == 200 && server.body == std::string("\0\xff\xff", 3));
    basicCaptureActive = true;
    handleEbasicDelete();
    assert(server.status == 409 && LittleFS.exists("/ebasic3.bin"));
    basicCaptureActive = false;
    handleEbasicDelete();
    assert(server.status == 303 && !LittleFS.exists("/ebasic3.bin"));
    Serial.incoming.clear();
    Serial.readPos = 0;
    beginBasicCapture(2);
    memcpy(dumpLine, "H0003\n", 6);
    dumpLineLength = 6;
    processBasicLine();
    memcpy(dumpLine, "B00000300FFFF0000\n", 18);
    dumpLineLength = 18;
    processBasicLine();
    assert(!basicCaptureActive && LittleFS.files["/ebasic2.bin"] == std::string("\0\xff\xff", 3));
    assert(Serial.sent.back() == 21);
    beginBasicCapture(2);
    memcpy(dumpLine, "H0003\n", 6);
    dumpLineLength = 6;
    processBasicLine();
    dumpLineLength = strlen(basicFrame);
    memcpy(dumpLine, basicFrame, dumpLineLength);
    processBasicLine();
    LittleFS.failFrom = "/ebasic.tmp";
    memcpy(dumpLine, "END\n", 4);
    dumpLineLength = 4;
    processBasicLine();
    LittleFS.failFrom.clear();
    assert(!basicCaptureActive && LittleFS.files["/ebasic2.bin"] == std::string("\0\xff\xff", 3));
    assert(!LittleFS.exists("/ebasic2.bak") && Serial.sent.back() == 21);
    Serial.sent.clear();
    Serial.incoming.clear();
    Serial.readPos = 0;
    Serial.autoResponse = 6;
    Serial.syncResponse = false;
    Serial.extraOnNewline = true;
    delays.clear();
    sendBasicSlot(2);
    assert(Serial.sent == std::string("UH0003\n") + basicFrame + "END\n");
    assert(delays.size() == 3 + Serial.sent.size() - 1 + 3);
    assert(delays[0] == 20 && delays[1] == 20 && delays[2] == 20);
    for (size_t i = 3; i < delays.size(); i++) assert(delays[i] == 10);
    assert(transferStatus.find("gesendet") != String::npos);
    Serial.autoResponse = 0;
    Serial.extraOnNewline = false;
    Serial.incoming.clear();
    Serial.readPos = 0;
    Serial.sent.clear();
    dumpSerialBaud = 19200;
    beginBasicCapture(2);
    assert(!basicCaptureActive && Serial.sent.empty());
    assert(transferStatus.find("9600") != String::npos);
    sendBasicSlot(2);
    assert(Serial.sent.empty() && transferStatus.find("9600") != String::npos);
    uint8_t first[] = {'<', 'A', 0}, second[] = {'<', 'B', 0};
    String html;
    appendDumpRow(html, first, second, 3);
    assert(html.find("&lt;") != String::npos);
    assert(html.find("<mark>41</mark>") != String::npos);
    assert(html.find("<mark>A</mark>") != String::npos);
    assert(html.find("|&lt;<mark>A</mark>.|") != String::npos);

    LittleFS.files["/ram-a.bin"] = std::string(130, 'A');
    LittleFS.files["/ram-b.bin"] = std::string(130, 'A');
    LittleFS.files["/ram-b.bin"][128] = '<';
    server.args["first"] = "ram-a.bin";
    server.args["second"] = "ram-b.bin";
    handleCompare();
    assert(server.status == 200);
    assert(server.body.find("Abweichende Bytes: 1") != String::npos);
    assert(server.body.find("offset=128") != String::npos);
    server.args["offset"] = "128";
    handleCompareView();
    assert(server.status == 200);
    assert(server.body.find("Bank 0, Adresse 0xC080") != String::npos);
    assert(server.body.find("<mark>&lt;</mark>") != String::npos);
    assert(server.body.find("Vorherige") != String::npos);
    assert(server.body.find("Naechste") == String::npos);
    server.args["offset"] = "130";
    handleCompareView();
    assert(server.status == 400);
    server.args["offset"] = "-1";
    handleCompareView();
    assert(server.status == 400);
    server.args["offset"] = "0";
    server.args["second"] = "rom-v-a.bin";
    handleCompareView();
    assert(server.status == 400);

    LittleFS.files["/ram-a.bin"] = std::string(300, 'A');
    LittleFS.files["/ram-b.bin"] = std::string(300, 'A');
    for (int position : {0, 127, 128, 255, 256, 299})
        LittleFS.files["/ram-b.bin"][position] = 'B';
    server.args["first"] = "ram-a.bin";
    server.args["second"] = "ram-b.bin";
    server.args["offset"] = "128";
    handleCompareView();
    assert(server.status == 200);
    assert(server.body.find("offset=0'>Erster Unterschied") != String::npos);
    assert(server.body.find("offset=127'>Vorheriger Unterschied") != String::npos);
    assert(server.body.find("offset=256'>Naechster Unterschied") != String::npos);
    assert(server.body.find("offset=299'>Letzter Unterschied") != String::npos);
    assert(server.body.find("Unterschiede auf dieser Seite: 2") != String::npos);
    assert(server.body.find("Offset 128): 41/42") != String::npos);
    assert(server.body.find("Offset 255): 41/42") != String::npos);
    server.args["offset"] = "0";
    handleCompareView();
    assert(server.body.find("Vorheriger Unterschied") == String::npos);
    server.args["offset"] = "256";
    handleCompareView();
    assert(server.body.find("Naechster Unterschied") == String::npos);
    LittleFS.files["/ram-b.bin"] = LittleFS.files["/ram-a.bin"];
    handleCompareView();
    assert(server.status == 200);
    assert(server.body.find("Erster Unterschied") == String::npos);
    assert(server.body.find("Unterschiede auf dieser Seite: 0") != String::npos);

    LittleFS.files.clear();
    server.args.clear();
    for (unsigned run = 0; run < 6; run++) {
        std::string bytes;
        for (unsigned pos = 0; pos < RETENTION_BYTES; pos++)
            bytes.push_back((char)retentionExpected(pos, run));
        String firstName = "ram-before-" + String(run) + ".bin";
        String secondName = "ram-after-" + String(run) + ".bin";
        server.args["first" + String(run)] = firstName;
        server.args["second" + String(run)] = secondName;
        LittleFS.files["/" + firstName] = bytes;
        LittleFS.files["/" + secondName] = bytes;
    }
    LittleFS.files["/ram-after-2.bin"][0] ^= 1;
    LittleFS.files["/ram-before-4.bin"][8192] ^= 1;
    handleRetentionAnalysis();
    assert(server.status == 200);
    assert(server.body.find("32766 / 32768") != String::npos);
    std::string report;
    for (const auto &item : LittleFS.files)
        if (item.first.find("/ret-") == 0) report = item.second;
    assert(report.find("C001-DFFF (8191 Bytes)") != std::string::npos);
    assert(report.find("Bank 1: 8191 / 8192") != std::string::npos);
    assert(report.find("Gesamt: 32766 / 32768") != std::string::npos);
    server.args["second0"] = server.args["first0"];
    handleRetentionAnalysis();
    assert(server.status == 400);
    server.args["second0"] = "ram-after-0.bin";
    LittleFS.renameFails = true;
    handleRetentionAnalysis();
    assert(server.status == 500 && !LittleFS.exists(RETENTION_TEMP));
    LittleFS.renameFails = false;
    LittleFS.files["/ram-after-0.bin"].resize(10);
    handleRetentionAnalysis();
    assert(server.status == 400);
    assert(validRetentionReportName("ret-123-0.txt"));
    assert(!validRetentionReportName("ret-../x.txt"));

    server.args["mode"] = "on";
    dumpCaptureActive = true;
    handleConsoleMode();
    assert(server.status == 409 && !serialConsoleActive);
    dumpCaptureActive = false;
    handleConsoleMode();
    assert(server.status == 303 && serialConsoleActive);
    server.args["text"] = "hello";
    server.args["mode"] = "raw";
    handleConsoleSend();
    assert(server.status == 303 && Serial.sent == "hello\n");
    server.args["text"] = "invalid\ntext";
    handleConsoleSend();
    assert(server.status == 400 && Serial.sent == "hello\n");
    server.args["text"] = "Hi";
    server.args["mode"] = "ack";
    handleConsoleSend();
    assert(server.status == 409 && Serial.sent == "hello\n");
    dumpSerialBaud = 9600;
    Serial.sent.clear();
    Serial.autoResponse = 6;
    handleConsoleSend();
    assert(server.status == 303 && Serial.sent == "UHi\n");
    Serial.sent.clear();
    Serial.skipResponses = 2;
    handleConsoleSend();
    assert(server.status == 303 && Serial.sent == "UUUHi\n");
    Serial.sent.clear();
    Serial.nakAfterWrites = 1;
    handleConsoleSend();
    assert(server.status == 409 && Serial.sent == "UH");
    Serial.nakAfterWrites = -1;
    Serial.autoResponse = 21;
    Serial.sent.clear();
    handleConsoleSend();
    assert(server.status == 504 && Serial.sent == std::string(10, 'U'));
    Serial.autoResponse = 0;
    Serial.sent.clear();
    handleConsoleSend();
    assert(server.status == 504 && Serial.sent == std::string(10, 'U'));
    for (int i = 0; i < 1025; i++) appendConsoleByte(i == 0 ? 'Z' : 'A');
    assert(serialConsoleLength == 1024);
    assert(serialConsoleBuffer[serialConsoleStart] == 'A');
    appendConsoleByte('<');
    handleConsole();
    assert(server.status == 200 && server.body.find("&lt;") != String::npos);
    Serial.incoming = "ready";
    Serial.readPos = 0;
    server.args["mode"] = "off";
    handleConsoleMode();
    assert(server.status == 303 && !serialConsoleActive && Serial.available() == 0);
    handleConsoleSend();
    assert(server.status == 409);
}
"""
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp) / "test.cpp"
            executable = Path(temp) / "test"
            source.write_text(harness)
            subprocess.run(
                ["g++", "-std=c++11", "-Wall", "-Wextra", "-Werror",
                 str(source), "-o", str(executable)],
                check=True,
            )
            subprocess.run([str(executable)], check=True)

    def test_wifi_setup_initializes_the_default_uart(self):
        setup = section("void setup() {", "void loop() {")
        self.assertIn("#define DEFAULT_DUMP_BAUD 9600", SKETCH)
        self.assertIn("uint32_t dumpSerialBaud = DEFAULT_DUMP_BAUD;", SKETCH)
        self.assertIn("Serial.begin(dumpSerialBaud);", setup)
        self.assertIn("loadDumpSerialBaud();", setup)


if __name__ == "__main__":
    unittest.main()
