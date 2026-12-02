// Host stand-in for the Arduino core: just what the simulated modules use.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
using std::max;
using std::min;

#ifndef PI
#define PI 3.14159265358979f
#endif
#define DEG_TO_RAD 0.017453292519943295f
#define RAD_TO_DEG 57.29577951308232f

namespace sim {
extern uint32_t nowMs;   // virtual millis(), advanced by the sim loop
uint32_t random32();     // seeded, see sim.cpp
}
inline uint32_t millis() { return sim::nowMs; }
inline uint32_t esp_random() { return sim::random32(); }

struct SerialStub {
  template <class... A> void printf(const char *fmt, A... a) { std::printf(fmt, a...); }
  void printf(const char *s) { std::fputs(s, stdout); }
  int available() { return 0; }
  int read() { return -1; }
};
extern SerialStub Serial;
