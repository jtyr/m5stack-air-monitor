#include <math.h>
#include <stdio.h>

#include "../../model/state.h"
#include "../screens.h"

namespace ui {

void drawGasClimate(Canvas& c, uint32_t now) {
  const State& s = g_state;
  char clock[8], num[16];
  w::timeStr(clock, sizeof(clock));
  w::statusBar(c, "Gas & climate", 2, clock, now);

  int tw = (w::CW - w::GAP) / 2, th = 64, y = w::TOP + 3;

  // CO2 with the five-colour scale.
  Level lc = levelCo2(s.co2);
  int x = w::MX;
  w::tile(c, x, y, tw, th, lc >= Level::Moderate ? levelColor(lc) : 0);
  txt::draw(c, x + 8, y + 15, "CO₂ · SCD41", txt::S, col::Muted);
  w::fmt(num, sizeof(num), "%.0f", s.co2);
  w::value(c, x + 8, y + 42, num, txt::XL, isnan(s.co2) ? col::Muted : levelColor(lc), "ppm");
  w::scale5(c, x + 8, y + 52, tw - 16, 4, lc);

  // BME688 IAQ with the BSEC accuracy.
  x = w::MX + tw + w::GAP;
  bool ok = s.iaqReliable();
  Level li = levelIaq(s.iaq);
  w::tile(c, x, y, tw, th);
  txt::draw(c, x + 8, y + 15, "Gas IAQ · BME688", txt::S, col::Muted);
  w::fmt(num, sizeof(num), "%.0f", s.iaq);
  w::value(c, x + 8, y + 42, num, txt::XL, ok ? levelColor(li) : col::Muted, iaqWord(s.iaq));
  int acc = s.iaqAccuracy < 0 ? 0 : s.iaqAccuracy;
  for (int i = 0; i < 3; i++) {
    c.fillCircle(x + 12 + i * 10, y + 54, 3, i < acc ? col::Blue : col::Grid);
  }
  static const char* accWords[] = {"warming up", "calibrating", "calibrating", "calibrated"};
  const char* aw = s.iaqAccuracy < 0 ? "no data" : accWords[acc];
  txt::draw(c, x + 42, y + 58, aw, txt::S, col::Muted);

  // Estimated CO2, VOC and pressure.
  int sw = (w::CW - 2 * w::GAP) / 3, sh = 38, sy = y + th + 5;
  struct Small {
    const char* label;
    float v;
    const char* format;
    const char* unit;
    uint8_t color;
  } smalls[] = {
      {"eCO₂ (gas)", s.eco2, "%.0f", "ppm", (uint8_t)(ok ? levelColor(levelCo2(s.eco2)) : col::Muted)},
      {"VOC", s.voc, s.voc < 10 ? "%.1f" : "%.0f", "ppm", (uint8_t)(ok ? levelColor(li) : col::Muted)},
      {"Pressure", s.seaLevelPressureHpa(), "%.0f", "hPa", col::Text},
  };
  for (int i = 0; i < 3; i++) {
    int sx = w::MX + i * (sw + w::GAP);
    const Small& it = smalls[i];
    w::tile(c, sx, sy, sw, sh);
    txt::draw(c, sx + 8, sy + 14, it.label, txt::S, col::Muted);
    w::fmt(num, sizeof(num), it.format, it.v);
    w::value(c, sx + 8, sy + 33, num, txt::L, isnan(it.v) ? col::Muted : it.color,
             isnan(it.v) ? "" : it.unit);
  }

  // Temperature and humidity from all three sensors.
  int ty = sy + sh + 5, rh = 19;
  c.fillRoundRect(w::MX, ty, w::CW, rh * 4, 6, col::Tile);
  int cTemp = w::MX + 170, cHum = w::MX + 238, cRole = w::W - w::MX - 8;
  int base = ty + 14;
  txt::draw(c, w::MX + 8, base, "Sensor", txt::S, col::Muted);
  txt::draw(c, cTemp, base, "Temp", txt::S, col::Muted, txt::Right);
  txt::draw(c, cHum, base, "Hum.", txt::S, col::Muted, txt::Right);
  txt::draw(c, cRole, base, "Role", txt::S, col::Muted, txt::Right);

  SensorId main = s.climateSource();
  struct Row {
    SensorId id;
    float t, h;
    const char* role;
  } rows[] = {
      {SensorId::SCD41, s.tempScd, s.humScd, "backup"},
      {SensorId::BME688, s.tempBme, s.humBme, "backup"},
      {SensorId::SHT30, s.tempSht, s.humSht, "inside"},
  };
  for (int i = 0; i < 3; i++) {
    const Row& r = rows[i];
    int ry = ty + rh * (i + 1);
    c.drawFastHLine(w::MX + 6, ry, w::CW - 12, col::Line);
    int b = ry + 15;
    bool isMain = r.id == main;
    bool colored = r.id != SensorId::SHT30 || isMain;
    txt::draw(c, w::MX + 8, b, sensorName(r.id), txt::MB, col::Text);
    char t[12], h[12];
    if (isnan(r.t)) {
      snprintf(t, sizeof(t), "--");
    } else {
      snprintf(t, sizeof(t), "%.1f°", r.t);
    }
    if (isnan(r.h)) {
      snprintf(h, sizeof(h), "--");
    } else {
      snprintf(h, sizeof(h), "%.0f%%", r.h);
    }
    txt::draw(c, cTemp, b, t, txt::MB, colored ? levelColor(levelTemp(r.t)) : col::Muted, txt::Right);
    txt::draw(c, cHum, b, h, txt::MB, colored ? levelColor(levelHum(r.h)) : col::Muted, txt::Right);
    txt::draw(c, cRole, b, isMain ? "main" : r.role, txt::S, isMain ? col::Text : col::Muted, txt::Right);
  }

  w::bottomBar(c, "‹ Prev", "Hold: Settings", "Next ›", false);
}

}  // namespace ui
