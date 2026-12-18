#include <math.h>
#include <stdio.h>
#include <time.h>

#include "../../model/clock.h"
#include "../../model/history.h"
#include "../../model/state.h"
#include "../screens.h"

namespace ui {

// Default visible range per metric; extended when the data goes beyond it.
static void defaultRange(Metric m, float& lo, float& hi) {
  switch (m) {
    case Metric::PM25: lo = 0; hi = 60; break;
    case Metric::CO2: lo = 400; hi = 1600; break;
    case Metric::IAQ: lo = 0; hi = 200; break;
    case Metric::Temp: lo = 15; hi = 30; break;
    case Metric::Hum: lo = 20; hi = 80; break;
    default: lo = NAN; hi = NAN; break;
  }
}

static uint8_t valueColor(Metric m, float v) {
  if (isnan(v)) return col::Muted;
  return m == Metric::Pressure ? col::Text : levelColor(levelFor(m, v));
}

void drawTrends(Canvas& c, uint32_t now) {
  const State& s = g_state;
  const History& h = g_history;
  Metric m = g_view.trend;
  char buf[32], num[16];
  w::timeStr(buf, sizeof(buf));
  w::statusBar(c, "Trends", 3, buf, now);

  // Title and current value.
  int hb = w::TOP + 22;
  float cur = metricValue(s, m);
  if (m == Metric::IAQ && !s.iaqReliable()) cur = NAN;
  w::fmt(num, sizeof(num), metricFormat(m), cur);
  snprintf(buf, sizeof(buf), "%s now", metricUnit(m));
  int uw = txt::draw(c, w::W - 9, hb, buf, txt::S, col::Muted, txt::Right);
  int nw = txt::draw(c, w::W - 9 - uw - 4, hb, num, txt::L, valueColor(m, cur), txt::Right);
  int room = w::W - 9 - uw - 4 - nw - 10 - 9;
  const char* suffix = " · last 24 h";
  int tw = txt::width(c, txt::L, metricName(m));
  if (tw + txt::width(c, txt::S, suffix) <= room) {
    txt::draw(c, 9, hb, metricName(m), txt::L, col::Text);
    txt::draw(c, 9 + tw + 2, hb, suffix, txt::S, col::Muted);
  } else {
    txt::drawFit(c, 9, hb, room, metricName(m), txt::L, col::Text);
  }

  // Chart area.
  int cx = w::MX, cy = hb + 7, cw = w::CW, ch = 109;
  History::Stats st = h.stats(m);
  float lo, hi;
  defaultRange(m, lo, hi);
  if (st.valid) {
    if (isnan(lo) || st.min < lo) lo = st.min;
    if (isnan(hi) || st.max > hi) hi = st.max;
  }
  if (isnan(lo)) {  // pressure without data
    lo = 990;
    hi = 1030;
  }
  float pad = (hi - lo) * 0.06f;
  if (pad < 0.5f) pad = 0.5f;
  if (m == Metric::Pressure || m == Metric::Temp || (st.valid && st.min < lo + pad)) lo -= pad;
  hi += pad;
  auto yOf = [&](float v) { return cy + ch - 1 - (int)((v - lo) / (hi - lo) * (ch - 1)); };

  c.fillRect(cx, cy, cw, ch, col::Black);
  const Band* bands;
  int nb = bandsFor(m, &bands);
  for (int i = 0; i < nb; i++) {
    float b0 = bands[i].lo < lo ? lo : bands[i].lo;
    float b1 = bands[i].hi > hi ? hi : bands[i].hi;
    if (b1 <= b0) continue;
    int y0 = yOf(b1), y1 = yOf(b0);
    c.fillRect(cx, y0, cw, y1 - y0 + 1, levelDimColor(bands[i].level));
  }
  for (int i = 0; i < nb; i++) {
    float t = bands[i].lo;
    if (isinf(t) || t <= lo || t >= hi) continue;
    int y = yOf(t);
    for (int x = cx; x < cx + cw; x += 6) c.drawFastHLine(x, y, 3, col::Grid);
    snprintf(num, sizeof(num), "%g", t);
    txt::draw(c, cx + 3, y - 2, num, txt::XS, col::Muted);
  }
  if (nb == 0) {  // pressure: plain min/max grid
    for (float t : {lo + pad, hi - pad}) {
      int y = yOf(t);
      for (int x = cx; x < cx + cw; x += 6) c.drawFastHLine(x, y, 3, col::Grid);
      snprintf(num, sizeof(num), "%.0f", t);
      txt::draw(c, cx + 3, y - 2, num, txt::XS, col::Muted);
    }
  }

  // Data line: newest minute at the right edge, 24 h across the width.
  int n = h.count();
  int prevX = -1, prevY = 0, lastY = -1;
  for (int px = 0; px < cw; px++) {
    int i0 = px * History::N / cw, i1 = (px + 1) * History::N / cw;
    float sum = 0;
    int cnt = 0;
    for (int i = i0; i < i1; i++) {
      int idx = i - (History::N - n);
      if (idx < 0) continue;
      float v = h.at(m, idx);
      if (isnan(v)) continue;
      sum += v;
      cnt++;
    }
    if (!cnt) {
      prevX = -1;
      continue;
    }
    int y = yOf(sum / cnt);
    if (prevX >= 0) {
      c.drawLine(cx + prevX, prevY, cx + px, y, col::Text);
      c.drawLine(cx + prevX, prevY + 1, cx + px, y + 1, col::Text);
    } else {
      c.fillRect(cx + px, y, 1, 2, col::Text);
    }
    prevX = px;
    prevY = y;
    lastY = y;
  }
  if (n == 0) {
    txt::draw(c, cx + cw / 2, cy + ch / 2 + 5, "Collecting data…", txt::M, col::Muted, txt::Center);
  } else if (lastY >= 0 && prevX == cw - 1) {
    c.fillCircle(cx + cw - 4, lastY, 4, col::Black);
    c.fillCircle(cx + cw - 4, lastY, 3, valueColor(m, cur));
  }

  // Time axis.
  int ab = cy + ch + 13;
  struct tm t;
  bool synced = clk::localTime(t);
  time_t nowT = time(nullptr);
  for (int i = 0; i < 5; i++) {
    int x = cx + i * cw / 4;
    txt::Align al = i == 0 ? txt::Left : (i == 4 ? txt::Right : txt::Center);
    if (i == 4) {
      snprintf(buf, sizeof(buf), "now");
    } else if (synced) {
      time_t at = nowT - (time_t)(24 - i * 6) * 3600;
      struct tm lt;
      localtime_r(&at, &lt);
      snprintf(buf, sizeof(buf), "%02d:%02d", lt.tm_hour, lt.tm_min);
    } else {
      snprintf(buf, sizeof(buf), "-%dh", 24 - i * 6);
    }
    txt::draw(c, x, ab, buf, txt::S, col::Muted, al);
  }

  // Min, avg, max.
  int sw = (w::CW - 2 * w::GAP) / 3, sy = ab + 6, sh = 24;
  const char* labels[] = {"min", "avg", "max"};
  float vals[] = {st.min, st.avg, st.max};
  for (int i = 0; i < 3; i++) {
    int x = w::MX + i * (sw + w::GAP);
    w::tile(c, x, sy, sw, sh);
    txt::draw(c, x + 8, sy + 16, labels[i], txt::S, col::Muted);
    float v = st.valid ? vals[i] : NAN;
    w::fmt(num, sizeof(num), metricFormat(m), v);
    txt::draw(c, x + sw - 8, sy + 18, num, txt::L, valueColor(m, v), txt::Right);
  }

  snprintf(buf, sizeof(buf), "Metric: %s", m == Metric::Temp ? "Temp." : metricName(m));
  w::bottomBar(c, "‹ Prev", buf, "Next ›", true);
}

}  // namespace ui
