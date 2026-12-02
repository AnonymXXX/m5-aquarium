// Host canvas that really draws, for tools/portraits: the few M5GFX primitives the fish
// drawings use, into an RGB565 buffer. Everything else is a no-op like the simulator's stub.
#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>

class M5Canvas {
 public:
  static constexpr int W = 96, H = 64;
  uint16_t px[W * H] = {};

  void drawPixel(int x, int y, uint16_t c) {
    if (x >= 0 && y >= 0 && x < W && y < H) px[y * W + x] = c;
  }
  void drawLine(int x0, int y0, int x1, int y1, uint16_t c) {  // Bresenham
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) {
      drawPixel(x0, y0, c);
      if (x0 == x1 && y0 == y1) break;
      int e2 = 2 * e;
      if (e2 >= dy) { e += dy; x0 += sx; }
      if (e2 <= dx) { e += dx; y0 += sy; }
    }
  }
  void fillRect(int x, int y, int w, int h, uint16_t c) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) drawPixel(x + i, y + j, c);
  }
  void drawEllipse(int x, int y, int rx, int ry, uint16_t c) { ellipse(x, y, rx, ry, c, false); }
  void fillEllipse(int x, int y, int rx, int ry, uint16_t c) { ellipse(x, y, rx, ry, c, true); }
  void drawCircle(int x, int y, int r, uint16_t c) { ellipse(x, y, r, r, c, false); }
  void fillCircle(int x, int y, int r, uint16_t c) { ellipse(x, y, r, r, c, true); }
  template <class... A> void drawArc(A...) {}
  template <class... A> void fillTriangle(A...) {}
  void *getBuffer() { return px; }

 private:
  // Midpoint-ish: a pixel belongs to the ellipse when it lies within half a pixel of the edge.
  void ellipse(int cx, int cy, int rx, int ry, uint16_t c, bool fill) {
    if (rx <= 0 || ry <= 0) { drawPixel(cx, cy, c); return; }
    for (int y = -ry; y <= ry; y++)
      for (int x = -rx; x <= rx; x++) {
        float in = (float)x * x / ((rx + 0.5f) * (rx + 0.5f)) + (float)y * y / ((ry + 0.5f) * (ry + 0.5f));
        float out = (float)x * x / ((rx - 0.5f) * (rx - 0.5f) + 0.01f) + (float)y * y / ((ry - 0.5f) * (ry - 0.5f) + 0.01f);
        if (in <= 1 && (fill || out >= 1)) drawPixel(cx + x, cy + y, c);
      }
  }
};
