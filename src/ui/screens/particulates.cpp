#include <math.h>
#include <stdio.h>

#include "../../model/state.h"
#include "../screens.h"

namespace ui {

void drawParticulates(Canvas& c, uint32_t now) {
  const State& s = g_state;
  int std = g_view.pmAtm ? (int)PmStd::ATM : (int)PmStd::CF1;
  bool asleep = s.sensor(SensorId::PMSA003).health == Health::Sleeping;
  w::statusBar(c, "Particulates", 1, asleep ? "Sleeping" : (g_view.pmAtm ? "Atmospheric" : "Standard"),
               now);

  // PM1.0, PM2.5 and PM10 with level bars.
  static const char* names[] = {"PM1.0", "PM2.5", "PM10"};
  static const float barMax[] = {125, 125, 354};
  int tw = (w::CW - 2 * w::GAP) / 3, th = 60, y = w::TOP + 5;
  for (int i = 0; i < 3; i++) {
    int x = w::MX + i * (tw + w::GAP);
    float v = s.pm[std][i];
    Level l = i == 2 ? levelPm10(v) : levelPm25(v);
    uint8_t color = levelColor(l);
    w::tile(c, x, y, tw, th);
    txt::draw(c, x + 8, y + 15, names[i], txt::S, col::Muted);
    txt::draw(c, x + tw - 7, y + 15, "µg/m³", txt::XS, col::Muted, txt::Right);
    char num[12];
    w::fmt(num, sizeof(num), "%.0f", v);
    txt::draw(c, x + 8, y + 44, num, txt::XL, isnan(v) ? col::Muted : color);
    w::levelBar(c, x + 8, y + 50, tw - 16, 4, isnan(v) ? 0 : v / barMax[i], color);
  }

  // Particle counts by size on a log scale.
  int hy = y + th + 16;
  txt::draw(c, 9, hy, "Particles per 0.1 L, by size", txt::S, col::Muted);
  txt::draw(c, w::W - 9, hy, "log scale", txt::S, col::Muted, txt::Right);

  static const char* sizes[] = {"0.3µm", "0.5µm", "1µm", "2.5µm", "5µm", "10µm"};
  float maxv = 1000;
  for (float v : s.particles)
    if (!isnan(v) && v > maxv) maxv = v;
  int cw = (w::CW - 5 * w::GAP) / 6;
  int labelBase = w::BOT - 5;
  int barBottom = labelBase - 14;
  int barMaxH = barBottom - (hy + 8 + 15);
  for (int i = 0; i < 6; i++) {
    int x = w::MX + i * (cw + w::GAP);
    float v = s.particles[i];
    int bh = 0;
    if (!isnan(v) && v > 0) {
      bh = (int)(barMaxH * log10f(1 + v) / log10f(1 + maxv));
      if (bh < 2) bh = 2;
    }
    if (bh > 0) {
      c.fillRoundRect(x, barBottom - bh, cw, bh, bh >= 6 ? 3 : 0, col::Blue);
      if (bh >= 6) c.fillRect(x, barBottom - 3, cw, 3, col::Blue);
    }
    c.drawFastHLine(x, barBottom, cw, col::Line);
    char num[12];
    if (isnan(v)) {
      snprintf(num, sizeof(num), "--");
    } else if (v >= 10000) {
      snprintf(num, sizeof(num), "%.0fk", v / 1000);
    } else {
      snprintf(num, sizeof(num), "%.0f", v);
    }
    txt::draw(c, x + cw / 2, barBottom - bh - 4, num, txt::MB, col::Text, txt::Center);
    txt::draw(c, x + cw / 2, labelBase, sizes[i], txt::S, col::Muted, txt::Center);
  }

  w::bottomBar(c, "‹ Prev", "Std / Atm", "Next ›", true);
}

}  // namespace ui
