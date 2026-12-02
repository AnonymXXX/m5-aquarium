// Taps on the case or the prism, felt by the BMI270.
//
// A tap lasts only ~10-30 ms, shorter than a frame, so the accelerometer runs at 400 Hz into
// its FIFO (accel only, headerless) and every frame reads all samples since the last one.
// The deviation from a slowly following gravity vector is the bump: short = a tap, long =
// handling or moving the case (ignored).
//
// Which edge was tapped comes from the jump between the sample before the bump and its first
// sample: the new push, even while the case is still rocking from the last tap. Measured on the
// CoreS3 lying flat (12-02, picture flipped, taps at a natural 0.6-0.9 s pace): far edge +y,
// near edge -y, left -x, right +x, 19 of 19 right; peaks 0.1-1 g over 12-90 ms. The deviation
// from gravity of the first sample got about a third wrong at that pace, later samples point
// all over the place.
#pragma once
#include <Arduino.h>

class TapSensor {
 public:
  enum Edge : uint8_t { FAR, NEAR, LEFT, RIGHT };  // as seen by the viewer

  void begin();
  // Reads the FIFO. Returns true when a tap ended this frame.
  bool update(uint32_t now);
  bool ok() const { return ok_; }
  // The edge the last tap hit. The 180-degree flip turns the picture round for a viewer on the
  // other side, so every direction swaps.
  Edge lastEdge(bool flipped) const;

  void setLog(bool on) { log_ = on; }             // serial "taplog 1": print every bump
  bool logging() const { return log_; }
  void debug() const;                             // serial "tapdbg": last sample and gravity
  uint32_t samples() const { return samples_; }   // accelerometer samples read so far

 private:
  void sample(float x, float y, float z, uint32_t now);

  uint8_t addr_ = 0x69;
  bool ok_ = false, log_ = false, tapped_ = false, primed_ = false;
  float gx_ = 0, gy_ = 0, gz_ = 1;   // gravity estimate
  bool inBump_ = false;
  int bumpN_ = 0, quietN_ = 0;
  float peak_ = 0;
  float fx_ = 0, fy_ = 0;            // sideways part of the bump's first sample
  float jx_ = 0, jy_ = 0;            // sideways jump from the sample before to the first one
  float px_ = 0, py_ = 0, pz_ = 0;   // previous sample
  float trail_[4][2] = {};           // the bump's first samples, for the log
  float tx_ = 0, ty_ = 0;            // the same for the last tap
  uint32_t lastTapAt_ = 0, samples_ = 0;
  float lx_ = 0, ly_ = 0, lz_ = 0;   // last sample
};
