// How the device is being held: smoothed accelerometer, left/right tilt, shakes,
// and the 180-degree screen flip (remembered in flash) used when mounting the prism.
#pragma once
#include <M5Unified.h>
#include <Preferences.h>

class DevicePose {
 public:
  void begin();                    // restores the saved flip
  bool update(uint32_t now);       // true when a jolt (shake) was felt this frame
  void toggleFlip();

  float tiltDeg() const { return tiltDeg_; }   // + = tilted to the right
  uint32_t shakeAt() const { return shakeAt_; }  // last jolt, scares the puffer
  bool flipped() const { return flipped_; }
  uint8_t baseRotation() const { return baseRot_; }
  float accX() const { return accX_; }
  float accY() const { return accY_; }
  float accZ() const { return accZ_; }

 private:
  Preferences prefs_;
  uint8_t baseRot_ = 1;
  bool flipped_ = false;
  float accX_ = 0, accY_ = 0, accZ_ = 1;
  float tiltDeg_ = 0;
  uint32_t shakeAt_ = 0;
};
