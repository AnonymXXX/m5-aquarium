// Day and night in the tank, following the real local time (reef clock + the phone's time zone).
// Day 7-18 h, dusk 18-20 h, night 20-5 h, dawn 5-7 h. Without a real clock it stays day.
//
// At night the picture dims to a cool moonlit blue (one pass over the canvas), glowing plankton
// drift in the water, and the jellyfish and the food are drawn again on top at full brightness.
// The fish sleep (fish.h): they settle low near their homes and barely move.
#pragma once
#include <M5Unified.h>
#include "config.h"

class Reef;

// 0 = day .. 1 = deep night, for an hour of the day (0-24).
float nightAt(float hour);

class NightLayer {
 public:
  void init();
  // Works out the night level from the reef clock (or the forced hour) and moves the plankton.
  void update(const Tick &tk, const Reef &reef);
  float level() const { return level_; }
  float hour() const { return hour_; }
  // Full moon tonight (within about a day of it, from the date) and it is night: a path of
  // moonlight on the water.
  bool moonlit() const { return level_ > 0.5f && full_; }
  void forceMoon(int v) { moonForced_ = v; }  // serial "moon 1|0|auto": -1 = from the date
  // Testing (serial "hour <h>" / "hour auto"): pretend it is this hour; < 0 back to the clock.
  void forceHour(float h) { forced_ = h; }

  void darken(M5Canvas &cv) const;           // dims what is drawn so far
  void drawGlow(M5Canvas &cv, float t) const;  // plankton, after darken()

 private:
  struct Speck { float x, y, vx, vy, ph; };
  static constexpr int SPECK_N = 36;
  Speck specks_[SPECK_N] = {};
  float level_ = 0, hour_ = 12, forced_ = -1;
  bool full_ = false;
  int moonForced_ = -1;
};
