#include "scenery.h"
#include "neon.h"

void stalkPoint(int i, int seg, float t, float &px, float &py) {
  float x = STALKS[i].x, y = floorAt(x), ang = 0;
  for (int j = 0; j < seg; j++) {
    ang += sinf(t * 1.4f + j * 0.5f + STALKS[i].ph) * 0.09f;
    x += sinf(ang) * 9; y -= cosf(ang) * 9;
  }
  px = x; py = y;
}

// ---------- ripples ----------
void Ripples::add(float x) {
  for (auto &r : rings_) if (r.life <= 0) { r = {x, 1, 1}; return; }
}

void Ripples::update(float k) {
  for (auto &r : rings_) if (r.life > 0) { r.r += 0.6f * k; r.life -= 0.05f * k; }
}

void Ripples::draw(M5Canvas &cv) const {
  for (auto &r : rings_)
    if (r.life > 0) cv.drawEllipse(r.x, SURFACE_Y, r.r, r.r * 0.25f + 1, r.life > 0.5f ? pal::Cyan.c : pal::Cyan.g);
}

// ---------- scenery ----------
void Scenery::init() {
  for (auto &b : bubbles_) b = {282 + frand(-3, 3), frand(SURFACE_Y, FLOOR_Y), frand(1.5f, 3), frand(0, 6)};
}

void Scenery::update(float k, float t) {
  for (auto &b : bubbles_) {
    b.y -= (0.5f + b.r * 0.12f) * k; b.ph += 0.1f * k;
    if (b.y < surfaceAt(b.x, t) + 2) { b.y = FLOOR_Y - 4; b.r = frand(1.5f, 3); }
  }
}

static void drawSeaweed(M5Canvas &cv, const Stalk &s, float t) {
  float x = s.x, y = floorAt(s.x), ang = 0;
  for (int i = 0; i < s.segs; i++) {
    ang += sinf(t * 1.4f + i * 0.5f + s.ph) * 0.09f;
    float nx = x + sinf(ang) * 9, ny = y - cosf(ang) * 9;
    cv.drawLine(x + 1, y, nx + 1, ny, pal::Green.g);
    cv.drawLine(x, y, nx, ny, pal::Green.c);
    x = nx; y = ny;
  }
}

static void drawCoral(M5Canvas &cv) {
  int cx = 72, cy = FLOOR_Y;
  cv.drawLine(cx, cy, cx, cy - 14, pal::Pink.c);
  cv.drawLine(cx, cy - 8, cx - 7, cy - 16, pal::Pink.c);
  cv.drawLine(cx, cy - 10, cx + 6, cy - 19, pal::Pink.c);
  cv.drawLine(cx - 7, cy - 16, cx - 9, cy - 22, pal::Pink.c);
  cv.drawLine(cx + 6, cy - 19, cx + 9, cy - 24, pal::Pink.c);
}

static void drawAnemone(M5Canvas &cv, float t) {
  cv.drawEllipse(ANEMONE_X, FLOOR_Y - 2, 9, 3, pal::Purple.c);
  for (int i = 0; i < 7; i++) {
    float x = ANEMONE_X - 9 + i * 3, y = FLOOR_Y - 4, ang = (i - 3) * 0.18f;
    for (int j = 0; j < 3; j++) {
      ang += sinf(t * 2 + i * 0.7f + j) * 0.12f;
      float nx = x + sinf(ang) * 5, ny = y - cosf(ang) * 5;
      cv.drawLine(x, y, nx, ny, pal::Pink.c);
      x = nx; y = ny;
    }
    cv.fillCircle(x, y, 1, pal::Purple.c);
  }
}

// Snail shell, starfish and clam on the sand.
static void drawShells(M5Canvas &cv) {
  cv.drawCircle(172, FLOOR_Y - 4, 4, pal::Orange.c); cv.drawCircle(173, FLOOR_Y - 5, 1, pal::Orange.c);
  for (int i = 0; i < 5; i++) {
    float a = i * 2 * PI / 5 - PI / 2;
    cv.drawLine(200, FLOOR_Y - 5, 200 + cosf(a) * 6, FLOOR_Y - 5 + sinf(a) * 6, pal::Orange.c);
  }
  cv.drawArc(255, FLOOR_Y, 11, 10, 180, 360, pal::Pink.c);
  cv.drawArc(255, FLOOR_Y, 12, 11, 180, 360, pal::Pink.g);
}

void Scenery::draw(M5Canvas &cv, float t) const {
  for (int x = 0; x < W; x += 8) {
    cv.drawLine(x, surfaceAt(x, t) - 1, x + 8, surfaceAt(x + 8, t) - 1, pal::Blue.g);
    cv.drawLine(x, surfaceAt(x, t), x + 8, surfaceAt(x + 8, t), pal::Blue.c);
  }
  for (int x = 0; x < W; x += 8) {
    cv.drawLine(x, floorAt(x) + 1, x + 8, floorAt(x + 8) + 1, pal::Sand.g);
    cv.drawLine(x, floorAt(x), x + 8, floorAt(x + 8), pal::Sand.c);
  }
  for (auto &s : STALKS) drawSeaweed(cv, s, t);
  drawCoral(cv);
  drawAnemone(cv, t);
  drawShells(cv);
  for (auto &b : bubbles_) cv.drawCircle(b.x + sinf(b.ph) * 2, b.y, b.r, pal::Bubble.c);
}
