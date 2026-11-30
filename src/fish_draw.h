// Neon line art for every fish species.
#pragma once
#include <M5Unified.h>

struct Fish;

void drawFish(M5Canvas &cv, const Fish &f, float t);
