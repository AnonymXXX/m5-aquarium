#include "device_pose.h"
#include "config.h"

static constexpr float JOLT_G = 0.85f;  // |accel| this far from 1 g counts as a shake

void DevicePose::begin() {
  prefs_.begin("aquarium", false);
  baseRot_ = M5.Display.getRotation();
  flipped_ = prefs_.getBool("flip", false);
  if (flipped_) M5.Display.setRotation((baseRot_ + 2) % 4);
}

bool DevicePose::update(uint32_t now) {
  bool jolt = false;
  float ax, ay, az;
  if (M5.Imu.update() && M5.Imu.getAccel(&ax, &ay, &az)) {
    accX_ += (ax - accX_) * 0.25f;
    accY_ += (ay - accY_) * 0.25f;
    accZ_ += (az - accZ_) * 0.25f;
    float mag = sqrtf(ax * ax + ay * ay + az * az);
    if (fabsf(mag - 1.0f) > JOLT_G) { shakeAt_ = now; jolt = true; }
  }
  float gx = accX_ * TILT_SIGN * (flipped_ ? -1 : 1);
  tiltDeg_ = asinf(clampf(gx, -1, 1)) * RAD_TO_DEG;
  return jolt;
}

void DevicePose::toggleFlip() {
  flipped_ = !flipped_;
  M5.Display.setRotation(flipped_ ? (baseRot_ + 2) % 4 : baseRot_);
  prefs_.putBool("flip", flipped_);
}
