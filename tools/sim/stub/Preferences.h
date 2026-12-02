// Host stand-in for ESP32 Preferences: kept in memory for the run.
#pragma once
#include <map>
#include <string>
#include <vector>
#include <Arduino.h>

class Preferences {
 public:
  bool begin(const char *ns, bool) { ns_ = ns; return true; }
  size_t getBytes(const char *k, void *buf, size_t len) {
    auto it = store()[ns_ + "/" + k];
    if (it.size() != len) return it.size() < len ? it.size() : 0;
    memcpy(buf, it.data(), len);
    return len;
  }
  size_t putBytes(const char *k, const void *buf, size_t len) {
    auto &v = store()[ns_ + "/" + k];
    v.assign((const uint8_t *)buf, (const uint8_t *)buf + len);
    return len;
  }
  bool getBool(const char *, bool d) { return d; }
  size_t putBool(const char *, bool) { return 1; }

 private:
  static std::map<std::string, std::vector<uint8_t>> &store() {
    static std::map<std::string, std::vector<uint8_t>> s;
    return s;
  }
  std::string ns_;
};
