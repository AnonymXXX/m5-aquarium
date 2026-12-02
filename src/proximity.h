// Someone in front of the tank, from the CoreS3's LTR-553 proximity sensor (I2C 0x23 on the
// internal bus, next to the camera). M5Unified has no driver for it, so this is a small one.
//
// The raw reading depends on the glass, the room and whatever sits on the screen (a prism),
// so "near" is measured against a baseline that slowly follows the reading while nobody is there.
#pragma once
#include <Arduino.h>

class Proximity {
 public:
  void begin();
  // Reads the sensor every 60 ms. Returns true while someone is close.
  bool update(uint32_t now);
  bool ok() const { return ok_; }
  bool near() const { return near_; }
  int raw() const { return raw_; }
  int baseline() const { return (int)base_; }
  // Testing (serial "near 1|0|auto"): force near / far, or -1 to go back to the sensor.
  void force(int v) { force_ = v; }

 private:
  bool ok_ = false, near_ = false;
  int force_ = -1;
  int raw_ = 0, above_ = 0;
  float base_ = -1;
  uint32_t lastRead_ = 0, lastNear_ = 0;
};
