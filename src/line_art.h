// Small neon line-art toolkit shared by the fish and visitor drawings.
#pragma once
#include <M5Unified.h>
#include <math.h>

namespace art {

constexpr uint16_t DARK = 0;

inline int ri(float v) { return (int)floorf(v + 0.5f); }  // round half up, symmetric when mirrored

// Local drawing frame of one animal: u runs from tail (-) to snout (+), v runs down.
// One unit of u is |su| px, one unit of v is sv px; the sign of su is the heading, and
// shrinking |su| squashes the drawing while the animal turns around.
struct Pen {
  M5Canvas &cv;
  float x, y;  // origin on screen
  float su, sv;

  int X(float u) const { return ri(x + su * u); }
  int Y(float v) const { return ri(y + sv * v); }
  int dir() const { return su >= 0 ? 1 : -1; }
  float pxU() const { return 1.0f / fabsf(su); }  // one screen pixel, in u units
  float pxV() const { return 1.0f / sv; }         // one screen pixel, in v units

  void line(float u0, float v0, float u1, float v1, uint16_t c) const { cv.drawLine(X(u0), Y(v0), X(u1), Y(v1), c); }
  // Open polyline through n (u, v) points.
  void poly(const float (*p)[2], int n, uint16_t c) const {
    for (int i = 0; i + 1 < n; i++) line(p[i][0], p[i][1], p[i + 1][0], p[i + 1][1], c);
  }
  void pixel(float u, float v, uint16_t c) const { cv.drawPixel(X(u), Y(v), c); }
  void dot(float u, float v, int r, uint16_t c) const { cv.fillCircle(X(u), Y(v), r, c); }
};

// Polyline (u, v * vs) with a dim glow line one pixel further out (out = -1 above, +1 below).
void contour(const Pen &p, const float (*pts)[2], int n, float vs, int out, uint16_t c, uint16_t g);

// Mirror-symmetric body from a profile of (u, half height 0..1) samples, snout first.
// The upper half is scaled by `top`, the lower half (belly) by `bot`.
void body(const Pen &p, const float (*prof)[2], int n, float top, float bot, uint16_t c, uint16_t g);

// Half height of a profile at u, interpolated between samples.
float profileAt(const float (*prof)[2], int n, float u);

// Eye with a pupil looking forward and a catch-light. r = 1 is a plain dot for tiny fish.
void eye(const Pen &p, float u, float v, int r);
// Small beady eye: a bright ring around a dark pupil (sharks, turtles, crabs...).
void beady(M5Canvas &cv, int x, int y);
inline void beady(const Pen &p, float u, float v) { beady(p.cv, p.X(u), p.Y(v)); }

// Open mouth while biting (chomp > 0.3).
void mouth(const Pen &p, float u, float v, float chomp, uint16_t c);

}  // namespace art
