// Knocks on the tank: a light tap on the prism or the case, felt by the BMI270.
//
// A tap lasts only ~10-30 ms, shorter than a frame, so the accelerometer runs at 400 Hz into
// its FIFO (accel only, headerless) and every frame reads all samples since the last one.
// The deviation from a slowly following gravity vector is the bump: short = a tap (however hard),
// long = shaking. Measured on the CoreS3 (12-02): light taps 0.35-0.6 g over 40-120 ms (the case
// rocks a little), firm ones 1-1.6 g over 65-120 ms, shaking 400-1000 ms.
#pragma once
#include <Arduino.h>

class TapSensor {
 public:
  void begin();
  // Reads the FIFO. Returns true when a tap ended this frame.
  bool update(uint32_t now);
  // True on the frame a shake starts (a bump going on for 250 ms).
  bool shook() const { return shook_; }
  bool ok() const { return ok_; }
  float lastPeak() const { return lastPeak_; }   // g
  int lastDurMs() const { return lastDur_; }
  // Which way the case was pushed at the start of the last tap (+ = towards screen-right).
  int lastSide() const { return lastSide_; }
  void setLog(bool on) { log_ = on; }             // serial "taplog 1": print every bump
  uint32_t samples() const { return samples_; }   // accelerometer samples read so far

 private:
  void sample(float x, float y, float z, uint32_t now);

  uint8_t addr_ = 0x69;
  bool ok_ = false, log_ = false, tapped_ = false, shook_ = false, shakeSent_ = false;
  float gx_ = 0, gy_ = 0, gz_ = 1;   // gravity estimate
  bool inBump_ = false;
  int bumpN_ = 0, quietN_ = 0, lastSide_ = 0;
  float peak_ = 0, firstX_ = 0, lastPeak_ = 0;
  int lastDur_ = 0;
  uint32_t lastTapAt_ = 0, lastShakeAt_ = 0;
  bool primed_ = false;
  uint32_t samples_ = 0;
};
