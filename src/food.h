// Food particles: fall through the air, splash into the water, sink and dissolve.
#pragma once
#include <M5Unified.h>
#include "config.h"

class Ripples;

struct Food {
  float x, y, vx, vy;
  float life;        // seconds left once in the water
  bool on, inWater, rest;  // rest = lying on the sand
  uint16_t c;
};

class FoodPool {
 public:
  static constexpr int N = 160;

  // Drops one piece. When the pool is full, the in-water piece closest to
  // dissolving is recycled so freshly poured food is always visible.
  void spawn(float x, float y, float vx, float vy, float t);
  // tiltDeg nudges sinking food sideways, like the water sloshing.
  void update(const Tick &tk, float tiltDeg, Ripples &ripples);
  void draw(M5Canvas &cv) const;

  int count() const;
  bool anySinking() const;  // in the water and not yet on the sand

  Food items[N] = {};
};
