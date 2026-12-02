// Your reef: the homes that grow on it over the days and the fish that settled in them.
//
// The tank is a window onto the sea. Visitors swim past; a species that has come by a few
// times and eaten your food settles into a free home that suits it and becomes a resident.
// Residents stay for a while, go out exploring, and come back (sooner when food goes in).
//
// Everything here survives a reboot (NVS namespace "reef"). Times are UTC epoch seconds.
// Day / night will follow the real clock; growth runs much faster than real fish.
#pragma once
#include <Preferences.h>
#include "clock.h"
#include "config.h"
#include "fish.h"

struct Home {
  HomeKind kind;
  float x;          // where it sits on the sand
  float unlockDay;  // reef age (days) when it starts to grow
};
constexpr int HOME_N = 6;
extern const Home HOMES[HOME_N];
// Seaweed homes hold the seahorse's stalks: left clump = stalks 0-1, right = stalk 2.
constexpr int HOME_WEED_RIGHT = 5;

// What the reef remembers about one species.
struct Kin {
  uint16_t visits;  // times it swam in as a visitor
  uint16_t bites;   // food it ate here as a visitor
  int8_t home;      // home index once settled, -1 while still a visitor
  uint8_t away;     // resident out exploring
  uint16_t grow;    // resident size factor x1000
  uint32_t until;   // resident: end of its stay (in view) or return time (away)
  uint32_t since;   // when it settled
};

class Reef {
 public:
  void begin();
  // Saves when something changed (at most once a minute) and keeps the stand-in clock moving.
  void update(uint32_t nowMs);
  void saveNow();

  uint32_t now() const { return clock_.now(); }
  bool clockReal() const { return clock_.real(); }
  int tzMin() const { return tzMin_; }  // the phone's UTC offset
  bool rtcValid() const { return clock_.rtcValid(); }
  void setTime(uint32_t epoch, int tzMin);  // from the phone
  void setSpeed(float x) { clock_.setSpeed(x); }  // testing: reef clock x times faster

  float ageDays() const;
  // 0 = not there yet, then grows from small to full over a few hours after unlocking.
  float homeGrowth(int i) const;
  bool homeOpen(int i) const { return homeGrowth(i) > 0; }
  // Where a resident hangs around its home (body half height ry).
  void homeSpot(int i, float ry, float &x, float &y) const;

  Kin &kin(int sp) { dirty_ = true; return kin_[sp]; }
  const Kin &kin(int sp) const { return kin_[sp]; }
  bool resident(int sp) const { return kin_[sp].home >= 0; }
  int residents() const;
  // A visitor of this species would settle now: been here enough, eaten enough, a home free.
  bool canSettle(int sp) const;
  // Moves the species into its free home; returns the home index.
  int settle(int sp);

  // Starts over: a new reef born now, only the clownfish lives here. Reboot afterwards.
  void reset();
  // Debug (serial "age <days>"): pretend the reef is this old.
  void setAgeDays(float d);
  void print() const;

 private:
  int freeHomeFor(int sp) const;
  void shiftTimes(int64_t by);

  Preferences prefs_;
  Clock clock_;
  Kin kin_[SPECIES_N] = {};
  uint32_t born_ = 0;
  int16_t tzMin_ = 0;
  bool dirty_ = false;
  uint32_t savedAtMs_ = 0;
};
