// User settings. Values are persisted in NVS by settings_store.cpp.
#pragma once

#include <stddef.h>
#include <stdint.h>

struct Settings {
  uint8_t brightness = 60;       // percent, 10..100
  uint8_t nightDim = 1;          // index into the night windows, 0 = off
  uint8_t screenOff = 2;         // index into the screen timeouts, 0 = never
  uint8_t autoCycle = 0;         // index into the auto-cycle periods, 0 = off
  // Tenths of °C added to each sensor's temperature, -50..50. They correct
  // the heat of the device; the humidity is corrected with them.
  int8_t tempOffsetScd = 0;
  int8_t tempOffsetBme = 0;
  int8_t tempOffsetSht = 0;
  uint16_t altitude = 0;         // metres above sea level, for the sea-level pressure
  bool co2Asc = true;            // SCD41 automatic self-calibration
  uint8_t pmMode = 0;            // 0 = continuous, 1 = periodic
  uint8_t co2Alert = 0;          // index into the alert thresholds, 0 = off
  bool metricsOn = true;         // Prometheus endpoint on /metrics
  bool webOn = true;             // web dashboard and its API

  // Night window in hours, or false when night dimming is off.
  bool nightWindow(uint8_t& startHour, uint8_t& endHour) const;
  // Seconds without a button press before the screen turns off, 0 = never.
  uint16_t screenOffSeconds() const;
  // Seconds between screens, 0 = off.
  uint16_t autoCycleSeconds() const;
  // ppm, 0 = off.
  uint16_t co2AlertPpm() const;
};

extern Settings g_settings;

// Items of the Settings screen.
enum class SettingItem : uint8_t {
  Brightness,
  NightDim,
  ScreenOff,
  AutoCycle,
  TempOffsetScd,
  TempOffsetBme,
  TempOffsetSht,
  Altitude,
  Co2Asc,
  Co2Calibrate,
  PmMode,
  Co2Alert,
  Metrics,
  WebDashboard,
  WifiSetup,
  Restart,
  COUNT
};

constexpr int SETTING_COUNT = (int)SettingItem::COUNT;

const char* settingLabel(SettingItem item);
// Writes the current value as text ("60 %"); empty for actions.
void settingValue(const Settings& s, SettingItem item, char* buf, size_t len);
// True for items that run an action instead of holding a value.
bool settingIsAction(SettingItem item);
// Moves a value one step (dir = -1 or +1). Returns true if it changed.
bool settingAdjust(Settings& s, SettingItem item, int dir);

// Offset in tenths of °C as °C.
inline float tenthsToC(int8_t tenths) { return tenths / 10.0f; }

// Persistence (implemented for the device only).
void settingsLoad(Settings& s);
void settingsSave(const Settings& s);
