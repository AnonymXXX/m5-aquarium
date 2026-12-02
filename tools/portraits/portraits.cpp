// Draws one portrait per tank species with the firmware's own line art (fish_draw.cpp), for
// the phone's fish archive page: tools/portraits/run.sh writes web/img/fish/<name>.png.
// Each portrait is drawn at screen resolution and scaled up with hard pixel edges, so it looks
// like the fish on the CoreS3.
#include <M5Unified.h>
#include "fish.h"
#include "fish_draw.h"
#include "trace.h"

uint32_t sim::nowMs = 1000;
uint32_t sim::random32() { return 12345; }
bool trace::on = false;
M5Stub M5;

int main(int argc, char **argv) {
  const char *dir = argc > 1 ? argv[1] : ".";
  const int scale = 4;
  for (int sp = 0; sp < SPECIES_N; sp++) {
    if (SPECIES[sp].home == HK_NONE) continue;  // the big animals only pass by far away
    static M5Canvas cv;
    memset(cv.px, 0, sizeof(cv.px));
    Fish f = {};
    f.on = true; f.sp = sp; f.state = 1;
    f.x = M5Canvas::W / 2.0f; f.y = M5Canvas::H / 2.0f;
    f.s = SPECIES[sp].s; f.grow = 1; f.zoom = 1.7f;
    f.face = 1; f.phase = 1.2f; f.appetite = 3; f.home = 0;
    drawFish(cv, f, 1.0f);

    char path[512];
    snprintf(path, sizeof(path), "%s/%s.ppm", dir, SPECIES[sp].name);
    FILE *fp = fopen(path, "wb");
    if (!fp) { perror(path); return 1; }
    fprintf(fp, "P6 %d %d 255\n", M5Canvas::W * scale, M5Canvas::H * scale);
    for (int y = 0; y < M5Canvas::H * scale; y++)
      for (int x = 0; x < M5Canvas::W * scale; x++) {
        uint16_t c = cv.px[(y / scale) * M5Canvas::W + x / scale];
        uint8_t rgb[3] = {(uint8_t)(((c >> 11) & 31) * 255 / 31), (uint8_t)(((c >> 5) & 63) * 255 / 63),
                          (uint8_t)((c & 31) * 255 / 31)};
        fwrite(rgb, 1, 3, fp);
      }
    fclose(fp);
    printf("%s\n", path);
  }
  return 0;
}
