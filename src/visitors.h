// Jellyfish, seahorse and crab. Like the fish they come and go, but one at a time:
// entries and exits are staggered by at least 8 s and at most two are in at once.
#pragma once
#include <M5Unified.h>
#include "config.h"

class FoodPool;
class Crowd;
class Reef;

enum VState : uint8_t { V_OFF, V_ENTER, V_IN, V_LEAVE };

// Comes-and-goes bookkeeping shared by all visitors.
struct Visit {
  const char *name;
  VState state;
  uint32_t at;   // when to leave (V_IN) or when it may come back (V_OFF)
  float dir;     // walking direction while entering / leaving
};

// Pulses upward, then slowly sinks and drifts.
struct Jelly { float x, y, vx, vy, pulse; uint32_t next; };

// Curls its tail around a seaweed stalk and only eats food that drifts to its snout.
struct Seahorse {
  float x, y, vx, vy, face, sat, appetite, chomp;
  int stalk;       // which seaweed stalk it holds / swims to
  uint8_t mode;    // 0 holding a stalk, 1 swimming
  uint32_t until;  // when to move on to another stalk
};

// Walks sideways, stops now and then, picks up food lying on the sand.
struct Crab { float x, dir, sat; uint32_t pauseUntil; bool moving; };

class Visitors {
 public:
  enum Kind : uint8_t { JELLY, HORSE, CRAB, KIND_N };

  void init(uint32_t now, const Reef &reef);
  // fishSlots / targetSlots: the shared tank slot budget (a visitor takes one slot).
  void update(const Tick &tk, FoodPool &food, int fishSlots, int targetSlots);
  void addBodies(Crowd &crowd) const;
  void draw(M5Canvas &cv, float t) const;
  void drawJelly(M5Canvas &cv, float t) const;  // again over the night dimming: it glows

  int present() const;  // entering or inside
  void trace(uint32_t now) const;  // one T X line per visitor in the tank (see trace.h)
  VState state(Kind k) const { return visit_[k].state; }

 private:
  void schedule(uint32_t now, int fishSlots, int targetSlots);
  void enterDone(Kind k, uint32_t now);
  void leaveDone(Kind k, uint32_t now);
  void updateJelly(const Tick &tk);
  void updateHorse(const Tick &tk, FoodPool &food);
  void updateCrab(const Tick &tk, FoodPool &food);
  bool rightWeed() const;  // stalk 2 only exists once the right seaweed home has grown

  const Reef *reef_ = nullptr;
  Visit visit_[KIND_N] = {};
  uint32_t lastMove_ = 0;  // last time anyone started entering or leaving
  Jelly jelly_ = {};
  Seahorse horse_ = {};
  Crab crab_ = {};
};
