#include "view.h"

#include <stdio.h>
#include <string.h>

#include "../model/state.h"
#include "screens.h"

namespace ui {

View g_view;
Hooks g_hooks;

static constexpr int SETTINGS_VISIBLE = 10;

void showToast(const char* msg, uint32_t now, uint32_t ms) {
  snprintf(g_view.toast, sizeof(g_view.toast), "%s", msg);
  g_view.toastUntil = now + ms;
  if (g_view.toastUntil == 0) g_view.toastUntil = 1;
}

void nextPage() {
  View& v = g_view;
  if (v.page == Page::Settings) return;
  v.page = (Page)(((int)v.page + 1) % LOOP_PAGES);
}

static void prevPage() {
  View& v = g_view;
  v.page = (Page)(((int)v.page + LOOP_PAGES - 1) % LOOP_PAGES);
}

static void openSettings() {
  View& v = g_view;
  v.returnPage = v.page;
  v.page = Page::Settings;
  v.editing = v.confirming = false;
}

static void closeSettings() {
  View& v = g_view;
  v.page = v.returnPage;
  v.editing = v.confirming = false;
  if (g_hooks.settingsClosed) g_hooks.settingsClosed();
}

void runAction(SettingItem item, uint32_t now, char* msg, size_t len) {
  snprintf(msg, len, "%s", "");
  switch (item) {
    case SettingItem::Co2Calibrate: {
      int16_t corr = 0;
      if (g_hooks.calibrateCo2 && g_hooks.calibrateCo2(corr)) {
        snprintf(msg, len, "CO₂ calibrated (%+d ppm)", corr);
      } else {
        snprintf(msg, len, "CO₂ calibration failed");
      }
      showToast(msg, now, 4000);
      break;
    }
    case SettingItem::WifiSetup:
      snprintf(msg, len, "WiFi setup started");
      g_view.portalHidden = false;
      if (g_view.page == Page::Settings) closeSettings();
      if (g_hooks.startWifiSetup) g_hooks.startWifiSetup();
      break;
    case SettingItem::Restart:
      snprintf(msg, len, "Restarting…");
      showToast(msg, now);
      if (g_hooks.restart) g_hooks.restart();
      break;
    default:
      break;
  }
}

static void handleSettings(Button b, uint32_t now) {
  View& v = g_view;
  SettingItem item = (SettingItem)v.sel;

  if (b == Button::HoldB) {
    closeSettings();
    return;
  }

  if (v.confirming) {
    v.confirming = false;
    if (b == Button::B) {
      char msg[64];
      runAction(item, now, msg, sizeof(msg));
    }
    return;
  }

  if (v.editing) {
    if (b == Button::A || b == Button::C) {
      if (settingAdjust(g_settings, item, b == Button::A ? -1 : 1) && g_hooks.settingChanged) {
        g_hooks.settingChanged(item);
      }
    } else {
      v.editing = false;
    }
    return;
  }

  switch (b) {
    case Button::A:
      v.sel = (v.sel + SETTING_COUNT - 1) % SETTING_COUNT;
      break;
    case Button::C:
      v.sel = (v.sel + 1) % SETTING_COUNT;
      break;
    case Button::B:
      if (settingIsAction(item)) {
        v.confirming = true;
      } else {
        v.editing = true;
      }
      break;
    default:
      break;
  }
  if (v.sel < v.scroll) v.scroll = v.sel;
  if (v.sel >= v.scroll + SETTINGS_VISIBLE) v.scroll = v.sel - SETTINGS_VISIBLE + 1;
}

void handle(Button b, uint32_t now) {
  View& v = g_view;
  v.toastUntil = 0;

  // The WiFi setup card takes the first press.
  if (g_state.portalActive && !v.portalHidden && v.page != Page::Settings) {
    v.portalHidden = true;
    return;
  }

  if (v.page == Page::Settings) {
    handleSettings(b, now);
    return;
  }

  switch (b) {
    case Button::A:
      prevPage();
      break;
    case Button::C:
      nextPage();
      break;
    case Button::HoldB:
      openSettings();
      break;
    case Button::B:
      if (v.page == Page::Particulates) {
        v.pmAtm = !v.pmAtm;
      } else if (v.page == Page::Trends) {
        v.trend = (Metric)(((int)v.trend + 1) % METRIC_COUNT);
      }
      break;
  }
}

void render(Canvas& c, uint32_t now) {
  c.fillScreen(col::Black);
  switch (g_view.page) {
    case Page::Overview: drawOverview(c, now); break;
    case Page::Particulates: drawParticulates(c, now); break;
    case Page::GasClimate: drawGasClimate(c, now); break;
    case Page::Trends: drawTrends(c, now); break;
    case Page::System: drawSystem(c, now); break;
    case Page::Settings: drawSettings(c, now); break;
  }
  if (g_state.portalActive && !g_view.portalHidden && g_view.page != Page::Settings) {
    drawPortal(c, now);
  }
  if (g_view.toastUntil && (int32_t)(g_view.toastUntil - now) > 0) {
    w::toast(c, g_view.toast);
  }
}

}  // namespace ui
