// Neon line art for every fish species. Each drawing works in the fish's local frame
// (art::Pen): u along the body in units of the fish size, + = snout; v downwards.
// Mirroring and the turn squash come from the pen, so every shape flips symmetrically.
#include "fish_draw.h"
#include "fish.h"
#include "line_art.h"

using namespace art;

namespace {

// Per-frame animation values shared by the species drawings.
struct Look {
  const Pen &p;
  const Fish &f;
  uint16_t B, Bg, F, Fg;  // body / fin colours and their glows
  float belly;            // 1..1.2, rounder after eating
  float wag;              // tail swing
  float fl;               // slow fin ripple
  float pf;               // pectoral fin beat
  float t;
  bool far;               // far-away silhouette: no eyes / mouth (they'd be bright dots)
};

// Body profiles: (u, half height) from the snout to the tail root.
const float FUSIFORM[][2] = {{1.0f, 0}, {0.9f, 0.42f}, {0.65f, 0.78f}, {0.3f, 0.98f}, {-0.1f, 0.96f}, {-0.5f, 0.7f}, {-0.8f, 0.42f}, {-0.95f, 0.3f}};
const float ROUNDED[][2] = {{1.0f, 0}, {0.9f, 0.5f}, {0.68f, 0.85f}, {0.3f, 1.0f}, {-0.15f, 0.95f}, {-0.55f, 0.7f}, {-0.82f, 0.45f}, {-0.92f, 0.38f}};
const float EGG[][2] = {{1.0f, 0}, {0.88f, 0.48f}, {0.62f, 0.85f}, {0.25f, 1.0f}, {-0.15f, 0.95f}, {-0.5f, 0.72f}, {-0.75f, 0.45f}, {-0.88f, 0.3f}};
const float DISC[][2] = {{1.0f, 0}, {0.92f, 0.42f}, {0.7f, 0.8f}, {0.3f, 1.0f}, {-0.15f, 0.97f}, {-0.55f, 0.72f}, {-0.85f, 0.38f}, {-0.95f, 0.26f}};
const float DIAMOND[][2] = {{1.0f, 0.08f}, {0.55f, 0.68f}, {0.05f, 1.0f}, {-0.45f, 0.72f}, {-0.68f, 0.2f}};
const float TORPEDO[][2] = {{1.0f, 0}, {0.88f, 0.48f}, {0.6f, 0.85f}, {0.2f, 1.0f}, {-0.3f, 0.84f}, {-0.7f, 0.48f}, {-0.95f, 0.22f}};
constexpr int PROFILE_N = 8;

// Forked tail from the tail root (u0, -ht..hb): two lobes and a notch.
void forkTail(const Pen &p, float u0, float ht, float hb, float len, float spread, float notch, float wag, uint16_t c) {
  float tu = u0 - len, nu = u0 - len * notch;
  float pts[][2] = {{u0, -ht}, {tu, -spread + wag}, {nu, wag * 0.5f}, {tu, spread + wag}, {u0, hb}};
  p.poly(pts, 5, c);
}

// Gill cover: a shallow arc bowing towards the tail.
void gill(const Pen &p, float u, float ht, float hb, uint16_t c) {
  float pts[][2] = {{u, -ht}, {u - 0.08f, 0}, {u, hb}};
  p.poly(pts, 3, c);
}

// Generic blue reef fish: forked tail, dorsal/anal/pectoral fins, gill arc, cyan lateral stripe.
void drawBlue(const Look &k) {
  const Pen &p = k.p;
  float top = 0.6f, bot = 0.6f * k.belly;
  float dorsal[][2] = {{0.28f, -0.58f}, {-0.18f, -0.98f + k.fl}, {-0.55f, -0.41f}};
  float anal[][2] = {{-0.35f, 0.8f * bot}, {-0.62f, bot + 0.16f - k.fl}, {-0.8f, 0.42f * bot}};
  float pect[][2] = {{0.38f, 0.12f}, {0.05f, 0.32f + k.pf}, {0.22f, 0.27f}};
  p.poly(dorsal, 3, k.F);
  p.poly(anal, 3, k.F);
  forkTail(p, -0.95f, 0.3f * top, 0.3f * bot, 0.6f, 0.5f, 0.45f, k.wag, k.F);
  body(p, FUSIFORM, PROFILE_N, top, bot, k.B, k.Bg);
  p.line(0.35f, -0.06f, -0.85f, -0.02f, k.Fg);
  gill(p, 0.47f, 0.42f, 0.42f * k.belly, k.Bg);
  p.poly(pect, 3, k.F);
  eye(p, 0.62f, -0.16f, 2);
  mouth(p, 1.0f, 0.03f, k.f.chomp, k.B);
}

// Small green darter, zebra-danio style: slim body, two yellow stripes running into the tail.
void drawDanio(const Look &k) {
  const Pen &p = k.p;
  float top = 0.44f, bot = 0.44f * k.belly;
  float dorsal[][2] = {{-0.05f, -0.43f}, {-0.32f, -0.72f + k.fl}, {-0.52f, -0.3f}};
  float anal[][2] = {{-0.3f, 0.82f * bot}, {-0.55f, bot + 0.2f - k.fl}, {-0.75f, 0.45f * bot}};
  p.poly(dorsal, 3, k.B);
  p.poly(anal, 3, k.B);
  forkTail(p, -0.95f, 0.3f * top, 0.3f * bot, 0.62f, 0.45f, 0.45f, k.wag, k.B);
  body(p, FUSIFORM, PROFILE_N, top, bot, k.B, k.Bg);
  float stripe[][2] = {{0.5f, -0.13f}, {-0.95f, -0.1f}, {-1.4f, -0.1f + k.wag * 0.85f}};
  p.poly(stripe, 3, k.F);
  p.line(0.38f, 0.15f, -0.95f, 0.11f, k.F);
  eye(p, 0.66f, -0.1f, 1);
  mouth(p, 1.0f, 0.02f, k.f.chomp, k.B);
}

// Angelfish: tall diamond body, sail-like dorsal and anal fins with trailing tips,
// long pelvic streamers, vertical bars (one through the eye).
void drawAngel(const Look &k) {
  const Pen &p = k.p;
  float b = k.belly, top = 0.62f, bot = 0.62f * b;
  float tw = sinf(k.f.phase * 0.8f) * 0.07f;        // trailing tips sway slowly
  float pw = sinf(k.f.phase * 0.9f + 2) * 0.06f;
  float dorsal[][2] = {{0.35f, -0.53f}, {-0.1f, -0.95f}, {-0.75f, -1.18f + tw}, {-0.42f, -0.45f}};
  float anal[][2] = {{0.2f, 0.56f * b}, {-0.15f, 0.95f * b}, {-0.75f, 1.18f + tw}, {-0.42f, 0.45f * b}};
  float tail[][2] = {{-0.68f, -0.12f}, {-1.02f, -0.4f + k.wag}, {-0.95f, k.wag * 0.7f}, {-1.02f, 0.4f + k.wag}, {-0.68f, 0.12f * b}};
  p.poly(dorsal, 4, k.F);
  p.poly(anal, 4, k.F);
  p.poly(tail, 5, k.F);
  p.line(0.3f, 0.52f * b, -0.05f, 1.1f + pw, k.F);
  p.line(0.26f, 0.55f * b, 0.08f, 1.18f + pw * 1.3f, k.F);
  p.line(0.56f, -0.36f, 0.56f, 0.36f * b, k.Fg);
  p.line(0.06f, -0.6f, 0.06f, 0.6f * b, k.Fg);
  p.line(-0.42f, -0.86f, -0.42f, 0.86f * b, k.Fg);
  body(p, DIAMOND, 5, top, bot, k.B, k.Bg);
  eye(p, 0.6f, -0.16f, 2);
  mouth(p, 1.0f, 0, k.f.chomp, k.B);
}

// One clownfish band: two white lines, with black lines either side that cut the
// orange outline so the band reads as edged in dark. bulge > 0 curves it forward.
void clownBand(const Pen &p, float u, float bulge, float top, float bot) {
  float h = profileAt(ROUNDED, PROFILE_N, u);
  float ht = h * top, hb = h * bot, e = p.pxU(), m = 2 * p.pxV();
  const float edges[2] = {u + e, u - 2 * e}, whites[2] = {u, u - e};
  for (float w : edges) { p.line(w, -ht - m, w + bulge, 0, DARK); p.line(w + bulge, 0, w, hb + m, DARK); }
  for (float w : whites) { p.line(w, -ht, w + bulge, 0, pal::White.c); p.line(w + bulge, 0, w, hb, pal::White.c); }
}

// Clownfish: stubby body, three white bands, notched dorsal fin, rounded tail.
void drawClown(const Look &k) {
  const Pen &p = k.p;
  float top = 0.55f, bot = 0.55f * k.belly;
  body(p, ROUNDED, PROFILE_N, top, bot, k.B, k.Bg);
  clownBand(p, 0.42f, -0.07f, top, bot);
  clownBand(p, -0.05f, 0.09f, top, bot);
  clownBand(p, -0.8f, 0, top, bot);
  float dorsal[][2] = {{0.35f, -0.53f}, {0.12f, -0.85f + k.fl}, {-0.05f, -0.6f}, {-0.3f, -0.88f + k.fl}, {-0.6f, -0.4f}};
  float anal[][2] = {{-0.35f, 0.83f * bot}, {-0.58f, bot + 0.22f - k.fl}, {-0.78f, 0.5f * bot}};
  float pect[][2] = {{0.4f, 0.12f}, {0.12f, 0.36f + k.pf}, {0.26f, 0.3f}};
  float w = k.wag;
  float tail[][2] = {{-0.92f, -0.21f}, {-1.22f, -0.45f + w}, {-1.42f, -0.16f + w}, {-1.42f, 0.16f + w}, {-1.22f, 0.45f + w}, {-0.92f, 0.21f * k.belly}};
  p.poly(dorsal, 5, k.B);
  p.poly(anal, 3, k.B);
  p.poly(tail, 6, k.B);
  p.poly(pect, 3, k.B);
  eye(p, 0.66f, -0.12f, 2);
  mouth(p, 1.0f, 0.04f, k.f.chomp, k.B);
}

// Pufferfish: squat body that rounds out when inflated, spines that lie flat and
// stand up when puffed, dim spots, fluttering pectoral, big eye, little beak.
void drawPuffer(const Look &k) {
  const Fish &f = k.f;
  float s = k.p.sv;
  float r = s * 0.75f * (1 + 0.15f * f.chomp + 0.45f * f.puff) * k.belly;
  const Pen p{k.p.cv, f.x, f.y, k.p.su / s * r, r};  // unit = body radius
  float eu = 1.1f - 0.1f * f.puff, ev = 0.88f + 0.12f * f.puff;
  float w = sinf(f.phase) * 0.3f, flut = sinf(f.phase * 3) * 0.12f;

  float tail[][2] = {{-eu + 0.05f, -0.2f}, {-eu - 0.4f, -0.42f + w}, {-eu - 0.32f, w}, {-eu - 0.4f, 0.42f + w}, {-eu + 0.05f, 0.2f}};
  float dorsal[][2] = {{-0.45f, -0.8f * ev}, {-0.8f, -0.98f * ev + w * 0.3f}, {-0.78f, -0.55f * ev}};
  float anal[][2] = {{-0.45f, 0.8f * ev}, {-0.8f, 0.98f * ev + w * 0.3f}, {-0.78f, 0.55f * ev}};
  p.poly(tail, 5, k.F);
  p.poly(dorsal, 3, k.F);
  p.poly(anal, 3, k.F);

  int ex = p.X(0), ey = p.Y(0), rx = ri(fabsf(p.su) * eu), ry = ri(r * ev);
  p.cv.drawEllipse(ex, ey, rx + 1, ry + 1, k.Bg);
  p.cv.drawEllipse(ex, ey, rx, ry, k.B);

  // Spines: short and swept back when relaxed, long and radial when puffed.
  float len = (1.5f + 3.5f * f.puff) / r, back = (1 - f.puff) * 0.9f * len;
  for (int i = 0; i < 10; i++) {
    float an = 0.5f + i * (2 * PI - 1.0f) / 9;
    float ca = cosf(an), sa = sinf(an);
    float bu = ca * eu, bv = sa * ev;
    p.line(bu, bv, bu + ca * len - back, bv + sa * len, k.F);
  }
  uint16_t spot = dim565(k.B, 0.55f);
  const float spots[4][2] = {{0.0f, -0.6f}, {-0.36f, -0.46f}, {-0.62f, -0.16f}, {-0.22f, -0.2f}};
  for (auto &sp : spots) p.dot(sp[0], sp[1] * ev, 1, spot);
  float bellyLine[][2] = {{0.55f, 0.5f * ev}, {0.0f, 0.66f * ev}, {-0.55f, 0.5f * ev}};
  p.poly(bellyLine, 3, k.Bg);
  float pect[][2] = {{-0.18f, -0.06f + flut}, {0.12f, 0.1f}, {-0.18f, 0.3f + flut}};
  p.poly(pect, 3, k.F);
  p.line(eu - 0.04f, -0.1f, eu + 0.08f, -0.03f, pal::White.c);  // beak
  p.line(eu - 0.04f, 0.12f, eu + 0.08f, 0.06f, pal::White.c);
  eye(p, 0.42f * eu, -0.3f * ev, 3);
  mouth(p, eu, 0.04f, f.chomp, k.B);
}

// Goldfish: deep egg body, tall dorsal, long double fan tail with a wave running
// down each lobe, flowing pelvic/anal fins, a few scale arcs.
void drawGold(const Look &k) {
  const Pen &p = k.p;
  float b = k.belly, top = 0.64f, bot = 0.66f * b, ph = k.f.phase;
  float w1 = sinf(ph - 0.8f) * 0.1f, w2 = sinf(ph - 1.6f) * 0.2f, w3 = sinf(ph - 2.4f) * 0.3f;
  float up[][2] = {{-0.88f, -0.17f}, {-1.2f, -0.42f + w1}, {-1.55f, -0.66f + w2}, {-1.85f, -0.7f + w3}, {-1.42f, w2}};
  float lo[][2] = {{-0.88f, 0.17f * b}, {-1.2f, 0.42f + w1}, {-1.55f, 0.66f + w2}, {-1.85f, 0.7f + w3}, {-1.42f, w2}};
  p.poly(up, 5, k.F);
  p.poly(lo, 5, k.F);
  p.line(-0.9f, 0, -1.62f, -0.5f + w2, k.Fg);
  p.line(-0.9f, 0, -1.62f, 0.5f + w2, k.Fg);
  float dorsal[][2] = {{0.32f, -0.62f}, {0.05f, -1.02f + k.fl}, {-0.35f, -1.0f + k.fl * 1.5f}, {-0.62f, -0.4f}};
  float pelvic[][2] = {{0.1f, 0.97f * bot}, {-0.22f, bot + 0.38f + k.fl}, {-0.05f, 0.9f * bot}};
  float anal[][2] = {{-0.45f, 0.76f * bot}, {-0.72f, bot + 0.26f - k.fl}, {-0.8f, 0.4f * bot}};
  p.poly(dorsal, 4, k.F);
  p.poly(pelvic, 3, k.F);
  p.poly(anal, 3, k.F);
  body(p, EGG, PROFILE_N, top, bot, k.B, k.Bg);
  gill(p, 0.42f, 0.55f, 0.57f * b, k.Bg);
  const float scales[3][2] = {{0.12f, -0.22f}, {-0.22f, -0.3f}, {-0.08f, 0.15f}};
  for (auto &sc : scales) {
    float arc[][2] = {{sc[0] + 0.04f, sc[1] - 0.14f}, {sc[0] - 0.06f, sc[1]}, {sc[0] + 0.04f, sc[1] + 0.14f}};
    p.poly(arc, 3, k.Bg);
  }
  float pect[][2] = {{0.36f, 0.2f}, {0.1f, 0.42f + k.pf}, {0.22f, 0.36f}};
  p.poly(pect, 3, k.F);
  eye(p, 0.6f, -0.2f, 2);
  mouth(p, 1.0f, 0.02f, k.f.chomp, k.B);
}

// Anglerfish: huge head, underslung jaw that drops when biting, fangs, ragged dorsal,
// rod over the head ending in a pulsing glowing lure.
void drawAngler(const Look &k) {
  const Pen &p = k.p;
  float b = k.belly, jaw = k.f.chomp * 0.22f, bob = sinf(k.t * 2) * 0.12f;
  float up[][2] = {{1.02f, -0.12f}, {0.85f, -0.5f}, {0.5f, -0.72f}, {0.05f, -0.7f}, {-0.45f, -0.5f}, {-0.8f, -0.25f}, {-0.92f, -0.16f}};
  float lo[][2] = {{1.1f, 0.2f + jaw}, {0.85f, 0.56f * b}, {0.4f, 0.75f * b}, {-0.1f, 0.7f * b}, {-0.5f, 0.48f * b}, {-0.82f, 0.24f * b}, {-0.92f, 0.16f * b}};
  float tail[][2] = {{-0.92f, -0.16f}, {-1.28f, -0.42f + k.wag}, {-1.4f, k.wag}, {-1.28f, 0.42f + k.wag}, {-0.92f, 0.16f * b}};
  float dorsal[][2] = {{-0.1f, -0.69f}, {-0.25f, -0.9f + k.fl}, {-0.35f, -0.6f}, {-0.5f, -0.78f + k.fl}, {-0.62f, -0.42f}};
  float pect[][2] = {{0.05f, 0.3f}, {-0.3f, 0.52f + k.pf}, {-0.12f, 0.22f}};
  p.poly(tail, 5, k.F);
  p.poly(dorsal, 5, k.B);
  contour(p, up, 7, 1, -1, k.B, k.Bg);
  contour(p, lo, 7, 1, 1, k.B, k.Bg);
  p.poly(pect, 3, k.F);

  // gape and fangs
  float cu = 0.5f, cv = 0.1f + jaw * 0.4f;
  p.line(1.02f, -0.12f, cu, cv, k.B);
  p.line(cu, cv, 1.1f, 0.2f + jaw, k.B);
  for (int i = 0; i < 3; i++) {
    float a = 0.12f + 0.24f * i;
    float uu = 1.02f + (cu - 1.02f) * a, uv = -0.12f + (cv + 0.12f) * a;
    float lu = 1.1f + (cu - 1.1f) * a, lv = 0.2f + jaw + (cv - 0.2f - jaw) * a;
    p.line(uu, uv, uu + 0.03f, uv + 0.2f, pal::White.c);
    p.line(lu, lv, lu + 0.03f, lv - 0.2f, pal::White.c);
  }

  // rod and lure
  p.line(0.55f, -0.72f, 0.78f, -1.22f, k.F);
  p.line(0.78f, -1.22f, 1.16f, -1.0f + bob, k.F);
  int lx = p.X(1.16f), ly = p.Y(-1.0f + bob);
  int glow = ri(3 + sinf(k.t * 3) * 1.2f);
  p.cv.drawCircle(lx, ly, glow + 1, pal::Yellow.g);
  p.cv.fillCircle(lx, ly, 2, pal::Yellow.c);
  p.cv.drawPixel(lx, ly, pal::White.c);
  beady(p, 0.55f, -0.42f);
}

// Neon tetra: faint body, the bright blue stripe from eye to tail, red lower rear.
void drawTetra(M5Canvas &cv, float x, float y, float d, float fx, float wag) {
  float rx = 5 * fx;
  int ix = ri(x), iy = ri(y);
  cv.drawEllipse(ix, iy, ri(rx), 2, pal::Cyan.g);
  cv.drawLine(ri(x + d * rx * 0.55f), iy - 1, ri(x - d * rx * 0.85f), iy - 1, pal::Cyan.c);
  cv.drawLine(ri(x - d * rx * 0.05f), iy + 1, ri(x - d * rx * 0.95f), iy + 1, pal::Red.c);
  int bx = ri(x - d * rx), tx = ri(x - d * (rx + 3));
  cv.drawLine(bx, iy, tx, ri(y - 2 + wag), pal::Cyan.g);
  cv.drawLine(bx, iy, tx, ri(y + 2 + wag), pal::Cyan.g);
  cv.drawPixel(ri(x + d * (rx - 1.5f)), iy, pal::White.c);
}

void drawSchool(const Look &k, float d, float fx) {
  static const float off[4][2] = {{0, 0}, {-14, -8}, {-12, 9}, {-26, 1}};
  const Fish &f = k.f;
  for (int i = 0; i < 4; i++)
    drawTetra(k.p.cv, f.x + d * off[i][0] * fx, f.y + off[i][1] + sinf(f.phase * 0.5f + i) * 2, d, fx, sinf(f.phase + i) * 1.2f);
}

// Regal blue tang: oval body edged by long dark-blue dorsal/anal fins, the dark
// "palette" marking, yellow crescent tail and yellow pectoral.
void drawTang(const Look &k) {
  const Pen &p = k.p;
  uint16_t P = pal::Blue.c;
  float b = k.belly, top = 0.62f, bot = 0.62f * b, w = k.wag;
  float tail[][2] = {{-0.95f, -0.16f}, {-1.42f, -0.55f + w}, {-1.27f, w * 0.6f}, {-1.42f, 0.55f + w}, {-0.95f, 0.16f * b}};
  float dorsal[][2] = {{0.45f, -0.56f}, {0.05f, -0.84f + k.fl * 0.5f}, {-0.5f, -0.74f + k.fl}, {-0.86f, -0.24f}};
  float anal[][2] = {{0.05f, 0.98f * bot}, {-0.45f, 0.92f * bot + 0.18f - k.fl}, {-0.86f, 0.38f * bot}};
  p.poly(tail, 5, k.F);
  p.poly(dorsal, 4, P);
  p.poly(anal, 3, P);
  body(p, DISC, PROFILE_N, top, bot, k.B, k.Bg);
  float palette[][2] = {{0.45f, -0.22f}, {0.05f, -0.42f}, {-0.5f, -0.4f}, {-0.9f, -0.1f}};
  float loop[][2] = {{0.2f, -0.33f}, {0.02f, 0.06f}, {-0.36f, 0.12f}, {-0.55f, -0.08f}, {-0.5f, -0.4f}};
  p.poly(palette, 4, P);
  p.poly(loop, 5, P);
  p.pixel(-0.88f, 0.06f, k.F);  // caudal spine
  float pect[][2] = {{0.36f, 0.18f}, {0.08f, 0.38f + k.pf}, {0.22f, 0.33f}};
  p.poly(pect, 3, k.F);
  eye(p, 0.64f, -0.18f, 2);
  mouth(p, 1.0f, 0.03f, k.f.chomp, k.B);
}

// Shark: torpedo body, tall first dorsal + small second dorsal, long swept pectorals,
// five gill slits, underslung mouth, uneven forked tail (upper lobe longer).
void drawShark(const Look &k) {
  const Pen &p = k.p;
  float b = k.belly, top = 0.31f, bot = 0.27f * b, w = k.wag;
  float tail[][2] = {{-0.95f, -0.07f}, {-1.45f, -0.6f + w}, {-1.2f, -0.02f + w * 0.6f}, {-1.36f, 0.36f + w}, {-0.95f, 0.06f * b}};
  float dorsal[][2] = {{0.18f, -0.3f}, {-0.12f, -0.8f}, {-0.14f, -0.52f}, {-0.32f, -0.26f}};
  float dorsal2[][2] = {{-0.62f, -0.16f}, {-0.72f, -0.3f}, {-0.76f, -0.12f}};
  float pect[][2] = {{0.38f, 0.24f * b}, {0.0f, 0.66f + k.pf * 0.5f}, {0.1f, 0.38f}, {0.2f, 0.26f * b}};
  float pelvic[][2] = {{-0.45f, 0.2f * b}, {-0.56f, 0.36f}, {-0.62f, 0.16f * b}};
  p.poly(tail, 5, k.B);
  p.poly(dorsal, 4, k.B);
  p.poly(dorsal2, 3, k.B);
  p.poly(pect, 4, k.F);
  p.poly(pelvic, 3, k.F);
  body(p, TORPEDO, 7, top, bot, k.B, k.Bg);
  for (int i = 0; i < 5; i++) {
    float u = 0.6f - 0.1f * i;
    p.line(u, -0.13f, u - 0.02f, 0.12f, k.Fg);
  }
  p.line(0.84f, 0.13f, 0.62f, 0.17f, k.Bg);
  if (k.far) return;
  beady(p, 0.72f, -0.09f);
  mouth(p, 1.0f, 0.02f, k.f.chomp, k.B);
}

// Sea turtle: domed shell with hexagonal scutes, rim and plastron, beaked head,
// front flipper that rows in a loop and a small rear flipper.
void drawTurtle(const Look &k) {
  const Pen &p = k.p;
  float ang = k.f.phase * 0.7f, sa = sinf(ang), ca = cosf(ang);
  float front[][2] = {{0.62f, 0.16f}, {0.1f + 0.28f * sa, 0.62f - 0.22f * ca}, {0.4f, 0.2f}};
  float rear[][2] = {{-0.62f, 0.17f}, {-0.98f, 0.36f - 0.1f * sa}, {-0.85f, 0.1f}};
  float head[][2] = {{0.88f, -0.02f}, {1.15f, -0.09f}, {1.32f, -0.01f}, {1.37f, 0.1f}, {1.25f, 0.2f}, {0.9f, 0.18f}};
  p.poly(front, 3, k.F);
  p.poly(rear, 3, k.F);
  p.poly(head, 6, k.B);
  p.line(1.37f, 0.1f, 1.24f, 0.12f, k.Bg);
  if (!k.far) beady(p, 1.17f, 0.02f);

  static const float shell[][2] = {{0.95f, 0.06f}, {0.78f, -0.25f}, {0.45f, -0.48f}, {0.0f, -0.56f}, {-0.45f, -0.48f}, {-0.8f, -0.25f}, {-0.98f, 0.02f}};
  static const float rim[][2] = {{0.95f, 0.06f}, {0.5f, 0.21f}, {-0.3f, 0.21f}, {-0.98f, 0.02f}};
  static const float plastron[][2] = {{0.7f, 0.22f}, {0.35f, 0.33f}, {-0.4f, 0.31f}, {-0.68f, 0.2f}};
  static const float inner[][2] = {{0.62f, -0.05f}, {0.34f, -0.3f}, {0.0f, -0.36f}, {-0.34f, -0.3f}, {-0.62f, -0.05f}};
  contour(p, shell, 7, 1, -1, k.B, k.Bg);
  contour(p, rim, 4, 1, 1, k.B, k.Bg);
  p.poly(plastron, 4, k.Bg);
  p.poly(inner, 5, k.F);
  p.line(0.17f, -0.34f, 0.2f, -0.53f, k.F);    // vertebral scutes
  p.line(-0.17f, -0.34f, -0.2f, -0.53f, k.F);
  p.line(0.34f, -0.3f, 0.3f, 0.2f, k.F);       // costal scutes
  p.line(0.0f, -0.36f, 0.02f, 0.21f, k.F);
  p.line(-0.34f, -0.3f, -0.3f, 0.2f, k.F);
  if (!k.far) mouth(p, 1.37f, 0.1f, k.f.chomp, k.B);
}

// Manta ray: curved wings flapping with lagging tips, shoulder marks, curled cephalic
// fins at the head, eyes at their base, long whip tail.
void drawManta(const Look &k) {
  const Pen &p = k.p;
  float ph = k.f.phase * 0.5f, flap = sinf(ph) * 0.4f, lag = sinf(ph - 0.8f) * 0.4f;
  for (int side = -1; side <= 1; side += 2) {
    float sd = (float)side;
    float lead[][2] = {{0.55f, sd * 0.08f}, {0.32f, sd * (0.3f + flap * 0.6f)}, {-0.08f, sd * (0.5f + lag)}};
    float trail[][2] = {{-0.08f, sd * (0.5f + lag)}, {-0.28f, sd * (0.26f + lag * 0.4f)}, {-0.48f, sd * 0.06f}};
    float horn[][2] = {{0.55f, sd * 0.08f}, {0.76f, sd * 0.14f}, {0.8f, sd * 0.04f}};
    contour(p, lead, 3, 1, side, k.B, k.Bg);
    p.poly(trail, 3, k.B);
    p.line(0.22f, sd * 0.12f, 0.02f, sd * (0.28f + flap * 0.5f), k.Bg);
    p.poly(horn, 3, k.F);
    if (!k.far) beady(p, 0.44f, sd * 0.14f);
  }
  float pu = -0.48f, pv = 0;
  for (int i = 1; i <= 4; i++) {
    float u = -0.48f - 0.3f * i, v = sinf(k.f.phase - i * 0.7f) * 0.05f * i;
    p.line(pu, pv, u, v, k.F);
    pu = u; pv = v;
  }
  if (!k.far) mouth(p, 0.62f, 0, k.f.chomp, k.B);
}

}  // namespace

void drawFish(M5Canvas &cv, const Fish &f, float t) {
  const Species &c = speciesOf(f);
  float s = f.s * f.grow * f.zoom;
  float fx = clampf(fabsf(f.face), 0.2f, 1.0f);
  float d = f.face >= 0 ? 1 : -1;
  const Pen pen{cv, f.x, f.y, d * fx * s, s};
  const Look k{pen, f, c.body.c, c.body.g, c.fin.c, c.fin.g,
               1 + 0.2f * clampf(f.sat / f.appetite, 0, 1),
               sinf(f.phase) * 0.25f,
               sinf(f.phase * 0.9f + 1) * 0.06f,
               sinf(f.phase * 1.7f) * 0.08f,
               t,
               false};
  switch (c.draw) {
    case D_SCHOOL: drawSchool(k, d, fx); break;
    case D_DANIO: drawDanio(k); break;
    case D_ANGEL: drawAngel(k); break;
    case D_CLOWN: drawClown(k); break;
    case D_PUFFER: drawPuffer(k); break;
    case D_GOLD: drawGold(k); break;
    case D_ANGLER: drawAngler(k); break;
    case D_TANG: drawTang(k); break;
    case D_SHARK: drawShark(k); break;
    case D_TURTLE: drawTurtle(k); break;
    case D_MANTA: drawManta(k); break;
    default: drawBlue(k); break;
  }
}

void drawFarAnimal(M5Canvas &cv, const Fish &f, uint16_t c, uint16_t g, float t) {
  float d = f.face >= 0 ? 1 : -1;
  const Pen pen{cv, f.x, f.y, d * f.s, f.s};
  const Look k{pen, f, c, g, c, g, 1, sinf(f.phase) * 0.25f, sinf(f.phase * 0.9f + 1) * 0.06f, sinf(f.phase * 1.7f) * 0.08f, t, true};
  switch (speciesOf(f).draw) {
    case D_SHARK: drawShark(k); break;
    case D_TURTLE: drawTurtle(k); break;
    case D_MANTA: drawManta(k); break;
    default: break;  // only the big animals pass by far away
  }
}
