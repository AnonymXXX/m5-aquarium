#include "food.h"
#include "neon.h"
#include "scenery.h"

void FoodPool::spawn(float x, float y, float vx, float vy, float t) {
  Food *slot = nullptr, *oldest = nullptr;
  for (auto &f : items) {
    if (!f.on) { slot = &f; break; }
    if (f.inWater && (!oldest || f.life < oldest->life)) oldest = &f;
  }
  if (!slot) slot = oldest;
  if (!slot) return;
  *slot = {clampf(x, 4, W - 4), y, vx, vy, frand(10, 16), true,  // dissolves 10-16 s after entering the water
           y >= surfaceAt(x, t), false,
           pal::FOOD[esp_random() % 5]};
}

void FoodPool::update(const Tick &tk, float tiltDeg, Ripples &ripples) {
  const float k = tk.k;
  float push = clampf(tiltDeg / 90.0f, -1, 1) * 0.01f;
  for (auto &f : items) {
    if (!f.on) continue;
    if (!f.inWater) {
      f.vy += 0.12f * k; f.vx *= powf(0.99f, k);
      f.x += f.vx * k; f.y += f.vy * k;
      if (f.y >= surfaceAt(f.x, tk.t)) { f.inWater = true; f.vy *= 0.25f; f.vx *= 0.4f; ripples.add(f.x); }
    } else if (!f.rest) {
      f.vy = fminf(f.vy + 0.015f * k, 0.55f);
      f.vx = f.vx * powf(0.95f, k) + (sinf(tk.t * 3 + f.x) * 0.01f + push) * k;
      f.x += f.vx * k; f.y += f.vy * k;
      float fl = floorAt(f.x) - 2;
      if (f.y >= fl) { f.y = fl; f.rest = true; f.vx = f.vy = 0; }
    }
    if (f.inWater) {
      f.life -= k * 0.033f;
      if (f.life <= 0) { f.on = false; continue; }
    }
    if (f.x < 4) { f.x = 4; f.vx = fabsf(f.vx); }
    if (f.x > W - 4) { f.x = W - 4; f.vx = -fabsf(f.vx); }
  }
}

void FoodPool::draw(M5Canvas &cv) const {
  for (auto &f : items) {
    if (!f.on) continue;
    if (f.inWater && f.life < 3) {
      // Last 3 s: fade and shrink. In the water it dissolves, on the sand it sinks in.
      float k = clampf(f.life / 3, 0, 1);
      cv.fillCircle(f.x, f.y + (f.rest ? (1 - k) * 1.5f : 0), k > 0.5f ? 2 : 1, dim565(f.c, 0.15f + 0.85f * k));
      continue;
    }
    cv.fillCircle(f.x, f.y, 2, f.c);
  }
}

int FoodPool::count() const {
  int n = 0;
  for (auto &f : items) n += f.on;
  return n;
}

bool FoodPool::anySinking() const {
  for (auto &f : items) if (f.on && f.inWater && !f.rest) return true;
  return false;
}
