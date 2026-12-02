// Fish species table, the fish roster (who swims in and out) and fish behaviour.
#pragma once
#include <M5Unified.h>
#include "config.h"
#include "neon.h"

class FoodPool;
class Crowd;
class Reef;

// How a species is drawn (see fish_draw.cpp).
enum Draw : uint8_t { D_OVAL, D_DANIO, D_ANGEL, D_PUFFER, D_CLOWN, D_SHARK, D_TURTLE, D_MANTA, D_GOLD, D_ANGLER, D_SCHOOL, D_TANG };
// Habits: cruise / graceful / dart-and-stop / host anemone / puffer / bottom forager /
// ambush / school / long laps / far: big animals that only pass by in the distance (far.h).
enum Habit : uint8_t { H_CRUISE, H_GRACEFUL, H_DART, H_HOST, H_PUFFER, H_FORAGE, H_AMBUSH, H_SCHOOL, H_LAP, H_FAR };
// The kind of home a species settles in (see reef.h). Big animals only ever pass by.
enum HomeKind : uint8_t { HK_NONE, HK_ANEMONE, HK_WEED, HK_CORAL, HK_SAND, HK_CAVE };
// Family roles (reef.h Nest). Mates and young follow their resident (leadUid) and take no slot.
enum Role : uint8_t { R_NONE, R_SUITOR, R_KID, R_MATE, R_FRY };

struct Species {
  const char *name;
  Draw draw;
  float s;            // base size in px
  Neon body, fin;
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
  uint8_t mode;        // habit sub-state (dart / stop)
  float timer;
  float puff;          // puffer inflation 0..1
  uint16_t uid;        // individual number, for the behaviour trace
  int8_t home;         // resident: index into HOMES; -1 = visitor
  float glow;          // 1 when it just settled in, fades out (a ring around it)
  // Someone at the glass (FishTank::setViewer): 0 not interested, 1 on its way at lookAt, 2 watching.
  uint8_t look;
  uint32_t lookAt;     // when it starts coming over / next small move of its watching spot
  float lx, ly;        // watching spot in front of the glass
  float zoom;          // 1..1.12: drawn a little bigger while right at the glass
  // A knock on the glass (FishTank::knock): flee until scaredUntil, then come back for a look.
  uint32_t scaredUntil, curiousAt, curiousUntil;
  float kx, ky;        // where the knock was
  float kside;         // which side of the knock it comes back to look from (-1 / 1)
  bool kArrived;       // got back to the knock: looks for a few seconds, then calms down
  uint8_t role;        // Role
  uint16_t leadUid;    // mate / fry: the resident it follows
  uint8_t biteN;       // food eaten this visit (a suitor stays once it has eaten enough)
  uint32_t kissUntil;  // mate swimming over to touch noses with its resident
};
inline bool follower(const Fish &f) { return f.role >= R_MATE; }

inline const Species &speciesOf(const Fish &f) { return SPECIES[f.sp]; }

class FishTank {
 public:
  static constexpr int N = 12;  // up to 6 taking slots, plus mates and young

  // Residents that were in view come back in place, visitors make it three fish.
  void init(uint32_t now, const Crowd &crowd, int visitorsPresent, Reef &reef);
  // Visitors leave (or settle) when their time is up, residents go exploring and come back,
  // and new visitors swim in. Food in the water brings arrivals and away residents sooner.
  void updateRoster(uint32_t now, bool foodSinking, int visitorsPresent, const Crowd &crowd);
  void update(const Tick &tk, FoodPool &food, const Crowd &crowd, uint32_t shakeAt);
  void addBodies(Crowd &crowd) const;
  void draw(M5Canvas &cv, float t) const;

  // Someone is (not) close to the screen: residents come to the glass at once, visitors more
  // slowly and some not at all, the clownfish peeks out of its anemone.
  void setViewer(bool near, uint32_t now);
  // A tap on the screen: fish nearby dart away, then come back to see what it was.
  void knock(float x, float y, uint32_t now);
  // 0 day .. 1 night. Past 0.6 the fish fall asleep: low down by their homes, barely moving
  // (the anglerfish is the exception: it hunts at night). Residents don't go out at night and
  // fewer visitors come by. Asleep they don't come to the glass; a knock startles them, then
  // they go back to bed. Food still wakes them.
  void setNight(float night, uint32_t now);
  bool asleep(const Fish &f) const;

  int slotsUsed() const;  // fish that are not leaving (each takes one tank slot)
  int targetSlots() const { return targetSlots_; }
  int alive() const;
  int fullCount() const;
  int residentsInView() const;
  uint16_t inViewMask() const;  // bit per species with a fish in the tank (the phone's archive)
  void trace(uint32_t now) const;  // one T F line per fish (see trace.h)

 private:
  bool spawnVisitor(bool inside, uint32_t now, const Crowd &crowd, int visitorsPresent);
  bool spawnResident(int sp, bool inside, uint32_t now, const Crowd &crowd);
  bool spawnSpecial(uint32_t now, const Crowd &crowd);    // a suitor, or one of the young back to visit
  void updateFamilies(uint32_t now);                       // mates and young join / leave their resident
  Fish *byUid(uint16_t uid);
  const Fish *byUid(uint16_t uid) const;
  void bubbleUp(float x, float y);
  Fish *place(int sp, bool inside, uint32_t now, const Crowd &crowd);
  bool inView(int sp) const;
  void pickTarget(Fish &f, uint32_t now, const Crowd &crowd) const;
  void startLooking(Fish &f, uint32_t now);
  void pickWatchSpot(Fish &f, const Crowd &crowd) const;

  Reef *reef_ = nullptr;
  Fish fish_[N] = {};
  uint32_t nextSpawnAt_ = 0;
  int targetSlots_ = 4;  // slot budget including visitors, re-rolled 4-6
  uint16_t nextUid_ = 1;
  uint32_t lastFoodAt_ = 0;  // last frame with food sinking
  uint32_t goneAt_[SPECIES_N] = {};  // when each species last swam out
  bool viewer_ = false;
  uint8_t courtBites_[SPECIES_N] = {};  // food suitors of each kind have eaten, over their visits
  uint8_t courtVisits_[SPECIES_N] = {};
  uint32_t kidAt_ = 0;  // reef time of the last visit by one of the young
  float night_ = 0;
  float knockX_ = 0, knockY_ = 0, knockRing_ = 0;  // ring on the glass, 1 -> 0
  struct Bub { float x, y, r; bool on; };
  Bub bubs_[8] = {};                                // a fish blowing bubbles
  float heartX_ = 0, heartY_ = 0; uint32_t heartAt_ = 0;  // two fish touching noses
};
