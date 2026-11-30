#include "crowd.h"

float Crowd::roomAt(float x, float y, const void *self) const {
  float best = 9;
  for (int i = 0; i < n_; i++) {
    const Body &b = bodies_[i];
    if (b.who == self) continue;
    float nx = (x - b.x) / (b.rx + 20), ny = (y - b.y) / (b.ry + 14);
    best = fminf(best, nx * nx + ny * ny);
  }
  return best;
}

bool Crowd::repel(const void *self, float x, float y, float rx, float ry, float &sx, float &sy) const {
  sx = sy = 0;
  for (int i = 0; i < n_; i++) {
    const Body &b = bodies_[i];
    if (b.who == self) continue;
    float ex = rx + b.rx + 4, ey = ry + b.ry + 4;
    float dx = x - b.x, dy = y - b.y;
    float q = sqrtf((dx / ex) * (dx / ex) + (dy / ey) * (dy / ey));
    if (q >= 1) continue;
    if (q < 0.01f) { dx = frand(-1, 1) * ex * 0.01f; dy = 0; q = 0.01f; }
    float w = (1 - q) * 1.6f;
    sx += dx / (q * ex) * w;
    sy += dy / (q * ey) * w;
  }
  return sx != 0 || sy != 0;
}

bool Crowd::anyOverlap() const {
  for (int i = 0; i < n_; i++) {
    for (int j = i + 1; j < n_; j++) {
      const Body &a = bodies_[i], &b = bodies_[j];
      if (a.feeding || b.feeding) continue;
      if (a.x < 0 || a.x > W || b.x < 0 || b.x > W) continue;
      float nx = (a.x - b.x) / (a.rx + b.rx), ny = (a.y - b.y) / (a.ry + b.ry);
      if (nx * nx + ny * ny < 0.7f * 0.7f) return true;
    }
  }
  return false;
}
