#include "line_art.h"
#include "neon.h"

namespace art {

void contour(const Pen &p, const float (*pts)[2], int n, float vs, int out, uint16_t c, uint16_t g) {
  float o = out * p.pxV();
  for (int i = 0; i + 1 < n; i++) p.line(pts[i][0], pts[i][1] * vs + o, pts[i + 1][0], pts[i + 1][1] * vs + o, g);
  for (int i = 0; i + 1 < n; i++) p.line(pts[i][0], pts[i][1] * vs, pts[i + 1][0], pts[i + 1][1] * vs, c);
}

void body(const Pen &p, const float (*prof)[2], int n, float top, float bot, uint16_t c, uint16_t g) {
  contour(p, prof, n, -top, -1, c, g);
  contour(p, prof, n, bot, 1, c, g);
}

float profileAt(const float (*prof)[2], int n, float u) {
  for (int i = 0; i + 1 < n; i++) {
    float u0 = prof[i][0], u1 = prof[i + 1][0];
    if (u <= u0 && u >= u1) return prof[i][1] + (prof[i + 1][1] - prof[i][1]) * (u0 - u) / (u0 - u1);
  }
  return 0;
}

void eye(const Pen &p, float u, float v, int r) {
  int ex = p.X(u), ey = p.Y(v), dx = p.dir();
  if (r <= 1) { p.cv.fillCircle(ex, ey, 1, pal::White.c); return; }
  p.cv.fillCircle(ex, ey, r, pal::White.c);
  if (r == 2) p.cv.fillRect(dx > 0 ? ex : ex - 1, ey - 1, 2, 2, DARK);
  else p.cv.fillCircle(ex + dx, ey, r - 1, DARK);
  p.cv.drawPixel(ex, ey - 1, pal::White.c);  // catch-light, top-back corner of the pupil
}

void beady(M5Canvas &cv, int x, int y) {
  cv.fillCircle(x, y, 1, pal::White.c);
  cv.drawPixel(x, y, DARK);
}

void mouth(const Pen &p, float u, float v, float chomp, uint16_t c) {
  if (chomp <= 0.3f) return;
  int mx = p.X(u), my = p.Y(v), d = p.dir();
  p.cv.drawLine(mx, my, mx + d * 3, my - 2, c);
  p.cv.drawLine(mx, my, mx + d * 3, my + 2, c);
}

}  // namespace art
