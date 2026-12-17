#ifndef RAM_TEST_ARDUINO_MOCK_H
#define RAM_TEST_ARDUINO_MOCK_H
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <memory>
#include <string>
#include <vector>

#define F(x) x
#define HEX 16
class String {
 public:
  std::string v;
  String() = default;
  String(const char *s) : v(s ? s : "") {}
  String(const std::string &s) : v(s) {}
  String(int n) : v(std::to_string(n)) {}
  String(unsigned n) : v(std::to_string(n)) {}
  String(unsigned long n) : v(std::to_string(n)) {}
  String(int n, int base) {
    char b[20]; std::snprintf(b, sizeof(b), base == HEX ? "%x" : "%d", n); v = b;
  }
  unsigned length() const { return v.size(); }
  void reserve(unsigned n) { v.reserve(n); }
  char operator[](unsigned n) const { return v[n]; }
  String substring(unsigned start) const { return v.substr(start); }
  String substring(unsigned start, unsigned end) const { return v.substr(start, end - start); }
  bool startsWith(const char *s) const { return v.find(s) == 0; }
  bool endsWith(const char *s) const {
    std::string suffix(s);
    return v.size() >= suffix.size() && v.compare(v.size() - suffix.size(), suffix.size(), suffix) == 0;
  }
  int indexOf(char c) const {
    auto pos = v.find(c);
    return pos == std::string::npos ? -1 : int(pos);
  }
  const char *c_str() const { return v.c_str(); }
  String &operator+=(const String &s) { v += s.v; return *this; }
  String &operator+=(char c) { v += c; return *this; }
  bool operator==(const String &s) const { return v == s.v; }
  bool operator!=(const String &s) const { return v != s.v; }
};
inline String operator+(const String &a, const String &b) { return a.v + b.v; }

enum SeekMode { SeekSet };
struct MockStorage { std::map<std::string, std::vector<uint8_t>> files; };
extern MockStorage mockStorage;
extern bool mockDirLeadingSlash;
class File {
  std::string path;
  size_t position = 0;
  bool opened = false;
 public:
  File() = default;
  explicit File(const std::string &p) : path(p), opened(true) {}
  explicit operator bool() const { return opened; }
  void close() { opened = false; }
  void flush() {}
  size_t size() const { return mockStorage.files.at(path).size(); }
  size_t write(const uint8_t *data, size_t count) {
    auto &file = mockStorage.files[path];
    if (file.size() < position + count) file.resize(position + count);
    std::copy(data, data + count, file.begin() + position); position += count; return count;
  }
  size_t print(const String &s) { return write(reinterpret_cast<const uint8_t *>(s.c_str()), s.length()); }
  int read() {
    auto &file = mockStorage.files[path];
    return position < file.size() ? file[position++] : -1;
  }
  size_t read(uint8_t *dst, size_t count) {
    auto &file = mockStorage.files[path];
    size_t n = std::min(count, file.size() - position);
    std::copy(file.begin() + position, file.begin() + position + n, dst); position += n; return n;
  }
  bool seek(unsigned pos, SeekMode) { position = pos; return pos <= size(); }
  String readStringUntil(char delimiter) {
    std::string result; int c;
    while ((c = read()) >= 0 && c != delimiter) result += char(c);
    return result;
  }
};
class Dir {
  std::vector<std::string> paths;
  size_t index = 0;
 public:
  Dir() { for (const auto &f : mockStorage.files) paths.push_back(f.first); }
  bool next() { if (index >= paths.size()) return false; ++index; return true; }
  String fileName() const {
    const std::string &name = paths[index - 1];
    return mockDirLeadingSlash || name.empty() || name[0] != '/' ? name : name.substr(1);
  }
};
class LittleFSConfig {
 public:
  explicit LittleFSConfig(bool enabled) : autoFormat(enabled) {}
  bool autoFormat;
};
class MockFS {
 public:
  bool autoFormat = true;
  bool mounted = true;
  bool setConfig(const LittleFSConfig &config) { autoFormat = config.autoFormat; return true; }
  bool begin() { return mounted; }
  bool exists(const String &p) { return mockStorage.files.count(p.v); }
  bool remove(const String &p) { return mockStorage.files.erase(p.v) != 0; }
  bool rename(const String &from, const String &to) {
    auto it = mockStorage.files.find(from.v);
    if (it == mockStorage.files.end()) return false;
    mockStorage.files[to.v] = it->second; mockStorage.files.erase(it); return true;
  }
  File open(const String &p, const char *mode) {
    if (mode[0] == 'w') mockStorage.files[p.v].clear();
    else if (!exists(p)) return File();
    return File(p.v);
  }
  Dir openDir(const char *) { return Dir(); }
};
extern MockFS LittleFS;
struct MockSerial {
  std::deque<char> input;
  void begin(unsigned) {}
  void setRxBufferSize(unsigned) {}
  int available() { return input.size(); }
  int read() { char c = input.front(); input.pop_front(); return uint8_t(c); }
  void inject(const std::string &text) { for (char c : text) input.push_back(c); }
};
extern MockSerial Serial;
extern uint32_t mockMillis;
inline uint32_t millis() { return mockMillis; }
inline void yield() {}
struct MockIP { String toString() { return "192.168.4.1"; } };
enum { WIFI_AP_STA, WL_CONNECTED };
struct MockWiFi {
  std::string ssid, password;
  unsigned connections = 0;
  void persistent(bool) {}
  void mode(int) {}
  void softAP(const char *, const char *) {}
  int status() { return -1; }
  MockIP softAPIP() { return {}; }
  MockIP localIP() { return {}; }
  void begin(const char *s, const char *p) { ssid = s; password = p; ++connections; }
};
extern MockWiFi WiFi;
struct MockMDNS { void begin(const char *) {} void update() {} };
extern MockMDNS MDNS;
enum { HTTP_GET, HTTP_POST };
#define CONTENT_LENGTH_UNKNOWN -1
class ESP8266WebServer {
 public:
  std::map<std::string, String> arguments;
  int response = 0;
  String body;
  explicit ESP8266WebServer(int) {}
  String arg(const String &key) { return arguments[key.v]; }
  void send(int code, const char *, const String &text) { response = code; body = text; }
  void sendHeader(const char *, const String &) {}
  void setContentLength(int) {}
  void sendContent(const String &text) { body += text; }
  void streamFile(File &, const char *) {}
  void on(const char *, int, void (*)()) {}
  void begin() {}
  void handleClient() {}
};
#endif
