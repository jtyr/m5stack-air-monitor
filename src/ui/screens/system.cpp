#include <stdio.h>

#include "../../model/state.h"
#include "../screens.h"

#ifndef FW_VERSION
#include "../../config.h"
#endif

namespace ui {

static uint8_t healthColor(Health h) {
  switch (h) {
    case Health::Ok: return col::Green;
    case Health::Calibrating:
    case Health::Warming: return col::Blue;
    case Health::Sleeping: return col::Muted;
    default: return col::Red;
  }
}

void drawSystem(Canvas& c, uint32_t now) {
  const State& s = g_state;
  char buf[48], val[64];
  w::timeStr(buf, sizeof(buf));
  w::statusBar(c, "System", 4, buf, now);

  int ty = w::TOP + 3, rh = 18, rows = 7;
  c.fillRoundRect(w::MX, ty, w::CW, rh * rows, 6, col::Tile);
  int lx = w::MX + 8, vx = w::MX + 100;
  auto row = [&](int i, const char* label) {
    if (i) c.drawFastHLine(w::MX + 6, ty + i * rh, w::CW - 12, col::Line);
    txt::draw(c, lx, ty + i * rh + 13, label, txt::S, col::Muted);
    return ty + i * rh + 13;
  };

  int b = row(0, "WiFi");
  if (s.wifiConnected) {
    int x = vx + txt::draw(c, vx, b, s.ssid, txt::S, col::Text);
    snprintf(val, sizeof(val), " · %d dBm", s.rssi);
    uint8_t rc = s.rssi > -60 ? col::Green : s.rssi > -70 ? col::Yellow : s.rssi > -80 ? col::Orange : col::Red;
    txt::draw(c, x, b, val, txt::S, rc);
  } else if (s.portalActive) {
    txt::draw(c, vx, b, "setup portal running", txt::S, col::Yellow);
  } else {
    txt::draw(c, vx, b, "not connected", txt::S, col::Red);
  }

  b = row(1, "IP address");
  txt::draw(c, vx, b, s.ip[0] ? s.ip : "--", txt::S, col::Text);

  b = row(2, "Host");
  snprintf(val, sizeof(val), "%s.local", s.host);
  txt::draw(c, vx, b, s.host[0] ? val : "--", txt::S, col::Text);

  b = row(3, "Metrics");
  int x = vx + txt::draw(c, vx, b, "/metrics · ", txt::S, col::Text);
  if (s.lastScrapeMs) {
    uint32_t age = now - s.lastScrapeMs;
    w::ageStr(buf, sizeof(buf), age);
    snprintf(val, sizeof(val), "scraped %s ago", buf);
    uint8_t sc = age < 120000 ? col::Green : age < 600000 ? col::Yellow : col::Red;
    txt::draw(c, x, b, val, txt::S, sc);
  } else {
    txt::draw(c, x, b, "never scraped", txt::S, col::Muted);
  }

  b = row(4, "Firmware");
  snprintf(val, sizeof(val), "v%s%s", FW_VERSION, s.wifiConnected ? " · OTA ready" : "");
  txt::draw(c, vx, b, val, txt::S, col::Text);

  b = row(5, "Uptime");
  uint32_t up = now / 1000;
  snprintf(val, sizeof(val), "%lu d %02lu h %02lu m", (unsigned long)(up / 86400),
           (unsigned long)(up / 3600 % 24), (unsigned long)(up / 60 % 60));
  txt::draw(c, vx, b, val, txt::S, col::Text);

  b = row(6, "Memory");
  snprintf(val, sizeof(val), "%lu KB (min %lu KB)", (unsigned long)(s.heapFree / 1024),
           (unsigned long)(s.heapMinFree / 1024));
  txt::draw(c, vx, b, val, txt::S, col::Text);

  // Sensor health.
  int sy = ty + rh * rows + 15;
  txt::draw(c, 9, sy, "Sensors", txt::S, col::Muted);
  int tw = (w::CW - w::GAP) / 2, th = 20;
  for (int i = 0; i < (int)SensorId::COUNT; i++) {
    int tx = w::MX + (i % 2) * (tw + w::GAP);
    int y = sy + 5 + (i / 2) * (th + 4);
    Health hl = s.sensors[i].health;
    w::tile(c, tx, y, tw, th);
    c.fillCircle(tx + 11, y + th / 2, 3, healthColor(hl));
    int nw = txt::draw(c, tx + 20, y + 14, sensorName((SensorId)i), txt::S, col::Text);
    txt::drawFit(c, tx + tw - 8, y + 14, tw - 36 - nw, healthName(hl), txt::S, col::Muted, txt::Right);
  }

  w::bottomBar(c, "‹ Prev", "Hold: Settings", "Next ›", false);
}

}  // namespace ui
