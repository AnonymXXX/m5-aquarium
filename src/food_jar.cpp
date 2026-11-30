#include "food_jar.h"
#include "food.h"
#include "neon.h"

static constexpr float JAR_X = 160, JAR_Y = 22;  // pivot of the jar
static constexpr float POUR_DEG = 65;            // starts pouring past this angle

void FoodJar::update(const Tick &tk, float tiltDeg, bool phoneConnected, FoodPool &food) {
  if (phoneConnected) { pourAcc_ = 0; return; }
  const float k = tk.k;
  float target = clampf(tiltDeg * 1.8f, -140, 140);
  angle_ += (target - angle_) * clampf(0.25f * k, 0, 1);
  float absA = fabsf(angle_);
  if (absA > POUR_DEG && stock_ > 0) {
    float rate = clampf((absA - POUR_DEG) / 60.0f, 0, 1);
    pourAcc_ += rate * 0.3f * k;  // at most ~9 pieces/s
    float a = angle_ * DEG_TO_RAD;
    float dx = sinf(a), dy = -cosf(a);
    float mx = JAR_X + 22 * dx, my = JAR_Y + 22 * dy;
    while (pourAcc_ >= 1 && stock_ > 0) {
      pourAcc_ -= 1; stock_--;
      food.spawn(mx + frand(-2, 2), my + frand(-2, 2), dx * 1.2f + frand(-0.3f, 0.3f), dy * 0.8f, tk.t);
    }
  } else {
    pourAcc_ = 0;
  }
  if (absA < 30 && stock_ < CAPACITY && tk.now - lastRefill_ > 250) { stock_++; lastRefill_ = tk.now; }
}

void FoodJar::onShake(const Tick &tk, bool phoneConnected, FoodPool &food) {
  if (phoneConnected || tk.now - lastShake_ <= 700) return;
  lastShake_ = tk.now;
  // a handful from the jar mouth
  float a = angle_ * DEG_TO_RAD;
  float mx = JAR_X + 22 * sinf(a), my = JAR_Y - 22 * cosf(a);
  for (int i = 0; i < 8 && stock_ > 0; i++, stock_--)
    food.spawn(mx + frand(-30, 30), my, frand(-1.2f, 1.2f), frand(-0.5f, 0.5f), tk.t);
}

void FoodJar::onTap(float x, const Tick &tk, FoodPool &food) {
  for (int i = 0; i < 3 && stock_ > 0; i++, stock_--)
    food.spawn(x + frand(-6, 6), SURFACE_Y - 12 - frand(0, 6), frand(-0.3f, 0.3f), 0, tk.t);
}

void FoodJar::draw(M5Canvas &cv) const {
  float a = angle_ * DEG_TO_RAD, ca = cosf(a), sa = sinf(a);
  auto P = [&](float lx, float ly, float &ox, float &oy) { ox = JAR_X + lx * ca - ly * sa; oy = JAR_Y + lx * sa + ly * ca; };
  auto poly = [&](const float (*pts)[2], int n, uint16_t c) {
    for (int i = 0; i < n; i++) {
      float x0, y0, x1, y1;
      P(pts[i][0], pts[i][1], x0, y0);
      P(pts[(i + 1) % n][0], pts[(i + 1) % n][1], x1, y1);
      cv.drawLine(x0, y0, x1, y1, c);
    }
  };
  const float body[][2] = {{-13, -6}, {13, -6}, {13, 17}, {-13, 17}};
  const float neck[][2] = {{-7, -12}, {7, -12}, {7, -6}, {-7, -6}};
  const float lid[][2] = {{-9, -17}, {9, -17}, {9, -12}, {-9, -12}};
  poly(body, 4, pal::Cyan.c);
  poly(neck, 4, pal::Cyan.c);
  if (fabsf(angle_) < 50) poly(lid, 4, pal::Purple.c);  // lid comes off while pouring
  // food inside: 5 columns x 6 rows, one dot per 4 pieces
  int dots = (stock_ + 3) / 4;
  for (int i = 0; i < dots && i < 30; i++) {
    int col = i % 5, row = i / 5;
    float x, y;
    P(-9 + col * 4.5f, 14 - row * 3.5f, x, y);
    cv.fillCircle(x, y, 1, pal::FOOD[i % 5]);
  }
}
