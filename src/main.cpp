// Neon line-art aquarium for M5Stack CoreS3.
// - Bright lines on black, meant to be viewed through a beam-splitter prism.
// - Tilt the device: the food jar at the top tilts with it and pours past 65 degrees.
// - Shake: a handful of food. Tap: a pinch where you touched.
// - Hold the screen 1.2 s: rotate the picture 180 degrees (for mounting the prism), remembered.
// - When the phone connects over BLE the on-screen jar hides and food comes from the phone.
//
// This file only wires the modules together; each one owns its own state.
#include <M5Unified.h>
#include "ble_link.h"
#include "config.h"
#include "crowd.h"
#include "device_pose.h"
#include "fish.h"
#include "food.h"
#include "food_jar.h"
#include "neon.h"
#include "scenery.h"
#include "stats.h"
#include "visitors.h"

namespace {

M5Canvas canvas(&M5.Display);

struct Aquarium {
  DevicePose pose;
  BleLink ble;
  FoodJar jar;
  FoodPool food;
  FishTank fish;
  Visitors visitors;
  Crowd crowd;  // body boxes of all animals, rebuilt around the fish update
  Scenery scenery;
  Ripples ripples;
  Stats stats;
  float t = 0;          // animation clock (s)
  uint32_t lastMs = 0;
};
Aquarium aq;

void rebuildCrowd() {
  aq.crowd.clear();
  aq.fish.addBodies(aq.crowd);
  aq.visitors.addBodies(aq.crowd);
}

void handleInput(const Tick &tk) {
  if (aq.pose.update(tk.now)) aq.jar.onShake(tk, aq.ble.connected(), aq.food);
  auto td = M5.Touch.getDetail();
  if (td.wasHold()) {
    aq.pose.toggleFlip();
  } else if (td.wasClicked()) {
    aq.jar.onTap(td.x, tk, aq.food);
  }
}

void simulate(const Tick &tk) {
  aq.ble.update(tk, aq.food);
  aq.jar.update(tk, aq.pose.tiltDeg(), aq.ble.connected(), aq.food);
  aq.food.update(tk, aq.pose.tiltDeg(), aq.ripples);

  // The roster still sees last frame's crowd; fish then steer around a fresh one.
  aq.fish.updateRoster(tk.now, aq.food.anySinking(), aq.visitors.present(), aq.crowd);
  rebuildCrowd();
  aq.fish.update(tk, aq.food, aq.crowd, aq.ripples, aq.pose.shakeAt());
  rebuildCrowd();
  aq.stats.frame(aq.crowd.anyOverlap());

  aq.visitors.update(tk, aq.food, aq.fish.slotsUsed(), aq.fish.targetSlots());
  aq.ripples.update(tk.k);
  aq.scenery.update(tk.k, tk.t);
}

void render(float t) {
  canvas.fillScreen(TFT_BLACK);
  aq.scenery.draw(canvas, t);
  aq.ripples.draw(canvas);
  aq.visitors.draw(canvas, t);
  aq.food.draw(canvas);
  aq.fish.draw(canvas, t);
  if (aq.ble.connected()) {
    // small dot in the corner: the phone is the food jar now
    canvas.drawCircle(310, 9, 4, pal::Cyan.g);
    canvas.fillCircle(310, 9, 2, pal::Cyan.c);
  } else {
    aq.jar.draw(canvas);
  }
  canvas.pushSprite(0, 0);
}

void logStats(uint32_t now) {
  if (!aq.stats.due(now)) return;
  StatsSnapshot s;
  s.accX = aq.pose.accX(); s.accY = aq.pose.accY(); s.accZ = aq.pose.accZ();
  s.tiltDeg = aq.pose.tiltDeg(); s.jarAngle = aq.jar.angle(); s.jarStock = aq.jar.stock();
  s.food = aq.food.count();
  s.fullFish = aq.fish.fullCount(); s.aliveFish = aq.fish.alive();
  s.jellyState = aq.visitors.state(Visitors::JELLY);
  s.horseState = aq.visitors.state(Visitors::HORSE);
  s.crabState = aq.visitors.state(Visitors::CRAB);
  s.phone = aq.ble.connected(); s.bleMsgs = aq.ble.messages();
  s.bleConnects = aq.ble.connects(); s.bleDisconnects = aq.ble.disconnects();
  aq.stats.print(now, s);
}

}  // namespace

void setup() {
  aq.stats.begin();
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  M5.Display.setBrightness(200);
  M5.Touch.setHoldThresh(1200);
  aq.pose.begin();

  canvas.setColorDepth(16);
  canvas.setPsram(false);  // internal RAM: PSRAM drops the frame rate from ~29 to ~20 fps
  bool ok = canvas.createSprite(W, H) != nullptr;
  Serial.printf("[aquarium] boot rot=%d flipped=%d sprite=%d imu=%d\n", aq.pose.baseRotation(), aq.pose.flipped(), ok,
                (int)M5.Imu.getType());

  uint32_t now = millis();
  aq.visitors.init(now);
  aq.fish.init(now, aq.crowd, aq.visitors.present());
  aq.scenery.init();
  aq.ble.begin();
  Serial.printf("[aquarium] ble ready, free heap=%u\n", ESP.getFreeHeap());
  aq.lastMs = millis();
}

void loop() {
  M5.update();
  uint32_t now = millis();
  float k = clampf((now - aq.lastMs) / 33.3f, 0.3f, 2.5f);
  aq.lastMs = now;
  aq.t += k * 0.033f;
  const Tick tk = {k, aq.t, now};

  handleInput(tk);
  simulate(tk);
  render(aq.t);
  logStats(now);
}
