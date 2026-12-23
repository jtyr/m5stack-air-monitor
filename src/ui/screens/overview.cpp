#include <stdio.h>

#include "../../model/state.h"
#include "../screens.h"

namespace ui {

static void drawTile(Canvas& c, int x, int y, int tw, int th, Metric m, bool worst, Level worstLevel) {
  const State& s = g_state;
  float v = metricValue(s, m);
  Level l = levelFor(m, v);
  if (m == Metric::Pressure) {
    // Not an air quality level: colour it by the band, like the web page.
    const Band* b;
    int n = bandsFor(m, &b);
    for (int i = 0; i < n; i++) {
      if (i == n - 1 || v < b[i].hi) {
        l = b[i].level;
        break;
      }
    }
  }
  uint8_t color = isnan(v) ? col::Muted : levelColor(l);

  w::tile(c, x, y, tw, th, worst ? levelColor(worstLevel) : 0);
  txt::draw(c, x + 8, y + 15, metricName(m), txt::S, col::Muted);
  char num[12];
  w::fmt(num, sizeof(num), metricFormat(m), v);
  const char* unit = isnan(v) ? "" : metricUnit(m);
  // Decide on the widest number with the same digit count, so that the unit
  // does not come and go as the digits change.
  char widest[sizeof(num)];
  for (size_t i = 0; i < sizeof(num); i++) widest[i] = (num[i] >= '0' && num[i] <= '9') ? '8' : num[i];
  txt::Font uf = txt::S;
  if (w::valueWidth(c, widest, txt::L, unit, uf) > tw - 14) uf = txt::XS;
  if (w::valueWidth(c, widest, txt::L, unit, uf) > tw - 14) unit = "";
  w::value(c, x + 8, y + th - 9, num, txt::L, color, unit, uf);
}

void drawOverview(Canvas& c, uint32_t now) {
  const State& s = g_state;
  Assessment a = assess(s);

  w::statusBar(c, nullptr, 0, nullptr, now);

  // Banner coloured by the worst value.
  int bx = w::MX, by = w::TOP, bw = w::CW, bh = 75;
  uint8_t bg = a.level == Level::None ? col::Grid : levelColor(a.level);
  uint8_t fg = a.level == Level::None ? col::Text : col::Dark;
  c.fillRoundRect(bx, by, bw, bh, 8, bg);
  w::face(c, bx + 36, by + bh / 2, 24, a.level, fg);
  int tx = bx + 72, tmax = bx + bw - 10 - tx;
  txt::draw(c, tx, by + 18, "Air quality", txt::S, fg);
  txt::drawFit(c, tx, by + 48, tmax, a.word, txt::XL, fg);
  txt::drawFit(c, tx, by + 67, tmax, a.hint, txt::M, fg);

  // Six tiles.
  static const Metric tiles[] = {Metric::PM25, Metric::CO2,  Metric::IAQ,
                                 Metric::Temp, Metric::Hum, Metric::Pressure};
  int top = by + bh + 6;
  int th = (w::BOT - 5 - top - w::GAP) / 2;
  int tw = (w::CW - 2 * w::GAP) / 3;
  for (int i = 0; i < 6; i++) {
    int x = w::MX + (i % 3) * (tw + w::GAP);
    int y = top + (i / 3) * (th + w::GAP);
    bool worst = a.level > Level::Good && tiles[i] == a.worst;
    drawTile(c, x, y, tw, th, tiles[i], worst, a.level);
  }

  w::bottomBar(c, "‹ Prev", "Hold: Settings", "Next ›", false);
}

}  // namespace ui
