#include <stdio.h>

#include "../../model/state.h"
#include "../screens.h"

namespace ui {

void drawSettings(Canvas& c, uint32_t now) {
  const View& v = g_view;
  char buf[40], val[40];
  w::timeStr(buf, sizeof(buf));
  w::statusBar(c, "Settings", -1, buf, now);

  int y0 = w::TOP + 2, rh = 19;
  for (int r = 0; r < 10 && v.scroll + r < SETTING_COUNT; r++) {
    int i = v.scroll + r;
    SettingItem item = (SettingItem)i;
    int y = y0 + r * rh;
    bool sel = i == v.sel;
    settingValue(g_settings, item, val, sizeof(val));
    if (sel && v.editing) {
      snprintf(buf, sizeof(buf), "‹ %s ›", val);
    } else if (sel && v.confirming) {
      snprintf(buf, sizeof(buf), "B to confirm");
    } else {
      snprintf(buf, sizeof(buf), "%s", val);
    }
    if (sel) {
      c.fillRoundRect(w::MX, y, w::CW, rh - 1, 4, v.confirming ? col::Orange : col::Text);
    } else {
      c.drawFastHLine(w::MX + 6, y + rh - 1, w::CW - 12, col::Line);
    }
    uint8_t fg = sel ? col::Black : col::Text;
    txt::draw(c, w::MX + 8, y + 13, settingLabel(item), sel ? txt::MB : txt::S, fg);
    txt::draw(c, w::W - w::MX - 8, y + 13, buf, sel ? txt::MB : txt::S, sel ? col::Black : col::Muted,
              txt::Right);
  }

  if (v.editing) {
    w::bottomBar(c, "‹ Less", "Done", "More ›", true);
  } else if (v.confirming) {
    w::bottomBar(c, "Cancel", "Confirm", "Cancel", true);
  } else {
    w::bottomBar(c, "▲ Up", "Edit · Hold: Back", "▼ Down", true);
  }
}

void drawPortal(Canvas& c, uint32_t now) {
  (void)now;
  int x = 20, y = 40, cw = w::W - 40, ch = 150;
  c.fillRoundRect(x, y, cw, ch, 10, col::Tile);
  c.drawRoundRect(x, y, cw, ch, 10, col::Yellow);
  w::wifiIcon(c, x + 22, y + 30, col::Yellow, false);
  txt::draw(c, x + 40, y + 27, "WiFi setup", txt::L, col::Text);
  txt::draw(c, x + 14, y + 55, "1. Join the WiFi network", txt::S, col::Muted);
  char ap[48];
  snprintf(ap, sizeof(ap), "%s-setup", g_state.host[0] ? g_state.host : "air-monitor");
  txt::draw(c, x + 30, y + 75, ap, txt::MB, col::Yellow);
  txt::draw(c, x + 14, y + 97, "2. Open http://192.168.4.1", txt::S, col::Muted);
  txt::draw(c, x + 14, y + 115, "3. Pick your network and save", txt::S, col::Muted);
  txt::draw(c, x + cw / 2, y + ch - 10, "Press any button to hide", txt::XS, col::Muted, txt::Center);
}

}  // namespace ui
