// Wall clock in UTC epoch seconds, for things that happen over days (homes growing,
// residents going out exploring). Reads the CoreS3 RTC; the phone sets it on connect.
//
// Without a valid RTC the clock resumes from the last saved time, so time only passes
// while the tank is powered. `real()` says whether the epoch is real wall-clock time;
// the first real time after a stand-in returns the jump so stored times can be shifted.
#pragma once
#include <Arduino.h>

class Clock {
 public:
  // savedEpoch / savedReal: what the reef stored last time.
  void begin(uint32_t savedEpoch, bool savedReal);
  uint32_t now() const { return base_ + (uint32_t)((millis() - baseMs_) * speed_ / 1000); }
  bool real() const { return real_; }
  bool rtcValid() const { return rtcValid_; }

  // Sets the time (phone sync) and writes it to the RTC. Returns how far stored times must
  // move: the whole jump if the old epoch was only a stand-in, a backward jump if the clock
  // ran ahead, otherwise 0 (time really passed).
  int64_t set(uint32_t epoch);
  // Testing only (serial "speed <x>"): run the reef clock x times faster. Not saved.
  void setSpeed(float x) { base_ = now(); baseMs_ = millis(); speed_ = x; }

 private:
  uint32_t base_ = 1, baseMs_ = 0;
  bool real_ = false, rtcValid_ = false;
  float speed_ = 1;
};
