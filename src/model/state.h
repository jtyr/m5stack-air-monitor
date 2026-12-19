// Latest readings and device status shared by sensors, network and UI.
#pragma once

#include <math.h>
#include <stdint.h>

enum class SensorId : uint8_t { PMSA003, SCD41, BME688, SHT30, COUNT };

enum class Health : uint8_t {
  Missing,      // not detected at boot
  Ok,           // delivering data
  Error,        // detected, but no recent data
  Warming,      // started, first data not ready yet
  Calibrating,  // delivering data, but not fully calibrated (BSEC)
  Sleeping,     // PM sensor resting in periodic mode
};

struct SensorInfo {
  Health health = Health::Missing;
  uint32_t lastUpdateMs = 0;
};

enum class PmStd : uint8_t { CF1 = 0, ATM = 1 };

struct State {
  // PMSA003: [standard][size] with sizes PM1.0, PM2.5, PM10 in ug/m3
  float pm[2][3] = {{NAN, NAN, NAN}, {NAN, NAN, NAN}};
  // Particle counts per 0.1 L for >0.3, >0.5, >1.0, >2.5, >5.0, >10 um
  float particles[6] = {NAN, NAN, NAN, NAN, NAN, NAN};

  // SCD41 (temperature already includes the user offset)
  float co2 = NAN;
  float tempScd = NAN;
  float humScd = NAN;

  // BME688 + BSEC2
  float tempBme = NAN;
  float humBme = NAN;
  float pressurePa = NAN;
  float iaq = NAN;
  int8_t iaqAccuracy = -1;  // 0..3, -1 = no data
  float eco2 = NAN;
  float voc = NAN;

  // SHT30 (inside the stack, reads high)
  float tempSht = NAN;
  float humSht = NAN;

  SensorInfo sensors[(int)SensorId::COUNT];

  // Network
  bool wifiConnected = false;
  bool portalActive = false;
  bool otaActive = false;
  int8_t rssi = 0;
  char ssid[33] = "";
  char ip[16] = "";
  char host[40] = "";

  // Prometheus
  uint32_t lastScrapeMs = 0;  // 0 = never
  uint32_t scrapeCount = 0;

  // System
  uint32_t heapFree = 0;
  uint32_t heapMinFree = 0;

  SensorInfo& sensor(SensorId id) { return sensors[(int)id]; }
  const SensorInfo& sensor(SensorId id) const { return sensors[(int)id]; }

  // Main temperature: SCD41, then BME688, then SHT30. Main humidity: SHT30
  // (the most accurate one), then BME688, then SCD41.
  float temperature() const;
  float humidity() const;
  SensorId tempSource() const;
  SensorId humSource() const;

  float pressureHpa() const { return isnan(pressurePa) ? NAN : pressurePa / 100.0f; }
  // Pressure reduced to sea level with the altitude from the settings, as in
  // weather reports.
  float seaLevelPressureHpa() const;

  // BSEC IAQ is meaningless until the first calibration step.
  bool iaqReliable() const { return !isnan(iaq) && iaqAccuracy >= 1; }
};

extern State g_state;

const char* sensorName(SensorId id);
const char* healthName(Health h);
