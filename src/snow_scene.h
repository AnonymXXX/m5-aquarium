// Second scene: a snowy night diorama turning slowly on a turntable, on its own (not in the tank).
// Neon line art like the aquarium, drawn live in 3D: a rounded square base with snow and a few
// cobblestones, a street lamp with a glowing lantern and a park bench (seat and back as dimly
// filled panels so it reads as a bench from any side), all as polylines in the
// turntable's frame, turned and projected every frame. Lines further away are dimmer, so the
// shape reads as 3D. The base is solid (filled top, shaded sides facing you), not a glass box. Live snow falls round it; flakes that land on the base stay there and
// turn with it. A warm flickering halo follows the lantern.
//
// Taps: far edge shakes snow off the lantern, left / right blows a gust towards the other side.
// A hand over the prism turns the lamp up.
#pragma once
#include <M5Unified.h>
#include "config.h"

class SnowScene {
 public:
  void init();
  void update(const Tick &tk, bool near, float night = 0);  // night: the lamp burns brighter
  void draw(M5Canvas &cv, float t) const;
  void tapFar();
  void tapSide(int dir);  // -1 tapped on the left: the gust blows to the right, +1 the other way
  void print() const;     // serial "turn": geometry size and current angle

 private:
  struct P3 { float x, y, z; };
  struct Seg { uint16_t a, b; uint8_t col; };
  struct Quad { uint16_t p[4]; uint8_t col; };          // a dimly filled panel (bench seat, back)
  struct Flake { float x, y, z, size, ph; bool on; };  // world metres, z up; size 0..1
  struct Settled { float x, y, life; };                // on the base, in turntable coordinates
  static constexpr int PT_MAX = 420, SEG_MAX = 420, PANEL_MAX = 4, LEAF_N = 16;
  static constexpr int FLAKE_N = 260, SETTLED_N = 140;
  static constexpr float TURN_S = 60;                  // seconds per full turn
  static constexpr int RING_N = 28;                    // points round the base outline

  int point(float x, float y, float z);
  // Polyline through n points (closed: back to the first), all in colour col.
  void line(const P3 *p, int n, uint8_t col, bool closed = false);
  // Panel with corners a..d (in order): filled dimly, outlined in col.
  void panel(const P3 *c, uint8_t col);
  void build();
  void spawn(Flake &f, bool anywhere);
  // World point -> screen; false when behind the camera. d = distance along the view.
  bool project(float x, float y, float z, float &sx, float &sy, float &d) const;

  P3 pts_[PT_MAX];
  Seg segs_[SEG_MAX];
  Quad quads_[PANEL_MAX];
  int ptN_ = 0, segN_ = 0, quadN_ = 0;
  int16_t px_[PT_MAX], py_[PT_MAX];  // projected this frame
  float pd_[PT_MAX];                  // their distance from the camera
  P3 leaves_[LEAF_N];
  Flake flakes_[FLAKE_N] = {};
  Settled settled_[SETTLED_N] = {};
  int settledNext_ = 0;
  float angle_ = 0;            // turntable angle (radians)
  float gust_ = 0, glow_ = 1, flicker_ = 1;
  float rx_ = 1, ry_ = 0;      // the camera's screen-right direction on the ground
  float eye_[3] = {0, 0, 0};   // camera position in the world
  // The base is solid: its top is filled, and only the sides facing the camera are drawn.
  uint16_t top_[RING_N], bot_[RING_N], centre_ = 0;
  void drawBase(M5Canvas &cv, float ca, float sa) const;
  // Solid bits drawn before the lines. ground: snow mounds, the lamp's pool of light, its iron
  // plinth with snow on top. Otherwise (after the bench panels): snow on the bench and the lantern.
  void drawSolids(M5Canvas &cv, float ca, float sa, float inten, bool ground) const;
  float cover_ = 0.5f;         // how much snow has settled on the ground: 0 bare .. 1 full
};
