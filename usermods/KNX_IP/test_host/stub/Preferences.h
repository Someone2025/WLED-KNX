#pragma once
// Host stub for the ESP32 Preferences (NVS) API – in-memory only.
#include <cstring>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
class Preferences {
public:
  bool begin(const char*, bool = false) { return true; }
  void end() {}
  size_t getBytes(const char* k, void* buf, size_t len) {
    auto it = store().find(k); if (it == store().end()) return 0;
    size_t n = it->second.size() < len ? it->second.size() : len; memcpy(buf, it->second.data(), n); return n;
  }
  size_t putBytes(const char* k, const void* buf, size_t len) {
    store()[k] = std::vector<uint8_t>((const uint8_t*)buf, (const uint8_t*)buf + len); return len;
  }
  bool remove(const char* k) { return store().erase(k) > 0; }
private:
  static std::map<std::string, std::vector<uint8_t>>& store() { static std::map<std::string, std::vector<uint8_t>> m; return m; }
};
