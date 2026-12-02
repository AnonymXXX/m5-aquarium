// The far layer, behind the reef: a dim ridge of distant rocks and, now and then, a big
// animal (shark, turtle, manta) passing by in the distance. They are too far away to
// notice the food and never come into the tank.
//
// Everything here is drawn in dim lines only, so the black stays black under the prism.
#pragma once
#include <M5Unified.h>
#include "config.h"
#include "fish.h"

class FarLayer {
 public:
  void init(uint32_t now);
  void update(const Tick &tk);
  void draw(M5Canvas &cv, float t) const;  // call before the scenery
  bool present() const { return a_.on; }
  void trace(uint32_t now) const;          // one T X line while an animal passes (see trace.h)

 private:
  void start(uint32_t now);

  Fish a_ = {};          // the passing animal: x, y, face, phase, s (already scaled down)
  float baseY_ = 0, speed_ = 0;
  int last_ = -1;        // species that passed last, so the next one is different
  uint32_t nextAt_ = 0;  // when the next one sets off
};
