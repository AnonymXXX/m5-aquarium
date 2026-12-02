#include "proximity.h"
#include <M5Unified.h>

namespace {
constexpr uint8_t ADDR = 0x23;
constexpr uint32_t FREQ = 400000;
constexpr uint8_t PS_CONTR = 0x81, PS_LED = 0x82, PS_N_PULSES = 0x83, PS_MEAS_RATE = 0x84, PART_ID = 0x86,
                  PS_DATA_0 = 0x8D;
// Measured on the CoreS3 (12-02), a hand over the sensor: ~35 at 10 cm, ~100 at 5 cm, ~450 at
// 2 cm; nothing there: 0-8. The prism is 4 cm tall, so a hand over it reads about 100.
constexpr int NEAR_DELTA = 60;       // this much above the baseline counts as someone close (~7 cm)
constexpr int FAR_DELTA = 30;        // back below this (hysteresis)
constexpr uint32_t HOLD_MS = 1500;   // stays "near" this long after the reading drops
}  // namespace

void Proximity::begin() {
  uint8_t id = M5.In_I2C.readRegister8(ADDR, PART_ID, FREQ);
  ok_ = (id >> 4) == 0x9;  // LTR-553: part number 0x9, revision in the low nibble
  if (ok_) {
    M5.In_I2C.writeRegister8(ADDR, PS_LED, 0x7F, FREQ);        // 60 kHz, 100 % duty, 100 mA
    M5.In_I2C.writeRegister8(ADDR, PS_N_PULSES, 0x0F, FREQ);   // 15 pulses: as far as it reaches
    M5.In_I2C.writeRegister8(ADDR, PS_MEAS_RATE, 0x00, FREQ);  // every 50 ms
    M5.In_I2C.writeRegister8(ADDR, PS_CONTR, 0x03, FREQ);      // proximity active
  }
  Serial.printf("[prox] ltr553 id=0x%02x ok=%d\n", id, ok_);
}

bool Proximity::update(uint32_t now) {
  if (ok_ && now - lastRead_ >= 60) {
    lastRead_ = now;
    uint8_t b[2];
    if (M5.In_I2C.readRegister(ADDR, PS_DATA_0, b, 2, FREQ)) {
      raw_ = b[0] | ((b[1] & 0x07) << 8);
      if (base_ < 0) base_ = raw_;
      int delta = raw_ - (int)base_;
      above_ = delta > NEAR_DELTA ? above_ + 1 : 0;
      if (above_ >= 3) { near_ = true; lastNear_ = now; }
      else if (near_ && delta > FAR_DELTA) lastNear_ = now;
      else if (near_ && now - lastNear_ > HOLD_MS) near_ = false;
      // Follow the reading only while nobody is there; drop quickly, rise slowly.
      if (!near_ && delta < FAR_DELTA) base_ += delta * (delta < 0 ? 0.1f : 0.01f);
    }
  }
  return force_ >= 0 ? force_ == 1 : near_;
}
