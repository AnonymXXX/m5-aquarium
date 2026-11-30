// Neon colour pairs: a bright line colour plus a dim "glow" colour for the halo line.
#pragma once
#include <stdint.h>

struct Neon { uint16_t c, g; };

// Same packing as M5GFX color565().
constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
constexpr Neon neon(uint8_t r, uint8_t g, uint8_t b) {
  return {rgb565(r, g, b), rgb565((uint8_t)(r * 0.3f), (uint8_t)(g * 0.3f), (uint8_t)(b * 0.3f))};
}

namespace pal {
constexpr Neon Blue = neon(40, 120, 255);
constexpr Neon Cyan = neon(0, 230, 255);
constexpr Neon Sand = neon(255, 140, 30);
constexpr Neon Green = neon(40, 255, 90);
constexpr Neon Pink = neon(255, 60, 170);
constexpr Neon Orange = neon(255, 120, 20);
constexpr Neon Yellow = neon(255, 230, 0);
constexpr Neon Red = neon(255, 40, 40);
constexpr Neon Purple = neon(190, 80, 255);
constexpr Neon White = neon(255, 255, 255);
constexpr Neon Bubble = neon(140, 200, 255);
constexpr Neon Teal = neon(0, 255, 190);
constexpr Neon Lime = neon(180, 255, 40);
constexpr Neon Sky = neon(80, 180, 255);

constexpr uint16_t FOOD[5] = {Yellow.c, Orange.c, Green.c, Red.c, rgb565(255, 200, 120)};
}  // namespace pal

// Scale an RGB565 colour towards black (k in 0..1).
inline uint16_t dim565(uint16_t c, float k) {
  uint16_t r = ((c >> 11) & 31) * k, g = ((c >> 5) & 63) * k, b = (c & 31) * k;
  return (r << 11) | (g << 5) | b;
}
