#include "stats.h"
#include <esp_heap_caps.h>
#include <esp_system.h>

void Stats::begin() { resetReason_ = (int)esp_reset_reason(); }

void Stats::frame(bool overlap) {
  frames_++;
  if (overlap) overlapFrames_++;
}

void Stats::print(uint32_t now, const StatsSnapshot &s) {
  Serial.printf("[aquarium] fps=%.1f acc=%.2f,%.2f,%.2f tilt=%.0f jarA=%.0f jar=%d food=%d full=%d/%d ext=%d%d%d far=%d ps=%d/%d near=%d phone=%d msgs=%d res=%d/%d age=%.2fd%s ovl=%d%% heap=%u min=%u blk=%u rst=%d up=%lus conn=%d/%d\n",
                frames_ * 1000.0f / (now - lastLog_), s.accX, s.accY, s.accZ, s.tiltDeg, s.jarAngle, s.jarStock, s.food,
                s.fullFish, s.aliveFish, s.jellyState, s.horseState, s.crabState, (int)s.far, s.psRaw, s.psBase, (int)s.near, (int)s.phone, s.bleMsgs,
                s.resInView, s.residents, s.ageDays, s.clockReal ? "" : "*",
                (int)(overlapFrames_ * 100 / (frames_ ? frames_ : 1)),
                heap_caps_get_free_size(MALLOC_CAP_INTERNAL), heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL),
                heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL),
                resetReason_, (unsigned long)(now / 1000), s.bleConnects, s.bleDisconnects);
  frames_ = 0; overlapFrames_ = 0; lastLog_ = now;
}
