// Drawing functions of the individual screens.
#pragma once

#include "view.h"
#include "widgets.h"

namespace ui {

void drawOverview(Canvas& c, uint32_t now);
void drawParticulates(Canvas& c, uint32_t now);
void drawGasClimate(Canvas& c, uint32_t now);
void drawTrends(Canvas& c, uint32_t now);
void drawSystem(Canvas& c, uint32_t now);
void drawSettings(Canvas& c, uint32_t now);
void drawPortal(Canvas& c, uint32_t now);

}  // namespace ui
