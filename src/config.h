// Tank geometry, tuning constants and tiny math helpers shared by every module.
#pragma once
#include <Arduino.h>
#include <math.h>

// Measured on this CoreS3: the IMU x axis points opposite to screen-right.
constexpr float TILT_SIGN = -1.0f;

constexpr int W = 320, H = 240;
constexpr float SURFACE_Y = 46;  // resting water line
constexpr float FLOOR_Y = 212;   // resting sand line

// Residents (see reef.h). Real clock; the reef grows over days, not months.
constexpr int RES_ON_MAX = 3;          // residents in view at once; the rest are out exploring
constexpr int SETTLE_VISITS = 3;       // visits before a species may settle
constexpr int SETTLE_BITES = 5;        // food it must have eaten here as a visitor
constexpr uint32_t STAY_MIN_S = 600, STAY_MAX_S = 1500;  // a resident stays in view 10-25 min
constexpr float TRIP_CHANCE = 0.3f;    // then may go exploring (always, if another one waits to come in)
constexpr uint32_t TRIP_MIN_S = 900, TRIP_MAX_S = 3600;  // 15-60 min out

// One frame of simulation time, handed to every update().
struct Tick {
  float k;        // frame length relative to 30 fps (1.0 = 33.3 ms)
  float t;        // animation clock in seconds
  uint32_t now;   // millis() at the start of the frame
};

inline float frand(float a, float b) { return a + (b - a) * (esp_random() / 4294967295.0f); }
inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

// Wavy water line and sand line.
inline float surfaceAt(float x, float t) { return SURFACE_Y + 2.0f * sinf(x * 0.05f + t * 2.0f); }
inline float floorAt(float x) { return FLOOR_Y + 1.5f * sinf(x * 0.08f); }
