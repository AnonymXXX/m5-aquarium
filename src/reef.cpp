#include "reef.h"

// Two homes from day one, then one new home every one or two days for the first week.
const Home HOMES[HOME_N] = {
    {HK_ANEMONE, 100, 0},  // the clownfish's anemone
    {HK_WEED, 31, 0},      // left seaweed clump (stalks 0 and 1)
    {HK_CORAL, 72, 1},
    {HK_SAND, 186, 3},     // snail shell and starfish
    {HK_CAVE, 236, 5},     // rock arch
    {HK_WEED, 300, 7},     // right seaweed (stalk 2)
};

namespace {
constexpr uint32_t MAGIC = 0x52454631;  // "REF1"
constexpr float GROW_DAYS = 0.25f;      // a new home takes 6 h to grow to full size

struct ReefSave {
  uint32_t magic, born, last;
  int16_t tzMin;
  uint8_t real, pad;
  Kin kin[SPECIES_N];
};

uint32_t stayS() { return (uint32_t)frand(STAY_MIN_S, STAY_MAX_S); }
}  // namespace

void Reef::begin() {
  prefs_.begin("reef", false);
  ReefSave s;
  bool ok = prefs_.getBytes("save", &s, sizeof(s)) == sizeof(s) && s.magic == MAGIC;
  clock_.begin(ok ? s.last : 0, ok && s.real);
  if (ok) {
    born_ = s.born; tzMin_ = s.tzMin;
    memcpy(kin_, s.kin, sizeof(kin_));
  } else {
    reset();
  }
  saveNow();
  Serial.printf("[reef] %s age=%.2fd clock=%s rtc=%d residents=%d\n", ok ? "loaded" : "new", ageDays(),
                clock_.real() ? "real" : "stand-in", clock_.rtcValid(), residents());
}

// A new reef: the clownfish already lives in the anemone, everything else is still a visitor.
void Reef::reset() {
  born_ = now();
  for (auto &k : kin_) { k = {}; k.home = -1; }
  for (int i = 0; i < SPECIES_N; i++)
    if (SPECIES[i].home == HK_ANEMONE) { settle(i); break; }
  saveNow();
}

void Reef::saveNow() {
  ReefSave s = {};
  s.magic = MAGIC; s.born = born_; s.last = now(); s.tzMin = tzMin_; s.real = clock_.real();
  memcpy(s.kin, kin_, sizeof(kin_));
  prefs_.putBytes("save", &s, sizeof(s));
  dirty_ = false;
  savedAtMs_ = millis();
}

void Reef::update(uint32_t nowMs) {
  uint32_t since = nowMs - savedAtMs_;
  // Every 5 min regardless, so a clock without RTC resumes close to where it stopped.
  if ((dirty_ && since > 60000) || since > 300000) saveNow();
}

void Reef::setTime(uint32_t epoch, int tzMin) {
  int64_t shift = clock_.set(epoch);
  if (shift) shiftTimes(shift);
  tzMin_ = tzMin;
  saveNow();
  Serial.printf("[reef] time set epoch=%lu tz=%d shift=%lld rtc=%d\n", (unsigned long)epoch, tzMin, (long long)shift,
                clock_.rtcValid());
}

void Reef::shiftTimes(int64_t by) {
  born_ += by;
  for (auto &k : kin_) {
    if (k.until) k.until += by;
    if (k.since) k.since += by;
  }
}

float Reef::ageDays() const { return ((int64_t)now() - (int64_t)born_) / 86400.0f; }

float Reef::homeGrowth(int i) const {
  float age = ageDays(), u = HOMES[i].unlockDay;
  if (u <= 0) return 1;
  if (age < u) return 0;
  return 0.35f + 0.65f * clampf((age - u) / GROW_DAYS, 0, 1);
}

void Reef::homeSpot(int i, float ry, float &x, float &y) const {
  const Home &h = HOMES[i];
  switch (h.kind) {
    case HK_ANEMONE: x = h.x + frand(-26, 26); y = FLOOR_Y - 24 - frand(0, 26); break;
    case HK_WEED:  // in front of the stalks, on the open-water side
      x = h.x < W / 2 ? frand(h.x + 8, h.x + 45) : frand(h.x - 45, h.x - 8);
      y = FLOOR_Y - frand(30, 80);
      break;
    case HK_CORAL: x = h.x + frand(-18, 18); y = FLOOR_Y - 26 - frand(0, 20); break;
    case HK_SAND: x = h.x + frand(-30, 30); y = FLOOR_Y - ry - 4; break;
    case HK_CAVE: x = h.x + frand(-20, 20); y = FLOOR_Y - ry - frand(4, 16); break;
    default: x = h.x; y = FLOOR_Y - 40; break;
  }
}

int Reef::residents() const {
  int n = 0;
  for (auto &k : kin_) n += k.home >= 0;
  return n;
}

int Reef::freeHomeFor(int sp) const {
  for (int i = 0; i < HOME_N; i++) {
    if (HOMES[i].kind != SPECIES[sp].home || homeGrowth(i) < 1) continue;  // moves in once it has grown
    bool taken = false;
    for (auto &k : kin_) if (k.home == i) taken = true;
    if (!taken) return i;
  }
  return -1;
}

bool Reef::canSettle(int sp) const {
  const Kin &k = kin_[sp];
  return k.home < 0 && SPECIES[sp].home != HK_NONE && k.visits >= SETTLE_VISITS && k.bites >= SETTLE_BITES &&
         freeHomeFor(sp) >= 0;
}

int Reef::settle(int sp) {
  int h = freeHomeFor(sp);
  if (h < 0) return -1;
  Kin &k = kin_[sp];
  k.home = h; k.away = 0; k.since = now(); k.until = now() + stayS();
  if (!k.grow) k.grow = 1000;
  saveNow();
  Serial.printf("[reef] %s settled in home %d\n", SPECIES[sp].name, h);
  return h;
}

void Reef::setAgeDays(float d) {
  born_ = now() - (uint32_t)(d * 86400);
  saveNow();
}

void Reef::print() const {
  Serial.printf("[reef] age=%.2fd clock=%s rtc=%d tz=%d now=%lu\n", ageDays(), clock_.real() ? "real" : "stand-in",
                clock_.rtcValid(), tzMin_, (unsigned long)now());
  for (int i = 0; i < HOME_N; i++) Serial.printf("[reef] home %d growth=%.2f\n", i, homeGrowth(i));
  for (int i = 0; i < SPECIES_N; i++) {
    const Kin &k = kin_[i];
    Serial.printf("[reef] %-9s visits=%u bites=%u home=%d away=%d grow=%u in=%lds\n", SPECIES[i].name, k.visits,
                  k.bites, k.home, k.away, k.grow, k.until ? (long)((int64_t)k.until - now()) : 0L);
  }
}
