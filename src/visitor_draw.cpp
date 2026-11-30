#include "visitor_draw.h"
#include "line_art.h"
#include "neon.h"

// Jellyfish: domed bell with a scalloped rim, faint gonad rings inside, two frilly
// oral arms in the middle and four thin trailing tentacles.
void drawJelly(M5Canvas &cv, const Jelly &j, float t) {
  float y = j.y;
  float p = j.pulse;
  int r = 11 - p * 3;  // bell narrows while contracting
  int h = r + p * 2;
  int x = j.x;
  cv.drawEllipse(x, y, r + 1, h + 1, pal::Pink.g);
  // upper half of the bell only
  for (int i = -r; i < r; i += 2) {
    float u0 = (float)i / r, u1 = (float)(i + 2) / r;
    u1 = fminf(u1, 1);
    cv.drawLine(x + i, y - h * sqrtf(fmaxf(0, 1 - u0 * u0)), x + i + 2, y - h * sqrtf(fmaxf(0, 1 - u1 * u1)), pal::Pink.c);
  }
  // scalloped rim
  float sw = 2.0f * r / 4;
  for (int i = 0; i < 4; i++) {
    float x0 = x - r + i * sw;
    cv.drawLine(x0, y, x0 + sw / 2, y + 2, pal::Pink.c);
    cv.drawLine(x0 + sw / 2, y + 2, x0 + sw, y, pal::Pink.c);
  }
  cv.drawCircle(x - r * 0.38f, y - h * 0.42f, 2, pal::Purple.g);
  cv.drawCircle(x + r * 0.38f, y - h * 0.42f, 2, pal::Purple.g);
  // oral arms: short frilly ribbons under the bell
  for (int a = -1; a <= 1; a += 2) {
    float px = x + a * 2, py = y + 1;
    for (int k = 0; k < 4; k++) {
      float nx = x + a * 2 + sinf(t * 2 + k * 0.9f + a) * 1.5f, ny = py + 3.5f;
      cv.drawLine(px, py, nx, ny, pal::Pink.c);
      px = nx; py = ny;
    }
  }
  float seg = 4 + p * 1.5f;  // tentacles trail longer while shooting up
  for (int i = 0; i < 4; i++) {
    float bx = x - r * 0.85f + i * r * 0.57f;
    float px = bx, py = y + 1;
    for (int k = 0; k < 5; k++) {
      float nx = bx + sinf(t * 3 + k * 0.8f + i) * 2.2f;
      float ny = py + seg;
      cv.drawLine(px, py, nx, ny, pal::Purple.c);
      px = nx; py = ny;
    }
  }
}

// Seahorse: ridged body with belly rings and back spines, coiled tail with ring marks,
// tube snout, coronet, beady eye, fluttering dorsal and pectoral fins.
void drawSeahorse(M5Canvas &cv, const Seahorse &h, float t) {
  float d = h.face, x0 = h.x, y0 = h.y + sinf(t * 1.3f) * 2;
  auto L = [&](float ax, float ay, float bx, float by, uint16_t c) {
    cv.drawLine(x0 + d * ax, y0 + ay, x0 + d * bx, y0 + by, c);
  };
  auto poly = [&](const float (*p)[2], int n, uint16_t c, float ox) {
    for (int i = 0; i + 1 < n; i++) L(p[i][0] + ox, p[i][1], p[i + 1][0] + ox, p[i + 1][1], c);
  };
  const float front[][2] = {{2, -14}, {5, -9}, {6, -3}, {5, 3}, {2, 8}, {0, 11}};
  const float back[][2] = {{-3, -15}, {-3, -10}, {-2, -4}, {-3, 2}, {-4, 7}, {-2, 11}};
  float sw = sinf(t * 1.6f) * 1.5f;
  float tail[][2] = {{-1, 11}, {-1, 15}, {-3 + sw * 0.3f, 18}, {-6 + sw, 18},
                     {-7 + sw, 15}, {-5 + sw, 13}, {-3 + sw * 0.5f, 14}};
  poly(front, 6, pal::Orange.g, 1);
  poly(back, 6, pal::Orange.g, -1);
  poly(front, 6, pal::Orange.c, 0);
  poly(back, 6, pal::Orange.c, 0);
  poly(tail, 7, pal::Orange.c, 0);
  for (int i = 0; i < 4; i++) L(5, -7 + i * 4, 2, -7 + i * 4, pal::Orange.g);  // belly rings
  L(-1, 13, 1, 13, pal::Orange.g);                                            // tail rings
  L(-3 + sw * 0.3f, 16, -1 + sw * 0.2f, 17, pal::Orange.g);
  L(-3, -12, -5, -13, pal::Orange.c);  // back spines
  L(-4, 5, -6, 5, pal::Orange.c);
  L(-3, 9, -5, 10, pal::Orange.c);
  // head, long snout, coronet, eye
  cv.drawCircle(x0, y0 - 18, 4, pal::Orange.c);
  L(3, -19, 10, -18, pal::Orange.c);
  L(3, -16, 10, -17, pal::Orange.c);
  L(10, -18, 10, -17, pal::Orange.c);
  if (h.chomp > 0.3f) L(10, -17.5f, 12, -17.5f, pal::Yellow.c);
  L(-1, -22, -1, -25, pal::Yellow.c);
  L(1, -22, 2, -25, pal::Yellow.c);
  L(-1, -25, 2, -25, pal::Yellow.c);
  art::beady(cv, art::ri(x0 + d * 1), art::ri(y0 - 19));
  // fast-fluttering dorsal fin and a small pectoral behind the head
  float f = sinf(t * 9) * 1.5f, pf = sinf(t * 11) * 1.0f;
  L(-3, -6, -7, -7 + f, pal::Yellow.c);
  L(-3, -3, -8, -3 + f, pal::Yellow.c);
  L(-3, 0, -7, 1 + f, pal::Yellow.c);
  L(-7, -7 + f, -8, -3 + f, pal::Yellow.c);
  L(-8, -3 + f, -7, 1 + f, pal::Yellow.c);
  L(1, -13, -1, -10 + pf, pal::Yellow.g);
}

// Crab: jointed walking legs, spiked carapace, eyes on stalks, arms ending in
// pincers that snip while it stands still.
void drawCrab(M5Canvas &cv, const Crab &c, float t) {
  int x = art::ri(c.x), y = FLOOR_Y - 6;
  float lp = c.moving ? sinf(t * 10) * 1.5f : 0;
  for (int i = 0; i < 3; i++) {
    int ox = 4 + i * 2;
    float l = i % 2 ? lp : -lp;
    for (int s = -1; s <= 1; s += 2) {
      float ls = s < 0 ? l : -l;
      cv.drawLine(x + s * ox, y + 2, x + s * (ox + 3), art::ri(y - 1 + ls * 0.5f), pal::Red.c);
      cv.drawLine(x + s * (ox + 3), art::ri(y - 1 + ls * 0.5f), x + s * (ox + 5), art::ri(y + 6 + ls), pal::Red.c);
    }
  }
  cv.drawEllipse(x, y, 9, 6, pal::Red.g);
  cv.drawEllipse(x, y, 8, 5, pal::Red.c);
  cv.drawLine(x - 4, y - 1, x, y - 2, pal::Red.g);
  cv.drawLine(x, y - 2, x + 4, y - 1, pal::Red.g);
  float open = c.moving ? 0.5f : 1.2f + sinf(t * 6);
  for (int s = -1; s <= 1; s += 2) {
    cv.drawLine(x + s * 5, y - 4, x + s * 6, y - 6, pal::Red.c);  // carapace spikes
    cv.drawLine(x + s * 7, y - 2, x + s * 9, y - 3, pal::Red.c);
    cv.drawLine(x + s * 2, y - 5, x + s * 3, y - 9, pal::Red.c);  // eye stalk
    art::beady(cv, x + s * 3, y - 10);
    cv.drawLine(x + s * 7, y - 1, x + s * 10, y - 5, pal::Red.c);  // arm
    cv.drawCircle(x + s * 12, y - 5, 2, pal::Red.c);               // claw
    cv.drawLine(x + s * 13, y - 6, x + s * 16, art::ri(y - 7 - open), pal::Red.c);
    cv.drawLine(x + s * 13, y - 4, x + s * 16, art::ri(y - 5 + open), pal::Red.c);
  }
}
