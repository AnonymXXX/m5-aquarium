// Periodic serial stats line, used to verify changes on the device:
// [aquarium] fps=... food=... full=... ext=... phone=... res=... age=... ovl=... heap=... rst=...
#pragma once
#include <Arduino.h>

// Values the stats line reports, gathered by main.cpp from the modules.
struct StatsSnapshot {
  float accX, accY, accZ, tiltDeg, jarAngle;
  int jarStock, food, fullFish, aliveFish;
  int jellyState, horseState, crabState;
  bool far;  // a big animal passing in the distance
  int psRaw, psBase;  // proximity reading and its baseline
  bool near;          // someone at the glass
  bool phone;
  int bleMsgs, bleConnects, bleDisconnects;
  int resInView, residents;
  float ageDays;
  bool clockReal;
};

class Stats {
 public:
  void begin();  // records the reset reason
  int resetReason() const { return resetReason_; }

  // Call once per frame; `overlap` = two non-feeding animals overlap this frame.
  void frame(bool overlap);
  // True every 2 s; then call print() with a fresh snapshot.
  bool due(uint32_t now) const { return now - lastLog_ >= 2000; }
  void print(uint32_t now, const StatsSnapshot &s);

 private:
  int resetReason_ = 0;
  uint32_t frames_ = 0, overlapFrames_ = 0, lastLog_ = 0;
};
