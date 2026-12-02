// Snapshot of every moving animal's body box, rebuilt each frame. Fish use it to
// pick open water and to keep out of each other's way.
#pragma once
#include "config.h"

struct Body {
  float x, y, rx, ry;  // centre and half extents (tail included)
  const void *who;     // owner, so an animal can skip itself
  bool feeding;        // animals racing for food are allowed to overlap
};

class Crowd {
 public:
  static constexpr int MAX = 15;  // 12 fish + 3 visitors

  void clear() { n_ = 0; }
  void add(const Body &b) { if (n_ < MAX) bodies_[n_++] = b; }

  // How much room there is around (x, y), normalised by body size. Bigger = emptier.
  float roomAt(float x, float y, const void *self) const;
  // Push-apart direction for a body of half size (rx, ry) at (x, y) overlapping others.
  bool repel(const void *self, float x, float y, float rx, float ry, float &sx, float &sy) const;
  // True when two animals that are not feeding clearly overlap on screen.
  bool anyOverlap() const;

 private:
  Body bodies_[MAX];
  int n_ = 0;
};
