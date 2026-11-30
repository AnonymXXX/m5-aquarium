// BLE link to the phone food jar (the web page in web/).
//
// Contract (do not change, the phone side depends on it):
//   device name    "Aquarium-S3"
//   service        a9a10001-7c3e-4f1a-9b8e-6d2f0c0a5e11
//   characteristic a9a10002-7c3e-4f1a-9b8e-6d2f0c0a5e11 (write / write without response)
//   payload        3 bytes [0x01, count, angle int8 (+ = poured to the right)]
//   landing x      160 + sin(angle) * 110
#pragma once
#include <Arduino.h>
#include "config.h"

class FoodPool;

class BleLink {
 public:
  void begin();
  // Drops the food the phone poured since the last frame.
  void update(const Tick &tk, FoodPool &food);

  bool connected() const { return connected_; }
  int messages() const { return msgs_; }
  int connects() const { return connects_; }
  int disconnects() const { return disconnects_; }

 private:
  friend class BleCallbacks;  // runs on the BLE task, see ble_link.cpp

  portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;
  volatile int pending_ = 0, angle_ = 0, msgs_ = 0;  // guarded by mux_
  volatile bool connected_ = false;
  volatile int connects_ = 0, disconnects_ = 0;
  float smoothAngle_ = 0;  // main loop only
};
