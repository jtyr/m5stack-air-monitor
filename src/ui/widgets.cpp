#include "widgets.h"

#include <math.h>
#include <stdio.h>

#include "../model/clock.h"
#include "../model/state.h"

namespace w {

void statusBar(Canvas& c, const char* title, int page, const char* right, uint32_t now) {
  char buf[24];
  if (title) {
    txt::draw(c, 9, 15, title, txt::MB, col::Text);
  } else {
    timeStr(buf, sizeof(buf));
    txt::draw(c, 9, 15, buf, txt::MB, col::Text);
  }

  if (page >= 0) {
    for (int i = 0; i < 5; i++) {
      c.fillCircle(W / 2 - 18 + i * 9, 10, 2, i == page ? col::Text : col::DotOff);
    }
  }

  if (right) {
    txt::draw(c, W - 9, 15, right, txt::S, col::Muted, txt::Right);
    return;
  }
  const State& s = g_state;
  if (s.lastScrapeMs) {
    ageStr(buf, sizeof(buf), now - s.lastScrapeMs);
  } else {
    snprintf(buf, sizeof(buf), "--");
  }
  int tw = txt::draw(c, W - 9, 15, buf, txt::S, col::Muted, txt::Right);
  uint8_t wc = s.wifiConnected ? col::Green : (s.portalActive ? col::Yellow : col::Red);
  wifiIcon(c, W - 9 - tw - 12, 16, wc, !s.wifiConnected && !s.portalActive);
}

void bottomBar(Canvas& c, const char* left, const char* mid, const char* right, bool midActive) {
  c.drawFastHLine(0, BOT, W, col::Line);
  int base = BOT + 13;
  txt::draw(c, W / 6, base, left, txt::S, col::Muted, txt::Center);
  txt::draw(c, W / 2, base, mid, txt::S, midActive ? col::Text : col::Muted, txt::Center);
  txt::draw(c, W * 5 / 6, base, right, txt::S, col::Muted, txt::Center);
}

void tile(Canvas& c, int x, int y, int w, int h, uint8_t outline) {
  c.fillRoundRect(x, y, w, h, 6, col::Tile);
  if (outline) {
    c.drawRoundRect(x, y, w, h, 6, outline);
    c.drawRoundRect(x + 1, y + 1, w - 2, h - 2, 5, outline);
  }
}

void face(Canvas& c, int cx, int cy, int r, Level level, uint8_t color) {
  for (int i = 0; i < 2; i++) c.drawCircle(cx, cy, r - i, color);
  int ex = r * 33 / 100, ey = r * 22 / 100;
  int er = r >= 20 ? 2 : 1;
  c.fillCircle(cx - ex, cy - ey, er, color);
  c.fillCircle(cx + ex, cy - ey, er, color);
  int mr = r * 50 / 100;
  switch (level) {
    case Level::Good:
      c.fillArc(cx, cy, mr, mr - 2, 25, 155, color);
      break;
    case Level::Moderate:
      c.fillArc(cx, cy - r / 6, mr + 2, mr, 55, 125, color);
      break;
    case Level::Poor:
      c.fillRect(cx - r * 36 / 100, cy + r * 36 / 100, r * 72 / 100, 2, color);
      break;
    case Level::Bad:
      c.fillArc(cx, cy + r * 80 / 100, mr, mr - 2, 225, 315, color);
      break;
    case Level::Severe:
      c.fillArc(cx, cy + r * 85 / 100, mr, mr - 2, 210, 330, color);
      c.drawLine(cx - ex - 3, cy - ey - 5, cx - ex + 3, cy - ey - 2, color);
      c.drawLine(cx + ex + 3, cy - ey - 5, cx + ex - 3, cy - ey - 2, color);
      break;
    default:
      for (int i = -1; i <= 1; i++) c.fillCircle(cx + i * r / 4, cy + r * 40 / 100, er, color);
      break;
  }
}

void wifiIcon(Canvas& c, int cx, int base, uint8_t color, bool crossed) {
  int cy = base - 1;
  c.fillCircle(cx, cy, 1, color);
  c.fillArc(cx, cy, 5, 4, 225, 315, color);
  c.fillArc(cx, cy, 9, 8, 225, 315, color);
  if (crossed) {
    c.drawLine(cx - 6, cy - 9, cx + 5, cy, color);
    c.drawLine(cx - 5, cy - 9, cx + 6, cy, color);
  }
}

void levelBar(Canvas& c, int x, int y, int w, int h, float frac, uint8_t color) {
  c.fillRoundRect(x, y, w, h, h / 2, col::Line);
  if (isnan(frac) || frac <= 0) return;
  if (frac > 1) frac = 1;
  int fw = (int)(w * frac);
  if (fw < h) fw = h;
  c.fillRoundRect(x, y, fw, h, h / 2, color);
}

void scale5(Canvas& c, int x, int y, int w, int h, Level current) {
  int gap = 3;
  int sw = (w - 4 * gap) / 5;
  for (int i = 0; i < 5; i++) {
    Level l = (Level)(i + 1);
    int sx = x + i * (sw + gap);
    bool on = current != Level::None && l <= current;
    c.fillRoundRect(sx, y, sw, h, h / 2, on ? levelColor(l) : levelDimColor(l));
    if (l == current) c.drawRoundRect(sx - 1, y - 1, sw + 2, h + 2, h / 2 + 1, col::White);
  }
}

int valueWidth(Canvas& c, const char* num, txt::Font f, const char* unit, txt::Font unitFont) {
  int wv = txt::width(c, f, num);
  if (unit && *unit) wv += 3 + txt::width(c, unitFont, unit);
  return wv;
}

int value(Canvas& c, int x, int base, const char* num, txt::Font f, uint8_t color, const char* unit,
          txt::Font unitFont) {
  int wv = txt::draw(c, x, base, num, f, color);
  if (unit && *unit) wv += 3 + txt::draw(c, x + wv + 3, base, unit, unitFont, col::Muted);
  return wv;
}

void fmt(char* buf, size_t len, const char* format, float v) {
  if (isnan(v)) {
    snprintf(buf, len, "--");
  } else {
    snprintf(buf, len, format, v);
  }
}

void timeStr(char* buf, size_t len) {
  struct tm t;
  if (clk::localTime(t)) {
    snprintf(buf, len, "%02d:%02d", t.tm_hour, t.tm_min);
  } else {
    snprintf(buf, len, "--:--");
  }
}

void ageStr(char* buf, size_t len, uint32_t ms) {
  uint32_t s = ms / 1000;
  if (s < 60) {
    snprintf(buf, len, "%lus", (unsigned long)s);
  } else if (s < 3600) {
    snprintf(buf, len, "%lum", (unsigned long)(s / 60));
  } else if (s < 86400) {
    snprintf(buf, len, "%luh", (unsigned long)(s / 3600));
  } else {
    snprintf(buf, len, "%lud", (unsigned long)(s / 86400));
  }
}

void toast(Canvas& c, const char* msg) {
  int bw = 280, bh = 56;
  int x = (W - bw) / 2, y = (H - bh) / 2;
  c.fillRoundRect(x, y, bw, bh, 10, col::Tile);
  c.drawRoundRect(x, y, bw, bh, 10, col::Muted);
  txt::drawFit(c, W / 2, y + bh / 2 + 5, bw - 20, msg, txt::M, col::Text, txt::Center);
}

}  // namespace w
