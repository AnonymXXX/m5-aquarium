// Fish species table, the fish roster (who swims in and out) and fish behaviour.
#pragma once
#include <M5Unified.h>
#include "config.h"
#include "neon.h"

class FoodPool;
class Crowd;
class Ripples;
class Reef;

// How a species is drawn (see fish_draw.cpp).
enum Draw : uint8_t { D_OVAL, D_DANIO, D_ANGEL, D_PUFFER, D_CLOWN, D_SHARK, D_TURTLE, D_MANTA, D_GOLD, D_ANGLER, D_SCHOOL, D_TANG };
// Habits: cruise / graceful / dart-and-stop / host anemone / puffer / bottom forager /
// ambush / school / long laps / never-stop patrol / surface to breathe / glide.
enum Habit : uint8_t { H_CRUISE, H_GRACEFUL, H_DART, H_HOST, H_PUFFER, H_FORAGE, H_AMBUSH, H_SCHOOL, H_LAP, H_PATROL, H_BREATHE, H_GLIDE };
// The kind of home a species settles in (see reef.h). Big animals only ever pass by.
enum HomeKind : uint8_t { HK_NONE, HK_ANEMONE, HK_WEED, HK_CORAL, HK_SAND, HK_CAVE };

struct Species {
  const char *name;
  Draw draw;
  float s;            // base size in px
  Neon body, fin;
  uint8_t slots;      // tank slots it takes (big animals take 2)
  float speed;
  Habit hab;
  float zTop, zBot;   // preferred water layer, 0 = surface, 1 = floor
  HomeKind home;
};

constexpr int SPECIES_N = 12;
extern const Species SPECIES[SPECIES_N];

struct Fish {
  bool on;
  uint8_t sp;          // index into SPECIES
  uint8_t state;       // 0 swimming in, 1 in the tank, 2 swimming out
  uint32_t leaveAt;    // time to swim out
  float exitX;
  float x, y, vx, vy;
  float s;             // size in px (species size with a little jitter)
  float face;          // -1..1, sign = heading; |face| < 1 while turning
  float tx, ty;        // current cruise target
  float phase;         // swim animation phase (tail / fins)
  float chomp;         // 1 right after a bite, decays to 0
  float sat;           // bites in the stomach
  float grow;          // grows a little with every bite (up to 1.25)
  float appetite;      // bites per meal
  bool full;           // full: ignores food, swims slowly, round belly
  bool chasing;
  uint32_t reactAt;    // short delay before reacting to food
  uint32_t retargetAt;
  uint8_t mode;        // habit sub-state (dart/stop, going up to breathe, ...)
  float timer;
  float puff;          // puffer inflation 0..1
  uint32_t eventAt;
  uint16_t uid;        // individual number, for the behaviour trace
  int8_t home;         // resident: index into HOMES; -1 = visitor
  float glow;          // 1 when it just settled in, fades out (a ring around it)
};

inline const Species &speciesOf(const Fish &f) { return SPECIES[f.sp]; }

class FishTank {
 public:
  static constexpr int N = 6;

  // Residents that were in view come back in place, visitors make it three fish.
  void init(uint32_t now, const Crowd &crowd, int visitorsPresent, Reef &reef);
  // Visitors leave (or settle) when their time is up, residents go exploring and come back,
  // and new visitors swim in. Food in the water brings arrivals and away residents sooner.
  void updateRoster(uint32_t now, bool foodSinking, int visitorsPresent, const Crowd &crowd);
  void update(const Tick &tk, FoodPool &food, const Crowd &crowd, Ripples &ripples, uint32_t shakeAt);
  void addBodies(Crowd &crowd) const;
  void draw(M5Canvas &cv, float t) const;

  int slotsUsed() const;  // slots taken by fish that are not leaving
  int targetSlots() const { return targetSlots_; }
  int alive() const;
  int fullCount() const;
  int residentsInView() const;
  void trace(uint32_t now) const;  // one T F line per fish (see trace.h)

 private:
  bool spawnVisitor(bool inside, uint32_t now, const Crowd &crowd, int visitorsPresent);
  bool spawnResident(int sp, bool inside, uint32_t now, const Crowd &crowd);
  Fish *place(int sp, bool inside, uint32_t now, const Crowd &crowd);
  bool inView(int sp) const;
  void pickTarget(Fish &f, uint32_t now, const Crowd &crowd) const;

  Reef *reef_ = nullptr;
  Fish fish_[N] = {};
  uint32_t nextSpawnAt_ = 0;
  int targetSlots_ = 4;  // slot budget including visitors, re-rolled 4-6
  uint16_t nextUid_ = 1;
  uint32_t lastFoodAt_ = 0;  // last frame with food sinking
  uint32_t goneAt_[SPECIES_N] = {};  // when each species last swam out
};
