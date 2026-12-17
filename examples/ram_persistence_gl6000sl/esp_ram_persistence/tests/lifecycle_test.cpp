#include "mocks/arduino_mock.h"
#include <cassert>

MockStorage mockStorage;
bool mockDirLeadingSlash = false;
MockFS LittleFS;
MockSerial Serial;
MockWiFi WiFi;
MockMDNS MDNS;
uint32_t mockMillis = 0;
#include "../esp_ram_persistence.ino"

static void select(unsigned phase) {
  server.arguments = {{"id", "1"}, {"p", "1"}, {"s", "0"}, {"a", String(phase)}};
}
static void feed(const char *text) {
  Serial.inject(text);
  serialInput();
}
static void blockLine(char *line, unsigned block) {
  snprintf(line, 8, "B%02X%04X", (block / 64) & 3, block % 64 * 128);
  uint16_t crc = 0xffff;
  for (unsigned i = 0; i < BLOCK; ++i) {
    uint8_t value = uint8_t(block ^ i);
    snprintf(line + 7 + 2 * i, 3, "%02X", value);
    crc = crcStep(crc, value);
  }
  snprintf(line + 263, 10, "%04X%04X\n", crc, crc);
}
static void transfer(unsigned active) {
  char meta[9]; snprintf(meta, sizeof(meta), "GL6ACT%u\n", active);
  feed(meta); feed("GL6RAM1\n");
  char line[273];
  for (unsigned n = 0; n < BLOCKS; ++n) {
    blockLine(line, n);
    feed(line);
    assert(armed);
  }
  feed("END\n");
}
int main() {
  mockStorage.files["/unrelated.bin"] = {1, 2, 3};
  setup();
  assert(fsReady && !LittleFS.autoFormat);
  createExperiment();
  assert(server.response == 303 && LittleFS.exists(marker(1)));
  mockStorage.files["/rp-wifi-0001.txt"] = {'n', 'e', 't', '\n', 'p', 'w', '\n'};
  for (bool slash : {false, true}) {
    mockDirLeadingSlash = slash;
    server.arguments.clear();
    home();
    assert(server.body.v.find("Experiment 1</a>") != std::string::npos);
    unsigned connections = WiFi.connections;
    loadWifi();
    assert(WiFi.connections == connections + 1 && WiFi.ssid == "net" && WiFi.password == "pw");
  }
  select(1); arm();
  assert(!armed && server.response == 409); // A reference must exist first.

  select(0); arm();
  assert(armed && LittleFS.exists(TEMP));
  feed("GL6RAM1\n");
  assert(!armed && !LittleFS.exists(TEMP) && activeFor(1, 0, 0, 0) == -1);

  arm();
  feed("GL6ACT0\n"); feed("GL6RAM1\n");
  char line[273]; blockLine(line, 0); line[263] = line[263] == '0' ? '1' : '0';
  feed(line);
  assert(!armed && !LittleFS.exists(TEMP) && activeFor(1, 0, 0, 0) == -1);

  arm();
  feed("GL6ACT0\n"); feed("GL6RAM1\n");
  feed("END\n");
  assert(!armed && !LittleFS.exists(TEMP) && activeFor(1, 0, 0, 0) == -1);

  arm();
  feed("GL6ACT0\n");
  mockMillis += 30001; serialInput();
  assert(!armed && !LittleFS.exists(TEMP));

  arm();
  feed("GL6ACT0\n"); feed("GL6RAM1\n");
  for (unsigned n = 0; n < BLOCKS; ++n) { blockLine(line, n); feed(line); }
  feed("BAD\n");
  assert(!armed && !LittleFS.exists(TEMP) && activeFor(1, 0, 0, 0) == -1);

  arm();
  transfer(1);
  String ref = dumpPath(1, 0, 0, 0, 1);
  assert(!armed && activeFor(1, 0, 0, 0) == 1 && LittleFS.exists(ref));
  assert(mockStorage.files[ref.v].size() == BYTES);
  auto saved = mockStorage.files[ref.v];
  arm();
  assert(!armed && server.response == 409 && mockStorage.files[ref.v] == saved);

  select(1); arm();
  feed("GL6ACT3\n"); feed("GL6RAM1\n");
  blockLine(line, 0); feed(line);
  assert(armed && LittleFS.exists(TEMP));
  // Simulate volatile variables and open handles being reset by power loss.
  capture.close(); armed = receiving = false; lineLen = 0; target = ""; frame = FrameState();
  setup();
  assert(!LittleFS.exists(TEMP) && LittleFS.exists(ref));
  assert(LittleFS.exists(marker(1)) && mockStorage.files["/unrelated.bin"] == std::vector<uint8_t>({1, 2, 3}));
  select(1); arm();
  transfer(3);
  assert(activeFor(1, 0, 0, 1) == 3 && !armed);
  assert(mockStorage.files[ref.v] == saved);
  select(1); arm();
  assert(server.response == 409 && !armed);
  // Exercise the real report against nine perfect pairs, excluding active bank 0.
  mockStorage.files[marker(2).v] = {'x'};
  for (unsigned p = 0; p < 3; ++p) for (unsigned s = 0; s < 3; ++s) {
    std::vector<uint8_t> data(BYTES);
    for (unsigned b = 0; b < BANKS; ++b)
      for (unsigned off = 0; off < BANK_SIZE; ++off)
        data[b * BANK_SIZE + off] = expected(b, off, p);
    for (unsigned phase = 0; phase < 2; ++phase)
      mockStorage.files[dumpPath(2, p, s, phase, 0).v] = data;
  }
  server.arguments = {{"id", "2"}};
  report();
  assert(server.response == 200);
  assert(server.body.v.find("Längster Bereich insgesamt: Bank 1, C000-DFFF (8192 Bytes)") != std::string::npos);
  assert(server.body.v.find("Mindestens 32 zusammenhängende Kandidaten-Bytes: ja") != std::string::npos);
  for (unsigned p = 0; p < 3; ++p) for (unsigned s = 0; s < 3; ++s) {
    auto &data = mockStorage.files[dumpPath(2, p, s, 1, 0).v];
    for (unsigned b = 1; b < BANKS; ++b)
      for (unsigned off = b == 1 ? 31 : 0; off < BANK_SIZE; ++off)
        data[b * BANK_SIZE + off] ^= 0x80;
  }
  report();
  assert(server.body.v.find("Längster Bereich insgesamt: Bank 1, C000-C01E (31 Bytes)") != std::string::npos);
  assert(server.body.v.find("Mindestens 32 zusammenhängende Kandidaten-Bytes: nein") != std::string::npos);
  LittleFS.mounted = false;
  setup();
  assert(!fsReady && !LittleFS.autoFormat && LittleFS.exists(ref));
  assert(mockStorage.files[ref.v] == saved);
  puts("capture lifecycle tests passed");
}
