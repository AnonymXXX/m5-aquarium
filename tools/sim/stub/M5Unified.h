// Host stand-in for M5Unified: a canvas that draws nothing and an RTC that isn't there.
#pragma once
#include <Arduino.h>
#include <ctime>

namespace m5 {
struct rtc_time_t { int8_t hours = -1, minutes = -1, seconds = -1; bool isValid() const { return false; } };
struct rtc_date_t { int16_t year = 2000; int8_t month = 1, date = -1, weekDay = -1; };
struct rtc_datetime_t { rtc_date_t date; rtc_time_t time; };
}  // namespace m5

#ifdef RASTER_CANVAS
#include "raster_canvas.h"  // tools/portraits: a canvas that really draws
#else
class M5Canvas {
 public:
  template <class... A> void drawLine(A...) {}
  template <class... A> void drawCircle(A...) {}
  template <class... A> void fillCircle(A...) {}
  template <class... A> void drawEllipse(A...) {}
  template <class... A> void fillEllipse(A...) {}
  template <class... A> void drawArc(A...) {}
  template <class... A> void drawPixel(A...) {}
  void *getBuffer() { static uint16_t buf[320 * 240]; return buf; }  // nothing is drawn: stays black
  template <class... A> void fillRect(A...) {}
  template <class... A> void fillTriangle(A...) {}
};
#endif

struct M5Stub {
  struct {
    bool isEnabled() const { return false; }
    bool getDateTime(m5::rtc_datetime_t *) const { return false; }
    bool setDateTime(const tm *) { return false; }
  } Rtc;
};
extern M5Stub M5;
