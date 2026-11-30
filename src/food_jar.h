// The on-screen food jar, used when no phone is connected: tilt the device to pour,
// shake for a handful, tap the screen to drop a pinch where you touched.
#pragma once
#include <M5Unified.h>
#include "config.h"

class FoodPool;

class FoodJar {
 public:
  static constexpr int CAPACITY = 120;

  // Follows the tilt and pours past 65 degrees; refills slowly while upright.
  // Frozen while a phone is connected (the phone is the jar then).
  void update(const Tick &tk, float tiltDeg, bool phoneConnected, FoodPool &food);
  void onShake(const Tick &tk, bool phoneConnected, FoodPool &food);
  void onTap(float x, const Tick &tk, FoodPool &food);
  void draw(M5Canvas &cv) const;

  float angle() const { return angle_; }
  int stock() const { return stock_; }

 private:
  float angle_ = 0;     // jar rotation in degrees
  float pourAcc_ = 0;   // fractional pieces waiting to come out
  int stock_ = CAPACITY;
  uint32_t lastShake_ = 0, lastRefill_ = 0;
};
