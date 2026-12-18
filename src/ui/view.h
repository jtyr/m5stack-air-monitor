// Screen navigation and button handling. Platform independent, so that the
// simulator can drive it too.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../model/levels.h"
#include "../settings.h"
#include "theme.h"

namespace ui {

enum class Page : uint8_t { Overview, Particulates, GasClimate, Trends, System, Settings };
constexpr int LOOP_PAGES = 5;  // Settings is not part of the loop

enum class Button : uint8_t { A, B, C, HoldB };

// Actions that need the hardware. Unset hooks are skipped.
struct Hooks {
  void (*settingChanged)(SettingItem item) = nullptr;  // apply a new value
  void (*settingsClosed)() = nullptr;                  // persist
  bool (*calibrateCo2)(int16_t& correction) = nullptr;
  void (*startWifiSetup)() = nullptr;
  void (*restart)() = nullptr;
};

struct View {
  Page page = Page::Overview;
  Page returnPage = Page::Overview;  // where Settings goes back to
  bool pmAtm = true;                 // Particulates: atmospheric or CF=1
  Metric trend = Metric::CO2;        // Trends: shown metric
  int8_t sel = 0;                    // Settings: selected row
  int8_t scroll = 0;                 // Settings: first visible row
  bool editing = false;
  bool confirming = false;
  char toast[64] = "";
  uint32_t toastUntil = 0;
  bool portalHidden = false;  // the WiFi setup card was dismissed
};

extern View g_view;
extern Hooks g_hooks;

void handle(Button b, uint32_t now);
void render(Canvas& c, uint32_t now);
void showToast(const char* msg, uint32_t now, uint32_t ms = 3000);
void nextPage();
// Runs a Settings action (also used by the web UI) and describes the result.
void runAction(SettingItem item, uint32_t now, char* msg, size_t len);

}  // namespace ui
