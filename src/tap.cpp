#include "tap.h"
#include <M5Unified.h>
#include "config.h"

namespace {
constexpr uint32_t FREQ = 400000;
constexpr uint8_t CHIP_ID = 0x00, FIFO_LENGTH_0 = 0x24, FIFO_DATA = 0x26, ACC_CONF = 0x40, FIFO_CONFIG_0 = 0x48,
                  FIFO_CONFIG_1 = 0x49, CMD = 0x7E;
constexpr float RES = 8.0f / 32768.0f;   // M5Unified sets the +-8 g range
constexpr float HZ = 400;
constexpr float BUMP_ON = 0.06f;         // g away from gravity: something touched the case
constexpr float TAP_MIN = 0.15f;         // a tap peaks at least this high (handling the case: < 0.1 g)
constexpr int TAP_MAX_MS = 150;          // and is over quickly
constexpr int SHAKE_MS = 250;            // a bump this long is shaking
constexpr float SHAKE_MIN = 0.4f;
constexpr uint32_t SHAKE_GAP_MS = 700;   // at most a handful every 0.7 s
constexpr uint32_t TAP_GAP_MS = 500;     // one knock, not its rebound
}  // namespace

void TapSensor::begin() {
  for (uint8_t a : {0x69, 0x68})
    if (M5.In_I2C.readRegister8(a, CHIP_ID, FREQ) == 0x24) { addr_ = a; ok_ = true; break; }
  if (!ok_) { Serial.printf("[tap] no BMI270\n"); return; }
  uint8_t was = M5.In_I2C.readRegister8(addr_, ACC_CONF, FREQ);
  M5.In_I2C.writeRegister8(addr_, ACC_CONF, 0xAA, FREQ);       // 400 Hz, normal filter, performance mode
  M5.In_I2C.writeRegister8(addr_, FIFO_CONFIG_0, 0x00, FREQ);  // keep the newest data when full
  M5.In_I2C.writeRegister8(addr_, FIFO_CONFIG_1, 0x40, FREQ);  // accel only, no headers
  M5.In_I2C.writeRegister8(addr_, CMD, 0xB0, FREQ);            // flush
  Serial.printf("[tap] bmi270 at 0x%02x, acc_conf 0x%02x -> 0xaa, fifo on\n", addr_, was);
}

void TapSensor::sample(float x, float y, float z, uint32_t now) {
  if (!primed_) { gx_ = x; gy_ = y; gz_ = z; primed_ = true; }
  float dx = x - gx_, dy = y - gy_, dz = z - gz_;
  float dev = sqrtf(dx * dx + dy * dy + dz * dz);
  if (!inBump_) {
    gx_ += dx * 0.01f; gy_ += dy * 0.01f; gz_ += dz * 0.01f;  // ~250 ms to follow a new pose
    if (dev > BUMP_ON) { inBump_ = true; bumpN_ = 0; quietN_ = 0; peak_ = 0; firstX_ = dx; shakeSent_ = false; }
  }
  if (!inBump_) return;
  bumpN_++;
  peak_ = fmaxf(peak_, dev);
  if (!shakeSent_ && bumpN_ >= SHAKE_MS * HZ / 1000 && peak_ >= SHAKE_MIN && now - lastShakeAt_ > SHAKE_GAP_MS) {
    shook_ = shakeSent_ = true; lastShakeAt_ = now;
    if (log_) Serial.printf("[tap] SHAKE peak=%.2fg\n", peak_);
  }
  quietN_ = dev < BUMP_ON * 0.5f ? quietN_ + 1 : 0;
  if (quietN_ < 8 && bumpN_ < (int)HZ) return;  // over once quiet for 20 ms (or 1 s, give up)
  inBump_ = false;
  int dur = (int)((bumpN_ - quietN_) * 1000 / HZ);
  bool tap = peak_ >= TAP_MIN && dur <= TAP_MAX_MS && now - lastTapAt_ > TAP_GAP_MS;
  if (tap) {
    tapped_ = true; lastTapAt_ = now;
    lastPeak_ = peak_; lastDur_ = dur;
    lastSide_ = firstX_ * TILT_SIGN > 0 ? 1 : -1;
  }
  if (log_) Serial.printf("[tap] bump peak=%.2fg dur=%dms x0=%+.2f %s\n", peak_, dur, firstX_, tap ? "TAP" : "-");
}

bool TapSensor::update(uint32_t now) {
  tapped_ = shook_ = false;
  if (!ok_) return false;
  uint8_t lb[2];
  if (!M5.In_I2C.readRegister(addr_, FIFO_LENGTH_0, lb, 2, FREQ)) return false;
  int len = lb[0] | ((lb[1] & 0x3F) << 8);
  if (len > 1200) { M5.In_I2C.writeRegister8(addr_, CMD, 0xB0, FREQ); return false; }  // stalled: start over
  len -= len % 6;
  uint8_t buf[96];
  while (len > 0) {
    int n = len < (int)sizeof(buf) ? len : (int)sizeof(buf);
    if (!M5.In_I2C.readRegister(addr_, FIFO_DATA, buf, n, FREQ)) break;
    for (int i = 0; i + 6 <= n; i += 6) {
      int16_t x = buf[i] | (buf[i + 1] << 8), y = buf[i + 2] | (buf[i + 3] << 8), z = buf[i + 4] | (buf[i + 5] << 8);
      if (x == (int16_t)0x8000) continue;  // empty frame
      samples_++;
      sample(x * RES, y * RES, z * RES, now);
    }
    len -= n;
  }
  return tapped_;
}
