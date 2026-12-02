#include "fish.h"
#include "crowd.h"
#include "fish_draw.h"
#include "food.h"
#include "reef.h"
#include "scenery.h"
#include "trace.h"

static_assert(FishTank::N + 3 <= Crowd::MAX, "crowd must hold every fish plus the 3 visitors");

const Species SPECIES[SPECIES_N] = {
    // name, draw, size, body, fin, slots, speed, habit, layer top, layer bottom, home
    {"blue", D_OVAL, 14, pal::Blue, pal::Cyan, 1, 1.0f, H_CRUISE, 0.2f, 0.7f, HK_CORAL},
    {"angelfish", D_ANGEL, 13, pal::Yellow, pal::Orange, 1, 0.9f, H_GRACEFUL, 0.15f, 0.6f, HK_WEED},
    {"green", D_DANIO, 9, pal::Green, pal::Yellow, 1, 1.1f, H_DART, 0.25f, 0.75f, HK_WEED},
    {"clownfish", D_CLOWN, 11, pal::Orange, pal::White, 1, 1.0f, H_HOST, 0.6f, 1.0f, HK_ANEMONE},
    {"puffer", D_PUFFER, 11, pal::Lime, pal::Yellow, 1, 0.7f, H_PUFFER, 0.4f, 0.85f, HK_CAVE},
    {"goldfish", D_GOLD, 11, pal::Red, pal::Orange, 1, 0.8f, H_FORAGE, 0.45f, 0.9f, HK_SAND},
    {"angler", D_ANGLER, 13, pal::Pink, pal::Yellow, 1, 0.7f, H_AMBUSH, 0.72f, 1.0f, HK_CAVE},
    {"tetras", D_SCHOOL, 5, pal::Cyan, pal::Red, 1, 1.3f, H_SCHOOL, 0.2f, 0.6f, HK_WEED},
    {"tang", D_TANG, 12, pal::Sky, pal::Yellow, 1, 1.0f, H_LAP, 0.1f, 0.5f, HK_CORAL},
    {"shark", D_SHARK, 20, pal::White, pal::Sky, 2, 1.1f, H_PATROL, 0.25f, 0.6f, HK_NONE},
    {"turtle", D_TURTLE, 17, pal::Teal, pal::Green, 2, 0.6f, H_BREATHE, 0.35f, 0.8f, HK_NONE},
    {"manta", D_MANTA, 18, pal::Purple, pal::Pink, 2, 0.7f, H_GLIDE, 0.1f, 0.45f, HK_NONE},
};

// ---------- body extents ----------
static float bodyRy(const Fish &f) {
  float s = f.s * f.grow;
  switch (speciesOf(f).draw) {
    case D_SHARK: return s * 0.3f;
    case D_ANGEL: return s * 0.9f;
    case D_PUFFER: return s * 0.75f * (1 + 0.45f * f.puff);
    case D_ANGLER: return s * 0.75f;
    case D_TURTLE: return s * 0.6f;
    case D_MANTA: return s * 0.8f;
    case D_SCHOOL: return 12;
    default: return s * 0.62f;
  }
}

// Half width including the tail, for overlap checks.
static float bodyRx(const Fish &f) {
  float s = f.s * f.grow;
  switch (speciesOf(f).draw) {
    case D_SCHOOL: return 22;
    case D_MANTA: return s * 1.2f;
    case D_PUFFER: return s * (0.9f + 0.35f * f.puff);
    case D_TURTLE: case D_SHARK: return s * 1.4f;
    default: return s * 1.3f;
  }
}

static float zoneY(const Species &c, float r) {
  float top = SURFACE_Y + 16, bot = FLOOR_Y - 10;
  return top + (bot - top) * (c.zTop + (c.zBot - c.zTop) * r);
}

// Picks the next destination for the fish's habit: sample a few points in its
// water layer and keep the one farthest from everybody else.
// Residents spend about half their time around their home.
void FishTank::pickTarget(Fish &f, uint32_t now, const Crowd &crowd) const {
  const Species &c = speciesOf(f);
  float ry = bodyRy(f);
  float bx = f.x, by = f.y, bs = -1;
  // Decided once, so all candidates are home spots: home is usually not the emptiest water.
  bool goHome = f.home >= 0 && c.hab != H_HOST && (f.glow > 0 || frand(0, 1) < 0.55f);
  // Darting fish already by their home keep hopping about instead of re-picking the same spot.
  if (goHome && c.hab == H_DART && f.glow <= 0 && fabsf(f.x - HOMES[f.home].x) < 60) goHome = false;
  for (int i = 0; i < 6; i++) {
    float x = frand(40, W - 40), y = zoneY(c, frand(0, 1));
    switch (c.hab) {
      case H_GRACEFUL:  // angelfish like to hang around the seaweed (residents: their own, below)
        if (f.home < 0 && frand(0, 1) < 0.6f) x = frand(0, 1) < 0.5f ? frand(50, 90) : frand(250, 285);
        break;
      case H_HOST:  // clownfish never leave the anemone
        x = ANEMONE_X + frand(-26, 26); y = FLOOR_Y - 24 - frand(0, 26);
        break;
      case H_FORAGE:  // goldfish often nose along the bottom
        if (frand(0, 1) < 0.4f) y = FLOOR_Y - ry - 4;
        break;
      case H_LAP: case H_PATROL: case H_GLIDE:  // head for the other end of the tank
        x = f.x < W / 2 ? frand(W - 80, W - 45) : frand(45, 80);
        break;
      case H_DART:  // short hops only, bouncing off the side walls (clamping parked it there)
        x = f.x + frand(-70, 70);
        if (x < 40) x = 80 - x;
        if (x > W - 40) x = 2 * (W - 40) - x;
        y = clampf(f.y + frand(-35, 35), zoneY(c, 0), zoneY(c, 1));
        break;
      default: break;
    }
    if (goHome) {
      reef_->homeSpot(f.home, ry, x, y);
      x = clampf(x, 40, W - 40);
      y = clampf(y, SURFACE_Y + 16, FLOOR_Y - ry - 2);
    }
    float sc = crowd.roomAt(x, y, &f);
    if (sc > bs) { bs = sc; bx = x; by = y; }
  }
  f.tx = bx; f.ty = by;
  float dur;
  switch (c.hab) {
    case H_SCHOOL: dur = frand(2000, 4000); break;
    case H_AMBUSH: dur = frand(10000, 20000); break;
    case H_HOST: dur = frand(1500, 3000); break;
    case H_LAP: case H_PATROL: case H_GLIDE: dur = 15000; break;
    default: dur = frand(3000, 8000);
  }
  f.retargetAt = now + (uint32_t)dur;
}

// ---------- trace ----------
static void ev(const Fish &f, const char *what, long detail = -1) {
  if (!trace::on) return;
  if (detail >= 0) Serial.printf("E %lu %u %s %s %ld\n", (unsigned long)millis(), f.uid, speciesOf(f).name, what, detail);
  else Serial.printf("E %lu %u %s %s\n", (unsigned long)millis(), f.uid, speciesOf(f).name, what);
}

void FishTank::trace(uint32_t now) const {
  for (auto &f : fish_) {
    if (!f.on) continue;
    Serial.printf("T %lu F %u %s %c %d %u %.0f %.0f %.2f %.2f %.0f %.0f %.2f %.1f %.1f %d %d %u %.2f\n", (unsigned long)now,
                  f.uid, speciesOf(f).name, f.home >= 0 ? 'R' : 'V', f.home, f.state, f.x, f.y, f.vx, f.vy, f.tx, f.ty,
                  f.face, f.sat, f.appetite, f.full, f.chasing, f.mode, f.puff);
  }
}

// ---------- roster ----------
int FishTank::slotsUsed() const {
  int n = 0;
  for (auto &f : fish_) if (f.on && f.state != 2) n += speciesOf(f).slots;
  return n;
}

int FishTank::alive() const {
  int n = 0;
  for (auto &f : fish_) n += f.on;
  return n;
}

int FishTank::fullCount() const {
  int n = 0;
  for (auto &f : fish_) if (f.on) n += f.full;
  return n;
}

int FishTank::residentsInView() const {
  int n = 0;
  for (auto &f : fish_) n += f.on && f.home >= 0 && f.state != 2;
  return n;
}

bool FishTank::inView(int sp) const {
  for (auto &f : fish_) if (f.on && f.sp == sp) return true;
  return false;
}

// Puts a fish of species sp in a free slot, inside the tank or at an edge (residents
// enter on their home's side). The caller sets home / leave time and picks a target.
Fish *FishTank::place(int sp, bool inside, uint32_t now, const Crowd &crowd) {
  Fish *slot = nullptr;
  for (auto &f : fish_) if (!f.on) { slot = &f; break; }
  if (!slot) return nullptr;
  Fish &f = *slot;
  memset(&f, 0, sizeof(f));
  f.on = true;
  f.sp = sp;
  f.uid = nextUid_++;
  f.home = -1;
  const Species &c = SPECIES[sp];
  f.s = c.s * frand(0.9f, 1.1f);
  f.grow = 1;
  f.y = zoneY(c, frand(0.2f, 0.8f));
  if (inside) {
    f.state = 1;
    f.x = frand(50, W - 50);
    f.vx = frand(-0.4f, 0.4f);
  } else {
    bool fromRight = esp_random() & 1;
    if (reef_->resident(sp)) fromRight = HOMES[reef_->kin(sp).home].x > W / 2;
    f.state = 0;
    f.x = fromRight ? W + 40 : -40;
    f.vx = fromRight ? -0.6f : 0.6f;
  }
  f.face = f.vx >= 0 ? 1 : -1;
  f.eventAt = now + (uint32_t)frand(15000, 40000);
  f.phase = frand(0, 6);
  f.appetite = c.draw == D_SCHOOL ? 16 : 12 + fminf(f.s, 16) * 0.4f + frand(0, 3);  // 14-22 bites
  f.sat = frand(0, f.appetite * 0.2f);
  return &f;
}

// Picks a species that is not a resident, not in the tank, does not share a body colour
// with anyone present and fits the slot budget. inside=true places it directly in the tank.
bool FishTank::spawnVisitor(bool inside, uint32_t now, const Crowd &crowd, int visitorsPresent) {
  int used = slotsUsed() + visitorsPresent;
  bool hasBig = false;
  for (auto &f : fish_) if (f.on && speciesOf(f).slots > 1) hasBig = true;
  int cand[SPECIES_N], n = 0;
  for (int i = 0; i < SPECIES_N; i++) {
    const Species &c = SPECIES[i];
    if (reef_->resident(i)) continue;
    if (goneAt_[i] && now - goneAt_[i] < 60000) continue;  // just left: no U-turn
    if (used + c.slots > targetSlots_) continue;
    if (c.slots > 1 && hasBig) continue;
    bool clash = false;
    for (auto &f : fish_)
      if (f.on && (f.sp == i || speciesOf(f).body.c == c.body.c)) clash = true;
    if (!clash) cand[n++] = i;
  }
  if (!n) return false;
  // Prefer water layers that are still empty: skip species whose layer already has 2+ fish.
  {
    int keep[SPECIES_N], m = 0;
    for (int ci = 0; ci < n; ci++) {
      const Species &c = SPECIES[cand[ci]];
      float mid = (c.zTop + c.zBot) / 2;
      int crowded = 0;
      for (auto &f : fish_)
        if (f.on && f.state != 2 && speciesOf(f).zTop <= mid && mid <= speciesOf(f).zBot) crowded++;
      if (crowded < 2) keep[m++] = cand[ci];
    }
    if (m) { memcpy(cand, keep, sizeof(int) * m); n = m; }
  }
  int sp = cand[esp_random() % n];
  Fish *f = place(sp, inside, now, crowd);
  if (!f) return false;
  f->leaveAt = now + (uint32_t)(inside ? frand(25000, 80000) : frand(45000, 100000));
  if (!inside) reef_->kin(sp).visits++;
  pickTarget(*f, now, crowd);
  ev(*f, inside ? "start" : "enter", reef_->kin(sp).visits);
  Serial.printf("[aquarium] %s %s (visit %u)\n", inside ? "start" : "enter", SPECIES[sp].name, reef_->kin(sp).visits);
  return true;
}

// A resident comes into view: at boot where it was, or back from exploring.
bool FishTank::spawnResident(int sp, bool inside, uint32_t now, const Crowd &crowd) {
  Fish *f = place(sp, inside, now, crowd);
  if (!f) return false;
  Kin &k = reef_->kin(sp);
  uint32_t ep = reef_->now();
  if (k.away || k.until <= ep) k.until = ep + (uint32_t)frand(STAY_MIN_S, STAY_MAX_S);
  k.away = 0;
  f->home = k.home;
  f->grow = clampf(k.grow / 1000.0f, 1, 1.25f);
  pickTarget(*f, now, crowd);
  ev(*f, inside ? "start" : "back", k.home);
  Serial.printf("[aquarium] %s %s (resident, home %d)\n", inside ? "start" : "back", SPECIES[sp].name, k.home);
  return true;
}

void FishTank::init(uint32_t now, const Crowd &crowd, int visitorsPresent, Reef &reef) {
  reef_ = &reef;
  targetSlots_ = 5;
  uint32_t ep = reef.now();
  // Residents that were in view when the tank went off are still here, up to the cap;
  // the others count as out exploring and come back over the next few minutes.
  for (int sp = 0; sp < SPECIES_N; sp++) {
    const Kin &k = static_cast<const Reef &>(reef).kin(sp);
    if (!reef.resident(sp) || k.away) continue;
    if (residentsInView() < RES_ON_MAX) { spawnResident(sp, true, now, crowd); continue; }
    Kin &w = reef.kin(sp);
    w.away = 1; w.until = ep + (uint32_t)frand(120, 600);
  }
  for (int i = 0; i < 3 && alive() < 3; i++) spawnVisitor(true, now, crowd, visitorsPresent);
  nextSpawnAt_ = now + 10000;
}

void FishTank::updateRoster(uint32_t now, bool foodSinking, int visitorsPresent, const Crowd &crowd) {
  const Reef &rf = *reef_;
  const uint32_t ep = rf.now();
  auto leave = [](Fish &f) { f.state = 2; f.exitX = f.x < W / 2 ? -60 : W + 60; ev(f, "leave"); };
  auto dueBack = [&](int sp) {
    const Kin &k = rf.kin(sp);
    return rf.resident(sp) && k.away && k.until <= ep && !inView(sp);
  };

  // Food going in calls the residents that are out exploring back home.
  if (foodSinking)
    for (int sp = 0; sp < SPECIES_N; sp++)
      if (rf.resident(sp) && rf.kin(sp).away && rf.kin(sp).until > ep + 15)
        reef_->kin(sp).until = ep + (uint32_t)frand(3, 15);

  if (foodSinking) lastFoodAt_ = now;
  bool mealtime = now - lastFoodAt_ < 60000;  // nobody goes exploring in the middle of a feed

  int active = 0;
  for (auto &f : fish_) {
    if (!f.on) continue;
    active++;
    if (f.state != 1 || f.chasing || foodSinking) continue;  // stay while food is falling
    if (f.home < 0) {
      if (now <= f.leaveAt) continue;
      if (rf.canSettle(f.sp)) {  // it doesn't leave this time: it moves in
        f.home = reef_->settle(f.sp);
        f.glow = 1;
        ev(f, "settle", f.home);
        if (residentsInView() > RES_ON_MAX) {  // make room: whoever is due out first goes in 1-3 min
          Fish *first = nullptr;
          for (auto &g : fish_)
            if (g.on && g.home >= 0 && g.state == 1 && &g != &f && (!first || rf.kin(g.sp).until < rf.kin(first->sp).until))
              first = &g;
          if (first) reef_->kin(first->sp).until = ep + (uint32_t)frand(60, 180);
        }
        pickTarget(f, now, crowd);
      } else {
        leave(f);
      }
    } else if (ep >= rf.kin(f.sp).until && (!mealtime || residentsInView() > RES_ON_MAX)) {
      bool waiting = false;
      for (int sp = 0; sp < SPECIES_N; sp++) waiting |= dueBack(sp);
      Kin &k = reef_->kin(f.sp);
      if ((waiting && residentsInView() >= RES_ON_MAX) || residentsInView() > RES_ON_MAX || frand(0, 1) < TRIP_CHANCE) {
        k.away = 1;
        k.until = ep + (uint32_t)frand(TRIP_MIN_S, TRIP_MAX_S);
        ev(f, "trip", (k.until - ep) / 60);
        leave(f);
        Serial.printf("[aquarium] %s goes exploring for %lu min\n", speciesOf(f).name, (unsigned long)((k.until - ep) / 60));
      } else {
        k.until = ep + (uint32_t)frand(STAY_MIN_S, STAY_MAX_S);
      }
    }
  }
  auto used = [&] { return slotsUsed() + visitorsPresent; };
  if ((foodSinking || active == 0) && used() < targetSlots_ && nextSpawnAt_ > now + 3000)
    nextSpawnAt_ = now + (uint32_t)frand(1500, 3000);
  if (now >= nextSpawnAt_) {
    targetSlots_ = 4 + (esp_random() % 2) + (frand(0, 1) < 0.25f ? 1 : 0);  // 4-6, visitors included
    bool came = false;
    if (residentsInView() < RES_ON_MAX)  // residents coming home go first
      for (int sp = 0; sp < SPECIES_N && !came; sp++)
        if (dueBack(sp) && used() + SPECIES[sp].slots <= targetSlots_) came = spawnResident(sp, false, now, crowd);
    if (!came && used() < targetSlots_) spawnVisitor(false, now, crowd, visitorsPresent);
    nextSpawnAt_ = now + (uint32_t)frand(8000, 16000);
  }
}

void FishTank::addBodies(Crowd &crowd) const {
  for (auto &f : fish_)
    if (f.on) crowd.add({f.x, f.y, bodyRx(f), bodyRy(f) * 1.1f + 2, &f, f.chasing});
}

void FishTank::draw(M5Canvas &cv, float t) const {
  for (auto &f : fish_) {
    if (!f.on) continue;
    drawFish(cv, f, t);
    if (f.glow > 0) {  // just moved in: a ring opens up around it
      const Neon &n = speciesOf(f).body;
      cv.drawCircle(f.x, f.y, f.s * f.grow * 1.4f + (1 - f.glow) * 26, f.glow > 0.4f ? n.c : n.g);
    }
  }
}

// ---------- behaviour ----------
void FishTank::update(const Tick &tk, FoodPool &food, const Crowd &crowd, Ripples &ripples, uint32_t shakeAt) {
  const float k = tk.k;
  const uint32_t now = tk.now;
  for (auto &f : fish_) {
    if (!f.on) continue;
    const Species &c = speciesOf(f);
    float s = f.s * f.grow;
    float reach = c.draw == D_SCHOOL ? 0 : s;
    float d = f.face >= 0 ? 1 : -1;
    float mx = f.x + d * reach, my = f.y;  // mouth

    // Puffer: inflates when the tank is shaken or a big animal comes close, then slowly deflates.
    if (c.hab == H_PUFFER) {
      bool threat = now - shakeAt < 2500;
      for (auto &g : fish_)
        if (g.on && &g != &f && speciesOf(g).slots > 1 && fabsf(g.x - f.x) < 60 && fabsf(g.y - f.y) < 40) threat = true;
      f.puff += ((threat ? 1.0f : 0.0f) - f.puff) * clampf((threat ? 0.15f : 0.02f) * k, 0, 1);
    }
    float ry = bodyRy(f);

    // Full at the appetite limit; hungry again once digested down to 70%.
    if (!f.full && f.sat >= f.appetite) { f.full = true; ev(f, "full"); }
    if (f.full && f.sat <= f.appetite * 0.7f) { f.full = false; ev(f, "hungry"); }
    float hunger = clampf(1 - f.sat / f.appetite, 0, 1);

    // Hungry fish chase food: falling pieces first (sand counts double distance);
    // fish on their way out don't bother.
    Food *best = nullptr; float bestD = 1e9f;
    if (!f.full && f.state != 2 && f.x > 0 && f.x < W && f.puff < 0.5f) {
      for (auto &fd : food.items) {
        if (!fd.on || !fd.inWater) continue;
        float dd = (fd.x - mx) * (fd.x - mx) + (fd.y - my) * (fd.y - my);
        if (fd.rest) dd *= 4;
        if (dd < bestD) { bestD = dd; best = &fd; }
      }
      if (c.hab == H_AMBUSH && bestD > 110 * 110) best = nullptr;  // anglerfish only strike nearby food
    }
    if (!best) { f.chasing = false; f.reactAt = 0; }
    else if (!f.chasing) {
      if (!f.reactAt) f.reactAt = now + (uint32_t)(c.hab == H_AMBUSH ? frand(60, 150) : frand(80, 300));
      if (now >= f.reactAt) { f.chasing = true; ev(f, "chase"); } else best = nullptr;
    }

    float dx, dy, dist, sp, ax, ay, a;
    if (best) {
      // Aim the mouth at the food and lead it by its sink speed.
      float d0 = sqrtf((best->x - mx) * (best->x - mx) + (best->y - my) * (best->y - my));
      float lead = best->rest ? 0 : fminf(40, d0 / 1.8f);
      dx = best->x - mx; dy = best->y + best->vy * lead - my;
      dist = sqrtf(dx * dx + dy * dy) + 0.001f;
      sp = (1.4f + 0.6f * hunger) * c.speed * fminf(1.0f, dist / 8.0f + 0.5f);  // hungrier = faster
      if (c.hab == H_AMBUSH) sp *= 1.6f;  // the ambush strike is quick
      ax = dx / dist * sp; ay = dy / dist * sp;
      a = clampf(0.12f * k, 0, 1);
    } else if (f.state == 2) {
      dx = f.exitX - f.x; dy = 0;
      dist = fabsf(dx) + 0.001f;
      sp = 0.8f * c.speed;
      ax = dx / dist * sp; ay = sinf(f.phase * 0.2f) * 0.1f;
      a = clampf(0.04f * k, 0, 1);
    } else {
      float base = (f.full ? 0.32f : 0.55f) * c.speed, acc = 0.05f;
      bool arrived = fabsf(f.tx - f.x) + fabsf(f.ty - f.y) < 12;
      bool mayRetarget = true;
      switch (c.hab) {
        case H_GRACEFUL: base *= 0.7f; acc = 0.03f; break;
        case H_DART:
          // dash, pause, dash
          f.timer -= k * 0.033f;
          if (f.timer <= 0) {
            f.mode = !f.mode;
            f.timer = f.mode ? frand(0.5f, 0.9f) : frand(0.8f, 2.0f);
            if (f.mode) pickTarget(f, now, crowd);
          }
          base = f.mode ? 1.5f * c.speed : 0.06f;
          acc = f.mode ? 0.15f : 0.08f;
          mayRetarget = false;
          break;
        case H_HOST: base = 0.6f * c.speed; acc = 0.08f; break;
        case H_PUFFER: base *= 1 - 0.6f * f.puff; acc = 0.03f; break;
        case H_AMBUSH: base = 0.2f; acc = 0.03f; break;
        case H_SCHOOL: base = 1.0f * c.speed; acc = 0.08f; break;
        case H_LAP: base = 0.75f * c.speed; break;
        case H_PATROL: base = 0.85f * c.speed; acc = 0.025f; break;
        case H_GLIDE: base = 0.6f * c.speed; acc = 0.02f; break;
        case H_BREATHE:
          // Turtle: every so often swims up to breathe at the surface.
          base = 0.45f; acc = 0.03f;
          if (f.mode == 0 && now > f.eventAt) {
            f.mode = 1; f.tx = clampf(f.x + frand(-40, 40), 50, W - 50); f.ty = SURFACE_Y;
          }
          if (f.mode == 1) {
            mayRetarget = false;
            if (f.y <= SURFACE_Y + ry * 0.6f + 4) { f.mode = 2; f.timer = 2.5f; ripples.add(f.x + f.face * s * 1.2f); }
          } else if (f.mode == 2) {
            mayRetarget = false; base = 0.05f;
            f.timer -= k * 0.033f;
            if (f.timer <= 0) { f.mode = 0; f.eventAt = now + (uint32_t)frand(40000, 60000); pickTarget(f, now, crowd); }
          }
          break;
        default: break;
      }
      if (f.state == 0) base = fmaxf(base, 0.55f * c.speed);  // swim in properly, lurk once inside
      if (mayRetarget && (now > f.retargetAt || arrived)) pickTarget(f, now, crowd);
      dx = f.tx - f.x; dy = f.ty - f.y;
      dist = sqrtf(dx * dx + dy * dy) + 0.001f;
      bool steady = c.hab == H_PATROL || c.hab == H_LAP || c.hab == H_GLIDE;
      sp = base * (steady ? 1.0f : fminf(1.0f, dist / 20.0f + 0.3f));
      ax = dx / dist * sp; ay = dy / dist * sp * 0.7f;
      if (c.hab == H_PUFFER) ay += sinf(tk.t * 1.5f + f.phase * 0.1f) * 0.08f;  // gentle bob
      a = clampf(acc * k, 0, 1);
    }

    // Keep out of each other's way, except when racing for food.
    if (!best) {
      float sx, sy;
      if (crowd.repel(&f, f.x, f.y, bodyRx(f), bodyRy(f) * 1.1f + 2, sx, sy)) {
        ax += sx * 1.2f; ay += sy * 1.2f;
        a = fmaxf(a, clampf(0.1f * k, 0, 1));
        if (f.state == 1 && f.mode == 0 && crowd.roomAt(f.tx, f.ty, &f) < 1) pickTarget(f, now, crowd);
      }
    }

    f.vx += (ax - f.vx) * a; f.vy += (ay - f.vy) * a;
    // Sharks never stop swimming.
    if (c.hab == H_PATROL && !best) {
      float v = sqrtf(f.vx * f.vx + f.vy * f.vy);
      if (v < 0.55f) {
        if (v < 0.01f) { f.vx = f.face * 0.55f; f.vy = 0; }
        else { f.vx *= 0.55f / v; f.vy *= 0.55f / v; }
      }
    }
    f.x += f.vx * k; f.y += f.vy * k;

    float minY = SURFACE_Y + ry * 0.6f + 2, maxY = FLOOR_Y - ry - 2;
    f.y = clampf(f.y, minY, maxY);
    float margin = s + 6;
    if (f.state == 1) f.x = clampf(f.x, margin, W - margin);
    if (f.state == 0 && f.x > margin && f.x < W - margin) f.state = 1;
    if (f.state == 2 && (f.x < -50 || f.x > W + 50)) {
      Serial.printf("[aquarium] leave %s\n", c.name);
      ev(f, "gone");
      goneAt_[f.sp] = now;
      f.on = false;
      continue;
    }
    if (fabsf(f.vx) > 0.06f) f.face += ((f.vx > 0 ? 1 : -1) - f.face) * clampf((c.hab == H_GLIDE || c.hab == H_PATROL ? 0.05f : 0.12f) * k, 0, 1);
    f.phase += k * (0.18f + fabsf(f.vx) * 0.35f);
    f.chomp = fmaxf(0, f.chomp - 0.08f * k);
    f.glow = fmaxf(0, f.glow - 0.012f * k);
    f.sat = fmaxf(0, f.sat - k * 0.033f / 3.0f);  // digest one bite every 3 s

    d = f.face >= 0 ? 1 : -1;
    mx = f.x + d * reach; my = f.y;
    float er = c.draw == D_SCHOOL ? 12 : 4 + fminf(s, 16) * 0.3f;
    if (best && (best->x - mx) * (best->x - mx) + (best->y - my) * (best->y - my) < er * er) {
      best->on = false;
      f.chomp = 1; f.sat += 1; f.grow = fminf(1.25f, f.grow + 0.01f);
      ev(f, "eat", (long)f.sat);
      Kin &kn = reef_->kin(f.sp);
      if (f.home < 0) { if (kn.bites < 65535) kn.bites++; }  // the reef remembers who you fed
      else kn.grow = (uint16_t)(f.grow * 1000);
    }
  }
}
