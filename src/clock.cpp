#include "clock.h"
#include <M5Unified.h>
#include <time.h>

// Days since 1970-01-01 for a civil date (proleptic Gregorian).
static int64_t daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  int era = (y >= 0 ? y : y - 399) / 400;
  int yoe = y - era * 400;
  int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t)era * 146097 + doe - 719468;
}

void Clock::begin(uint32_t savedEpoch, bool savedReal) {
  baseMs_ = millis();
  m5::rtc_datetime_t dt;
  if (M5.Rtc.isEnabled() && M5.Rtc.getDateTime(&dt) && dt.time.isValid() && dt.date.year >= 2025 &&
      dt.date.year < 2100 && (uint8_t)(dt.date.month - 1) < 12 && (uint8_t)(dt.date.date - 1) < 31) {
    int64_t e = daysFromCivil(dt.date.year, dt.date.month, dt.date.date) * 86400 + dt.time.hours * 3600 +
                dt.time.minutes * 60 + dt.time.seconds;
    // The RTC is only trusted once the phone has set it (savedReal); a factory value is not our time.
    if (savedReal && e >= (int64_t)savedEpoch) {
      base_ = (uint32_t)e; real_ = true; rtcValid_ = true;
      return;
    }
  }
  base_ = savedEpoch ? savedEpoch : 1;
  real_ = savedReal;
}

int64_t Clock::set(uint32_t epoch) {
  // A forward jump on a real clock is time that really passed. Going back means the clock ran
  // ahead (or was a stand-in): stored times move with it so nothing ends up in the future.
  int64_t diff = (int64_t)epoch - now();
  int64_t shift = real_ ? (diff < 0 ? diff : 0) : diff;
  base_ = epoch; baseMs_ = millis(); real_ = true;
  time_t t = epoch;
  struct tm tm;
  gmtime_r(&t, &tm);
  if (M5.Rtc.isEnabled()) rtcValid_ = M5.Rtc.setDateTime(&tm);
  return shift;
}
