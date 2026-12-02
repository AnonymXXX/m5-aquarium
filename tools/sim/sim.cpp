// Runs the tank's behaviour (fish, visitors, food, reef) on the computer with a virtual clock,
// so a long behaviour trace takes seconds instead of a real-time run on the CoreS3.
// Output: the same serial lines as the device with "trace 1" (see src/trace.h).
//
//   tools/sim/run.sh <seed> <seconds> [plan file]
//
// Plan file: one "<second>:<command>" per line, the device's serial commands:
// reef, age <days>, speed <x>, feed <n>, time <epoch> <tz>, trace 0|1, near 0|1, knock <x> <y>,
// hour <h>|auto.
#include <random>
#include "crowd.h"
#include "far.h"
#include "night.h"
#include "fish.h"
#include "food.h"
#include "reef.h"
#include "scenery.h"
#include "trace.h"
#include "visitors.h"

uint32_t sim::nowMs = 0;
static std::mt19937 rng;
uint32_t sim::random32() { return rng(); }
SerialStub Serial;
M5Stub M5;
bool trace::on = true;

namespace {
Reef reef;
FoodPool food;
FishTank fish;
Visitors visitors;
FarLayer far;
NightLayer night;
Crowd crowd;
Ripples ripples;
Scenery scenery;
float t = 0;
bool viewer = false;

void rebuildCrowd() {
  crowd.clear();
  fish.addBodies(crowd);
  visitors.addBodies(crowd);
}

void command(const char *line) {
  if (!strcmp(line, "reef")) reef.print();
  else if (!strncmp(line, "age ", 4)) reef.setAgeDays(atof(line + 4));
  else if (!strncmp(line, "speed ", 6)) reef.setSpeed(atof(line + 6));
  else if (!strncmp(line, "trace ", 6)) trace::on = atoi(line + 6) != 0;
  else if (!strncmp(line, "time ", 5)) { char *e; uint32_t ep = strtoul(line + 5, &e, 10); reef.setTime(ep, atoi(e)); }
  else if (!strcmp(line, "breed")) reef.breed();
  else if (!strcmp(line, "whale")) far.forceWhale();
  else if (!strncmp(line, "moon ", 5)) night.forceMoon(!strcmp(line + 5, "auto") ? -1 : atoi(line + 5));
  else if (!strncmp(line, "hour ", 5)) night.forceHour(!strcmp(line + 5, "auto") ? -1 : atof(line + 5));
  else if (!strncmp(line, "near ", 5)) viewer = atoi(line + 5) == 1;
  else if (!strncmp(line, "knock ", 6)) { char *e; float x = strtof(line + 6, &e); fish.knock(x, strtof(e, nullptr), sim::nowMs); }
  else if (!strncmp(line, "feed ", 5))
    for (int i = atoi(line + 5); i > 0; i--) food.spawn(160 + frand(-40, 40), frand(-6, 4), frand(-0.3f, 0.3f), frand(0.5f, 1.5f), t);
}
}  // namespace

int main(int argc, char **argv) {
  if (argc < 3) { fprintf(stderr, "usage: sim <seed> <seconds> [plan]\n"); return 1; }
  rng.seed(atoi(argv[1]));
  uint32_t endMs = (uint32_t)(atof(argv[2]) * 1000);
  std::vector<std::pair<uint32_t, std::string>> plan;
  if (argc > 3) {
    FILE *fp = fopen(argv[3], "r");
    char buf[128];
    while (fp && fgets(buf, sizeof buf, fp)) {
      char *colon = strchr(buf, ':');
      if (!colon) continue;
      *colon = 0;
      std::string cmd(colon + 1);
      while (!cmd.empty() && (cmd.back() == '\n' || cmd.back() == '\r')) cmd.pop_back();
      plan.push_back({(uint32_t)(atof(buf) * 1000), cmd});
    }
    if (fp) fclose(fp);
  }

  sim::nowMs = 1000;
  reef.begin();
  visitors.init(sim::nowMs, reef);
  far.init(sim::nowMs);
  night.init();
  fish.init(sim::nowMs, crowd, visitors.present(), reef);
  scenery.init();
  size_t next = 0;
  uint32_t lastTrace = 0;
  const uint32_t frameMs = 33;
  for (; sim::nowMs < endMs; sim::nowMs += frameMs) {
    while (next < plan.size() && plan[next].first <= sim::nowMs) {
      printf(">>> %s\n", plan[next].second.c_str());
      command(plan[next].second.c_str());
      next++;
    }
    const Tick tk = {1.0f, t, sim::nowMs};
    t += 0.033f;
    // Same order as simulate() in src/main.cpp, without the jar, BLE and IMU.
    reef.update(tk.now);
    fish.setViewer(viewer, tk.now);
    night.update(tk, reef);
    if (night.moonlit()) reef.see(M_MOON);
    fish.setNight(night.level(), tk.now);
    food.update(tk, 0, ripples);
    fish.updateRoster(tk.now, food.anySinking(), visitors.present(), crowd);
    rebuildCrowd();
    fish.update(tk, food, crowd, 0);
    rebuildCrowd();
    visitors.update(tk, food, fish.slotsUsed(), fish.targetSlots());
    if (far.update(tk)) reef.see(M_WHALE);
    ripples.update(tk.k);
    scenery.update(tk.k, tk.t);
    if (trace::on && sim::nowMs - lastTrace >= 1000) {
      lastTrace = sim::nowMs;
      printf("T %lu R %lu %.3f %d %d %d %d %d %.2f\n", (unsigned long)sim::nowMs, (unsigned long)reef.now(), reef.ageDays(),
             fish.residentsInView(), fish.targetSlots(), fish.slotsUsed(), visitors.present(), food.count(), night.level());
      fish.trace(sim::nowMs);
      visitors.trace(sim::nowMs);
      far.trace(sim::nowMs);
    }
  }
  return 0;
}
