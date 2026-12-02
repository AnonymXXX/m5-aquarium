// Neon line art for every fish species.
#pragma once
#include <M5Unified.h>

struct Fish;

void drawFish(M5Canvas &cv, const Fish &f, float t);
// A big animal far away (far.h): the same drawing in one dim colour, without the bright
// eyes and mouth.
void drawFarAnimal(M5Canvas &cv, const Fish &f, uint16_t c, uint16_t g, float t);
