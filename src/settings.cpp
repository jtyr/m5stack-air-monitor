#include "settings.h"

#include <stdio.h>

Settings g_settings;

struct NightWindow {
  uint8_t start, end;
};
static const NightWindow kNight[] = {{0, 0}, {22, 7}, {23, 7}, {21, 6}, {22, 6}, {0, 6}};
static constexpr uint8_t kNightCount = sizeof(kNight) / sizeof(kNight[0]);

static const uint16_t kScreenOff[] = {0, 60, 300, 900, 1800, 3600};
static constexpr uint8_t kScreenOffCount = sizeof(kScreenOff) / sizeof(kScreenOff[0]);

static const uint16_t kCycle[] = {0, 10, 30, 60};
static constexpr uint8_t kCycleCount = sizeof(kCycle) / sizeof(kCycle[0]);

static const uint16_t kAlert[] = {0, 1000, 1200, 1500, 2000};
static constexpr uint8_t kAlertCount = sizeof(kAlert) / sizeof(kAlert[0]);

bool Settings::nightWindow(uint8_t& startHour, uint8_t& endHour) const {
  if (nightDim == 0 || nightDim >= kNightCount) return false;
  startHour = kNight[nightDim].start;
  endHour = kNight[nightDim].end;
  return true;
}

uint16_t Settings::screenOffSeconds() const {
  return screenOff < kScreenOffCount ? kScreenOff[screenOff] : 0;
}

uint16_t Settings::autoCycleSeconds() const {
  return autoCycle < kCycleCount ? kCycle[autoCycle] : 0;
}

uint16_t Settings::co2AlertPpm() const {
  return co2Alert < kAlertCount ? kAlert[co2Alert] : 0;
}

const char* settingLabel(SettingItem item) {
  switch (item) {
    case SettingItem::Brightness: return "Brightness";
    case SettingItem::NightDim: return "Night dimming";
    case SettingItem::ScreenOff: return "Screen off after";
    case SettingItem::AutoCycle: return "Auto-cycle screens";
    case SettingItem::TempOffsetScd: return "SCD41 temp. offset";
    case SettingItem::TempOffsetBme: return "BME688 temp. offset";
    case SettingItem::TempOffsetSht: return "SHT30 temp. offset";
    case SettingItem::Altitude: return "Altitude";
    case SettingItem::Co2Asc: return "CO₂ self-calibration";
    case SettingItem::Co2Calibrate: return "Calibrate CO₂ to 420 ppm";
    case SettingItem::PmMode: return "PM sensor mode";
    case SettingItem::Co2Alert: return "CO₂ alert beep";
    case SettingItem::Metrics: return "Prometheus metrics";
    case SettingItem::WebDashboard: return "Web dashboard";
    case SettingItem::WifiSetup: return "WiFi setup";
    case SettingItem::Restart: return "Restart";
    default: return "?";
  }
}

bool settingIsAction(SettingItem item) {
  return item == SettingItem::Co2Calibrate || item == SettingItem::WifiSetup ||
         item == SettingItem::Restart;
}

static void formatOffset(int8_t tenths, char* buf, size_t len) {
  int t = tenths;
  const char* sign = t < 0 ? "−" : (t > 0 ? "+" : "");
  if (t < 0) t = -t;
  snprintf(buf, len, "%s%d.%d °C", sign, t / 10, t % 10);
}

void settingValue(const Settings& s, SettingItem item, char* buf, size_t len) {
  uint8_t a, b;
  switch (item) {
    case SettingItem::Brightness:
      snprintf(buf, len, "%u %%", s.brightness);
      break;
    case SettingItem::NightDim:
      if (s.nightWindow(a, b)) {
        snprintf(buf, len, "%02u:00–%02u:00", a, b);
      } else {
        snprintf(buf, len, "Off");
      }
      break;
    case SettingItem::ScreenOff:
      if (s.screenOffSeconds()) {
        snprintf(buf, len, "%u min", s.screenOffSeconds() / 60);
      } else {
        snprintf(buf, len, "Never");
      }
      break;
    case SettingItem::AutoCycle:
      if (s.autoCycleSeconds()) {
        snprintf(buf, len, "Every %u s", s.autoCycleSeconds());
      } else {
        snprintf(buf, len, "Off");
      }
      break;
    case SettingItem::TempOffsetScd: formatOffset(s.tempOffsetScd, buf, len); break;
    case SettingItem::TempOffsetBme: formatOffset(s.tempOffsetBme, buf, len); break;
    case SettingItem::TempOffsetSht: formatOffset(s.tempOffsetSht, buf, len); break;
    case SettingItem::Altitude:
      snprintf(buf, len, "%u m", s.altitude);
      break;
    case SettingItem::Co2Asc:
      snprintf(buf, len, "%s", s.co2Asc ? "On" : "Off");
      break;
    case SettingItem::PmMode:
      snprintf(buf, len, "%s", s.pmMode ? "Periodic" : "Continuous");
      break;
    case SettingItem::Metrics:
      snprintf(buf, len, "%s", s.metricsOn ? "On" : "Off");
      break;
    case SettingItem::WebDashboard:
      snprintf(buf, len, "%s", s.webOn ? "On" : "Off");
      break;
    case SettingItem::Co2Alert:
      if (s.co2AlertPpm()) {
        snprintf(buf, len, "> %u ppm", s.co2AlertPpm());
      } else {
        snprintf(buf, len, "Off");
      }
      break;
    default:
      snprintf(buf, len, "›");
      break;
  }
}

template <typename T>
static bool step(T& v, int dir, int lo, int hi, int inc, bool wrap) {
  int n = (int)v + dir * inc;
  if (n < lo) n = wrap ? hi : lo;
  if (n > hi) n = wrap ? lo : hi;
  if (n == (int)v) return false;
  v = (T)n;
  return true;
}

bool settingAdjust(Settings& s, SettingItem item, int dir) {
  switch (item) {
    case SettingItem::Brightness: return step(s.brightness, dir, 10, 100, 10, false);
    case SettingItem::NightDim: return step(s.nightDim, dir, 0, kNightCount - 1, 1, true);
    case SettingItem::ScreenOff: return step(s.screenOff, dir, 0, kScreenOffCount - 1, 1, true);
    case SettingItem::AutoCycle: return step(s.autoCycle, dir, 0, kCycleCount - 1, 1, true);
    case SettingItem::TempOffsetScd: return step(s.tempOffsetScd, dir, -50, 50, 1, false);
    case SettingItem::TempOffsetBme: return step(s.tempOffsetBme, dir, -50, 50, 1, false);
    case SettingItem::TempOffsetSht: return step(s.tempOffsetSht, dir, -50, 50, 1, false);
    case SettingItem::Altitude: return step(s.altitude, dir, 0, 3000, 10, false);
    case SettingItem::Co2Asc: s.co2Asc = !s.co2Asc; return true;
    case SettingItem::PmMode: s.pmMode = !s.pmMode; return true;
    case SettingItem::Metrics: s.metricsOn = !s.metricsOn; return true;
    case SettingItem::WebDashboard: s.webOn = !s.webOn; return true;
    case SettingItem::Co2Alert: return step(s.co2Alert, dir, 0, kAlertCount - 1, 1, true);
    default: return false;
  }
}
