#include "far.h"
#include "fish_draw.h"
#include "neon.h"
#include "trace.h"

namespace {
constexpr float SCALE = 0.55f;                     // far away = a bit over half size
constexpr float BAND_TOP = SURFACE_Y + 28, BAND_BOT = FLOOR_Y - 60;
constexpr uint16_t RIDGE = rgb565(14, 34, 60);     // distant rocks, dimmer than any glow line
constexpr uint16_t RIDGE_G = rgb565(6, 14, 26);

float ridgeAt(float x) { return FLOOR_Y - 24 - 9 * sinf(x * 0.021f + 0.6f) - 6 * sinf(x * 0.057f + 2.0f) - 3 * sinf(x * 0.13f); }
}  // namespace

void FarLayer::init(uint32_t now) { nextAt_ = now + (uint32_t)frand(20000, 60000); }

void FarLayer::start(uint32_t now) {
  int cand[SPECIES_N], n = 0;
  for (int i = 0; i < SPECIES_N; i++)
    if (SPECIES[i].hab == H_FAR && i != last_) cand[n++] = i;
  if (!n) return;
  int sp = cand[esp_random() % n];
  const Species &c = SPECIES[sp];
  memset(&a_, 0, sizeof(a_));
  a_.on = true;
  a_.sp = sp;
  a_.uid = 0;
  a_.s = c.s * SCALE * frand(0.9f, 1.1f);
  a_.grow = 1;
  a_.appetite = 1;
  bool fromRight = esp_random() & 1;
  a_.face = fromRight ? -1 : 1;
  a_.x = fromRight ? W + 30 : -30;
  baseY_ = BAND_TOP + (BAND_BOT - BAND_TOP) * (c.zTop + (c.zBot - c.zTop) * frand(0, 1));
  a_.y = baseY_;
  a_.phase = frand(0, 6);
  speed_ = 0.25f * c.speed * frand(0.85f, 1.15f);  // px per 30 fps frame: 40-80 s to cross
  last_ = sp;
  whale_ = whaleNext_ || frand(0, 1) < 0.07f;
  whaleNext_ = false;
  if (whale_) {  // a whale shark: the shark's shape, much bigger, slow, low and spotted
    for (int i = 0; i < SPECIES_N; i++) if (SPECIES[i].draw == D_SHARK) a_.sp = i;
    a_.s = SPECIES[a_.sp].s * 1.15f;
    speed_ = 0.16f;  // about 100 s to cross
    baseY_ = BAND_TOP + (BAND_BOT - BAND_TOP) * 0.55f;
    a_.y = baseY_;
  }
  Serial.printf("[aquarium] far %s passes\n", whale_ ? "whale shark" : c.name);
}

bool FarLayer::update(const Tick &tk) {
  if (!a_.on) {
    if (tk.now >= nextAt_) { start(tk.now); return a_.on && whale_; }
    return false;
  }
  a_.x += a_.face * speed_ * tk.k;
  a_.phase += tk.k * 0.12f;
  // Slow rise and fall: the manta glides in long waves, the others drift a little.
  float amp = speciesOf(a_).draw == D_MANTA ? 10 : 5;
  a_.y = clampf(baseY_ + amp * sinf(tk.t * 0.25f + a_.phase * 0.05f), BAND_TOP, BAND_BOT);
  if (a_.x < -40 || a_.x > W + 40) {
    a_.on = false;
    nextAt_ = tk.now + (uint32_t)frand(60000, 150000);
  }
  return false;
}

void FarLayer::draw(M5Canvas &cv, float t) const {
  for (int x = 0; x < W; x += 8) {
    cv.drawLine(x, ridgeAt(x) - 1, x + 8, ridgeAt(x + 8) - 1, RIDGE_G);
    cv.drawLine(x, ridgeAt(x), x + 8, ridgeAt(x + 8), RIDGE);
  }
  if (a_.on) {
    const Neon &n = speciesOf(a_).body;
    if (whale_) {
      drawFarAnimal(cv, a_, dim565(pal::Teal.c, 0.32f), dim565(pal::Teal.c, 0.12f), t);
      float d = a_.face >= 0 ? 1 : -1;
      for (int i = 0; i < 9; i++)  // its pale spots
        cv.drawPixel((int)(a_.x + d * a_.s * (0.6f - 0.17f * i)), (int)(a_.y + ((i % 3) - 1) * a_.s * 0.12f),
                     dim565(pal::White.c, 0.35f));
    } else {
      drawFarAnimal(cv, a_, dim565(n.c, 0.3f), dim565(n.c, 0.12f), t);
    }
  }
}

void FarLayer::trace(uint32_t now) const {
  if (a_.on) Serial.printf("T %lu X far-%s 2 %.0f %.0f\n", (unsigned long)now, whale_ ? "whale" : speciesOf(a_).name, a_.x, a_.y);
}
