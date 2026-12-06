#!/usr/bin/env python3
"""Exercise the sketch's dump naming and display helpers with a host filesystem stub."""

import subprocess
import tempfile
import unittest
from pathlib import Path

SKETCH = (Path(__file__).resolve().parents[1] / "esp_basic_store.ino").read_text()


def section(start, end):
    return SKETCH[SKETCH.index(start):SKETCH.index(end)]


class DumpHelpersTest(unittest.TestCase):
    def test_names_recovery_and_display(self):
        helpers = "\n".join((
            section("bool supportedSerialBaud(", "bool saveDumpSerialBaud("),
            section("const char *dumpPrefix(", "const char *dumpLabel("),
            section("String newDumpCapturePath(", "void abortDumpCapture("),
            section("String escapeHtml(", "int requestedSlot("),
            section("uint8_t dumpKindFromName(", "void appendDumpLink("),
            section("String dumpAddress(", "void handleCompare("),
            section("void handleCompare(", "void handleDeleteDump("),
        ))
        harness = r"""
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <map>
#include <string>
#include <algorithm>

class String : public std::string {
public:
    using std::string::string;
    String() = default;
    String(const std::string &s) : std::string(s) {}
    String(char c) : std::string(1, c) {}
    String(unsigned char n) : std::string(std::to_string(n)) {}
    String(unsigned long n) : std::string(std::to_string(n)) {}
    String(unsigned int n) : std::string(std::to_string(n)) {}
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
    bool seek(size_t at, int) {
        if (at > data->size()) return false;
        pos = at;
        return true;
    }
};

struct FakeFS {
    std::map<std::string, std::string> files;
    bool renameFails = false;
    bool exists(const String &path) { return files.count(path) != 0; }
    File open(const String &path, const char *) {
        File result;
        if (path.size() <= 32 && exists(path)) result.data = &files[path];
        return result;
    }
    bool rename(const String &from, const String &to) {
        if (renameFails || !exists(from) || exists(to)) return false;
        files[to] = files[from];
        files.erase(from);
        return true;
    }
} LittleFS;

enum { DUMP_NONE, DUMP_VISIBLE_ROM, DUMP_INTERNAL_ROM, DUMP_RAM };
#define F(s) s
#define COMPARE_PAGE_BYTES 128
#define SERIAL_BAUD_FILE "/dump-baud.txt"
const uint32_t SERIAL_BAUD_OPTIONS[] = {9600, 14400, 19200, 23040};
const size_t SERIAL_BAUD_OPTION_COUNT = sizeof(SERIAL_BAUD_OPTIONS) / sizeof(SERIAL_BAUD_OPTIONS[0]);
uint32_t dumpSerialBaud = 19200;
String transferStatus;
struct FakeSerial {
    uint32_t baud = 19200;
    void end() {}
    void begin(uint32_t value) { baud = value; }
} Serial;
struct FakeServer {
    std::map<std::string, String> args;
    int status = 0;
    String body;
    String arg(const char *key) { return args[key]; }
    void send(int code, const char *, const String &text) { status = code; body = text; }
    void sendHeader(const char *, const String &) {}
    void streamFile(File &file, const char *) { status = 200; body = *file.data; }
} server;
String htmlHeader(const String &) { return "<html>"; }
void yield() {}
unsigned long millis() { return 4294967295UL; }
time_t testTime(time_t *) { return 1765100000; }
#define time testTime
""" + helpers + r"""

int main() {
    assert(loadDumpSerialBaud() && dumpSerialBaud == 19200 && Serial.baud == 19200);
    LittleFS.files[SERIAL_BAUD_FILE] = "9600\n";
    assert(loadDumpSerialBaud() && dumpSerialBaud == 9600 && Serial.baud == 9600);
    LittleFS.files[SERIAL_BAUD_FILE] = "bad\n";
    dumpSerialBaud = 19200;
    Serial.begin(dumpSerialBaud);
    assert(!loadDumpSerialBaud() && dumpSerialBaud == 19200 && Serial.baud == 19200);
    assert(transferStatus.find("19200") != String::npos);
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
        self.assertIn("#define DEFAULT_DUMP_BAUD 19200", SKETCH)
        self.assertIn("uint32_t dumpSerialBaud = DEFAULT_DUMP_BAUD;", SKETCH)
        self.assertIn("Serial.begin(dumpSerialBaud);", setup)
        self.assertIn("loadDumpSerialBaud();", setup)


if __name__ == "__main__":
    unittest.main()
