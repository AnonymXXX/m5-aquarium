// Tank geometry, tuning constants and tiny math helpers shared by every module.
#pragma once
#include <Arduino.h>
#include <math.h>

// Measured on this CoreS3: the IMU x axis points opposite to screen-right.
constexpr float TILT_SIGN = -1.0f;

constexpr int W = 320, H = 240;
constexpr float SURFACE_Y = 46;  // resting water line
constexpr float FLOOR_Y = 212;   // resting sand line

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
