#include "snow_scene.h"
#include "neon.h"

namespace {
// Camera: 4.6 m in front of the turntable and 2.45 m up, looking at (0, 0.05, 0.42), lens 50 mm
// on a 36 mm sensor. World -> camera rows; the camera looks down its -z.
constexpr float CAM[3][4] = {{1, 0, 0, 0},
                             {0, 0.400095f, 0.916474f, -0.404924f},
                             {0, -0.916474f, 0.400095f, -5.196012f}};
constexpr float FOCAL_PX = 444.44f;  // 50 / 36 * 320

constexpr float BASE_HALF = 1.0f, CORNER = 0.22f, BASE_H = 0.28f;  // m, base top at z = 0
constexpr float SNOW_TOP = 0.02f;
constexpr float LAMP_X = -0.62f, LAMP_Y = 0.05f, LANTERN_Z = 1.30f;
constexpr float BENCH_X = 0.28f, BENCH_Y = 0.22f, BENCH_ROT = -0.14f;

// Line colours, and whether they get the dim glow line beside them.
enum : uint8_t { C_SNOW, C_BASE, C_DRIFT, C_STONE, C_IRON, C_WOOD, C_LANTERN, C_N };
const Neon COL[C_N] = {neon(235, 245, 255), pal::Blue, neon(120, 145, 200), neon(110, 120, 150),
                       pal::Sky, pal::Orange, pal::Yellow};
const bool GLOW[C_N] = {true, false, false, false, false, true, true};

inline uint16_t swap16(uint16_t v) { return (uint16_t)((v << 8) | (v >> 8)); }

// Inside the base's rounded square, in turntable coordinates.
bool onBase(float x, float y) {
  float h = BASE_HALF - 0.03f, r = CORNER;
  float qx = fabsf(x) - (h - r), qy = fabsf(y) - (h - r);
  return hypotf(fmaxf(qx, 0), fmaxf(qy, 0)) + fminf(fmaxf(qx, qy), 0) - r <= 0;
}

// Outline of a rounded square (half size h, corner radius r) at height z: 4 * (n + 1) points.
int roundedSquare(float h, float r, float z, int n, float cx, float cy, float (*out)[3]) {
  int k = 0;
  const float cs[4][3] = {{h - r, h - r, 0}, {-(h - r), h - r, 90}, {-(h - r), -(h - r), 180}, {h - r, -(h - r), 270}};
  for (auto &c : cs)
    for (int i = 0; i <= n; i++) {
      float a = (c[2] + 90.0f * i / n) * DEG_TO_RAD;
      out[k][0] = cx + c[0] + r * cosf(a); out[k][1] = cy + c[1] + r * sinf(a); out[k][2] = z;
      k++;
    }
  return k;
}
}  // namespace

int SnowScene::point(float x, float y, float z) {
  if (ptN_ >= PT_MAX) return ptN_ - 1;
  pts_[ptN_] = {x, y, z};
  return ptN_++;
}

void SnowScene::line(const P3 *p, int n, uint8_t col, bool closed) {
  int first = -1, prev = -1;
  for (int i = 0; i < n; i++) {
    int k = point(p[i].x, p[i].y, p[i].z);
    if (prev >= 0 && segN_ < SEG_MAX) segs_[segN_++] = {(uint16_t)prev, (uint16_t)k, col};
    if (first < 0) first = k;
    prev = k;
  }
  if (closed && n > 2 && segN_ < SEG_MAX) segs_[segN_++] = {(uint16_t)prev, (uint16_t)first, col};
}

void SnowScene::build() {
  ptN_ = segN_ = 0;
  P3 p[40];
  float q[40][3];
  auto fromQ = [&](int n) { for (int i = 0; i < n; i++) p[i] = {q[i][0], q[i][1], q[i][2]}; };

  // Base: snowy top rim, bottom edge, and four corner posts.
  int n = roundedSquare(BASE_HALF - 0.02f, CORNER, 0, 6, 0, 0, q); fromQ(n); line(p, n, C_SNOW, true);
  n = roundedSquare(BASE_HALF, CORNER, -BASE_H, 6, 0, 0, q); fromQ(n); line(p, n, C_BASE, true);
  const float post = BASE_HALF - CORNER + CORNER * 0.7071f;  // middle of each corner arc
  const float sg[4][2] = {{1, 1}, {-1, 1}, {-1, -1}, {1, -1}};
  for (auto &c : sg) {
    p[0] = {c[0] * post, c[1] * post, 0}; p[1] = {c[0] * post, c[1] * post, -BASE_H};
    line(p, 2, C_BASE);
  }

  // Wind-blown ridges in the snow.
  for (int j = 0; j < 4; j++) {
    float y0 = -0.7f + j * 0.45f;
    for (int i = 0; i < 13; i++) {
      float x = -0.72f + i * 0.12f;
      p[i] = {x, y0 + 0.05f * sinf(x * 4.5f + j * 1.7f), 0.01f};
    }
    line(p, 13, C_DRIFT);
  }

  // Cobblestones showing through where the snow melted: a path from the front to the lamp.
  uint32_t seed = 12345;
  auto rnd = [&](float a, float b) { seed = seed * 1664525u + 1013904223u; return a + (b - a) * (seed >> 8) / 16777216.0f; };
  for (int i = 0; i < 16; i++) {
    float t = rnd(0, 1), x = -0.05f + (LAMP_X + 0.2f + 0.05f) * t + rnd(-0.18f, 0.18f), y = -0.9f + 0.8f * t;
    float s = rnd(0.035f, 0.05f), a = rnd(-0.3f, 0.3f), c = cosf(a), sn = sinf(a);
    const float sq[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    for (int k = 0; k < 4; k++) p[k] = {x + s * (sq[k][0] * c - sq[k][1] * sn), y + s * (sq[k][0] * sn + sq[k][1] * c), 0.005f};
    line(p, 4, C_STONE, true);
  }

  // Street lamp: octagonal plinth, pole, collar, lantern box, cap with snow on it.
  auto octagon = [&](float r, float z, uint8_t col) {
    for (int k = 0; k < 8; k++) {
      float a = (22.5f + 45 * k) * DEG_TO_RAD;
      p[k] = {LAMP_X + r * cosf(a), LAMP_Y + r * sinf(a), z};
    }
    line(p, 8, col, true);
  };
  octagon(0.11f, 0, C_IRON);
  octagon(0.09f, 0.14f, C_IRON);
  octagon(0.06f, 0.47f, C_IRON);
  p[0] = {LAMP_X, LAMP_Y, 0.14f}; p[1] = {LAMP_X, LAMP_Y, 1.21f}; line(p, 2, C_IRON);
  {
    float zb = LANTERN_Z - 0.085f, zt = LANTERN_Z + 0.085f, rb = 0.075f * 1.414f, rt = 0.105f * 1.414f;
    P3 bot[4], top[4];
    for (int k = 0; k < 4; k++) {
      float a = (45 + 90 * k) * DEG_TO_RAD;
      bot[k] = {LAMP_X + rb * cosf(a), LAMP_Y + rb * sinf(a), zb};
      top[k] = {LAMP_X + rt * cosf(a), LAMP_Y + rt * sinf(a), zt};
    }
    line(bot, 4, C_LANTERN, true);
    line(top, 4, C_LANTERN, true);
    for (int k = 0; k < 4; k++) { p[0] = bot[k]; p[1] = top[k]; line(p, 2, C_LANTERN); }
    for (int k = 0; k < 4; k++) {  // cap: a low pyramid
      float a = (45 + 90 * k) * DEG_TO_RAD;
      p[0] = {LAMP_X + 0.15f * 1.414f * cosf(a), LAMP_Y + 0.15f * 1.414f * sinf(a), zt + 0.01f};
      p[1] = {LAMP_X, LAMP_Y, zt + 0.1f};
      line(p, 2, C_IRON);
    }
    octagon(0.12f, zt + 0.04f, C_SNOW);
  }

  // Bench: wooden seat and back slats, iron legs and armrests, a strip of snow on the seat.
  float bc = cosf(BENCH_ROT), bs = sinf(BENCH_ROT);
  auto B = [&](float dx, float dy, float z) { return P3{BENCH_X + dx * bc - dy * bs, BENCH_Y + dx * bs + dy * bc, z}; };
  for (int i = 0; i < 4; i++) { p[0] = B(-0.52f, -0.13f + i * 0.075f, 0.30f); p[1] = B(0.52f, -0.13f + i * 0.075f, 0.30f); line(p, 2, C_WOOD); }
  for (int i = 0; i < 3; i++) {
    float z = 0.42f + i * 0.085f;
    p[0] = B(-0.52f, 0.17f + i * 0.024f, z); p[1] = B(0.52f, 0.17f + i * 0.024f, z); line(p, 2, C_WOOD);
  }
  for (float sx : {-0.44f, 0.44f}) {
    p[0] = B(sx, -0.14f, 0); p[1] = B(sx, -0.14f, 0.30f); line(p, 2, C_IRON);         // front leg
    p[0] = B(sx, 0.12f, 0); p[1] = B(sx, 0.23f, 0.64f); line(p, 2, C_IRON);           // back leg
    p[0] = B(sx, -0.2f, 0.46f); p[1] = B(sx, 0.13f, 0.46f); line(p, 2, C_IRON);       // armrest
    p[0] = B(sx, -0.16f, 0.30f); p[1] = B(sx, -0.16f, 0.46f); line(p, 2, C_IRON);     // armrest post
  }
  p[0] = B(-0.46f, -0.12f, 0.32f); p[1] = B(0.44f, -0.12f, 0.32f); line(p, 2, C_SNOW);
  p[0] = B(-0.42f, 0.235f, 0.62f); p[1] = B(0.4f, 0.235f, 0.62f); line(p, 2, C_SNOW);

  // Fallen leaves: single bright pixels on the snow.
  for (auto &l : leaves_) {
    float x, y;
    do { x = rnd(-0.85f, 0.85f); y = rnd(-0.85f, 0.85f); } while (hypotf(x - LAMP_X, y - LAMP_Y) < 0.15f);
    l = {x, y, SNOW_TOP};
  }
}

void SnowScene::init() {
  build();
  float gx = CAM[0][0], gy = CAM[0][1], gl = hypotf(gx, gy) + 1e-6f;
  rx_ = gx / gl; ry_ = gy / gl;
  for (auto &f : flakes_) spawn(f, true);
}

// New flakes start above the diorama, mostly over the base: a column of snow, as in the
// reference pieces, not a storm across the whole picture.
void SnowScene::spawn(Flake &f, bool anywhere) {
  float a = frand(0, 6.2832f), r = 1.3f * sqrtf(frand(0, 1));
  f.x = r * cosf(a); f.y = r * sinf(a);
  f.z = anywhere ? frand(0.05f, 2.1f) : frand(1.8f, 2.2f);
  f.size = frand(0, 1);
  f.ph = frand(0, 6.2832f);
  f.on = true;
}

bool SnowScene::project(float x, float y, float z, float &sx, float &sy, float &d) const {
  float cx = CAM[0][0] * x + CAM[0][1] * y + CAM[0][2] * z + CAM[0][3];
  float cy = CAM[1][0] * x + CAM[1][1] * y + CAM[1][2] * z + CAM[1][3];
  float cz = CAM[2][0] * x + CAM[2][1] * y + CAM[2][2] * z + CAM[2][3];
  if (cz > -0.1f) return false;
  d = -cz;
  sx = W / 2 + FOCAL_PX * cx / d;
  sy = H / 2 - FOCAL_PX * cy / d;
  return true;
}

void SnowScene::update(const Tick &tk, bool near) {
  const float k = tk.k;
  // The turntable turns smoothly, a little every frame.
  float turns = tk.t / TURN_S;
  angle_ = 6.2832f * (turns - floorf(turns));
  float ca = cosf(angle_), sa = sinf(angle_);
  for (int i = 0; i < ptN_; i++) {
    const P3 &q = pts_[i];
    float sx, sy, d;
    if (!project(q.x * ca - q.y * sa, q.x * sa + q.y * ca, q.z, sx, sy, d)) { pd_[i] = -1; continue; }
    px_[i] = (int16_t)lroundf(sx); py_[i] = (int16_t)lroundf(sy); pd_[i] = d;
  }

  gust_ *= powf(0.97f, k);
  glow_ += ((near ? 1.35f : 1.0f) - glow_) * clampf(0.05f * k, 0, 1);
  flicker_ = 0.92f + 0.05f * sinf(tk.t * 7.3f) + 0.03f * sinf(tk.t * 17.1f);
  float breeze = 0.0012f * sinf(tk.t * 0.13f) + 0.0006f * sinf(tk.t * 0.41f + 1);
  float wind = breeze + 0.012f * gust_;  // along the camera's screen-right, m per frame

  for (auto &f : flakes_) {
    if (!f.on) { spawn(f, false); continue; }
    f.z -= (0.006f + 0.008f * f.size) * k;  // big (near-looking) flakes fall a little faster
    float sway = sinf(tk.t * 1.3f + f.ph) * 0.0018f;
    f.x += rx_ * (wind + sway) * k;
    f.y += ry_ * (wind + sway) * k;
    if (f.z > SNOW_TOP) continue;
    float lx = f.x * ca + f.y * sa, ly = -f.x * sa + f.y * ca;  // into turntable coordinates
    if (onBase(lx, ly)) {
      settled_[settledNext_] = {lx, ly, frand(0.6f, 1.0f)};
      settledNext_ = (settledNext_ + 1) % SETTLED_N;
    }
    f.on = false;  // missed the base: gone below the edge of the diorama
  }
  for (auto &s : settled_) if (s.life > 0) s.life -= 0.0015f * k;  // ~20 s to melt in
}

void SnowScene::tapFar() {
  // Snow shaken off the lantern cap: a puff of flakes from just under it.
  float ca = cosf(angle_), sa = sinf(angle_);
  float lx = LAMP_X * ca - LAMP_Y * sa, ly = LAMP_X * sa + LAMP_Y * ca;
  int n = 0;
  for (auto &f : flakes_) {
    if (n >= 28) break;
    if (f.on && f.z < 1.6f) continue;  // keep the ones already falling in view
    f.x = lx + frand(-0.1f, 0.1f); f.y = ly + frand(-0.1f, 0.1f); f.z = LANTERN_Z + frand(0, 0.12f);
    f.size = frand(0.4f, 1); f.ph = frand(0, 6.2832f); f.on = true;
    n++;
  }
}

void SnowScene::tapSide(int dir) { gust_ = -dir * 1.0f; }

void SnowScene::print() const {
  Serial.printf("[snow] points=%d segments=%d angle=%.0f\n", ptN_, segN_, angle_ * RAD_TO_DEG);
}

void SnowScene::draw(M5Canvas &cv, float) const {
  cv.fillScreen(TFT_BLACK);
  uint16_t *buf = (uint16_t *)cv.getBuffer();
  float ca = cosf(angle_), sa = sinf(angle_);
  float inten = glow_ * flicker_;

  // Warm halo round the lantern, added under the lines.
  float lwx = LAMP_X * ca - LAMP_Y * sa, lwy = LAMP_X * sa + LAMP_Y * ca;
  float hx, hy, hd;
  if (project(lwx, lwy, LANTERN_Z, hx, hy, hd)) {
    float R = 40 * 4.6f / hd;
    int r = (int)R, cx = (int)hx, cy = (int)hy;
    for (int y = max(0, cy - r); y < min(H, cy + r); y++) {
      for (int x = max(0, cx - r); x < min(W, cx + r); x++) {
        float d2 = (float)((x - cx) * (x - cx) + (y - cy) * (y - cy)) / (R * R);
        if (d2 >= 1) continue;
        float a = (1 - d2) * (1 - d2) * 0.3f * inten;
        uint16_t v = swap16(buf[y * W + x]);
        int rr = (v >> 11) + (int)(31 * a), gg = ((v >> 5) & 63) + (int)(42 * a), bb = (v & 31) + (int)(8 * a);
        buf[y * W + x] = swap16((uint16_t)((min(rr, 31) << 11) | (min(gg, 63) << 5) | min(bb, 31)));
      }
    }
  }

  // The diorama: lines further from the camera are dimmer (distance ~4.1 near .. ~6.2 far).
  for (int i = 0; i < segN_; i++) {
    const Seg &s = segs_[i];
    if (pd_[s.a] < 0 || pd_[s.b] < 0) continue;
    float d = (pd_[s.a] + pd_[s.b]) * 0.5f;
    float k = 1 - 0.5f * clampf((d - 4.1f) / 2.1f, 0, 1);
    if (s.col == C_LANTERN) k *= clampf(inten, 0, 1);
    const Neon &c = COL[s.col];
    if (GLOW[s.col]) cv.drawLine(px_[s.a] + 1, py_[s.a], px_[s.b] + 1, py_[s.b], dim565(c.g, k));
    cv.drawLine(px_[s.a], py_[s.a], px_[s.b], py_[s.b], dim565(c.c, k));
  }
  for (int i = 0; i < LEAF_N; i++) {
    const P3 &l = leaves_[i];
    float sx, sy, d;
    if (project(l.x * ca - l.y * sa, l.x * sa + l.y * ca, l.z, sx, sy, d))
      cv.drawPixel((int)sx, (int)sy, i % 2 ? pal::Yellow.c : pal::Orange.c);
  }

  // Snow lying on the base, turning with it.
  for (auto &s : settled_) {
    if (s.life <= 0) continue;
    float sx, sy, d;
    if (project(s.x * ca - s.y * sa, s.x * sa + s.y * ca, SNOW_TOP, sx, sy, d))
      cv.drawPixel((int)sx, (int)sy, dim565(pal::White.c, 0.3f + 0.5f * s.life));
  }

  // Falling flakes: bigger when near the camera, warm and bright in the lamp light.
  for (auto &f : flakes_) {
    if (!f.on) continue;
    float sx, sy, d;
    if (!project(f.x, f.y, f.z, sx, sy, d) || sx < 0 || sx >= W || sy < 0 || sy >= H) continue;
    float dx = f.x - lwx, dy = f.y - lwy, dz = f.z - LANTERN_Z;
    float lit = clampf(1 - (dx * dx + dy * dy + dz * dz) / 0.6f, 0, 1) * inten;
    float b = clampf(0.4f + 0.45f * f.size + 0.5f * lit, 0, 1);
    uint16_t c = rgb565((uint8_t)(255 * b), (uint8_t)((240 - 25 * lit) * b), (uint8_t)((255 - 110 * lit) * b));
    if (f.size > 0.7f && d < 4.7f) cv.fillRect((int)sx, (int)sy, 2, 2, c);
    else cv.drawPixel((int)sx, (int)sy, c);
  }
}
