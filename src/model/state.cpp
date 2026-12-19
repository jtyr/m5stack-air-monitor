#include "state.h"

#include "../settings.h"

State g_state;

float State::seaLevelPressureHpa() const {
  // International barometric formula.
  return pressureHpa() / powf(1.0f - g_settings.altitude / 44330.0f, 5.255f);
}

SensorId State::tempSource() const {
  if (!isnan(tempScd)) return SensorId::SCD41;
  if (!isnan(tempBme)) return SensorId::BME688;
  return SensorId::SHT30;
}

SensorId State::humSource() const {
  if (!isnan(humSht)) return SensorId::SHT30;
  if (!isnan(humBme)) return SensorId::BME688;
  return SensorId::SCD41;
}

float State::temperature() const {
  switch (tempSource()) {
    case SensorId::SCD41: return tempScd;
    case SensorId::BME688: return tempBme;
    default: return tempSht;
  }
}

float State::humidity() const {
  switch (humSource()) {
    case SensorId::SCD41: return humScd;
    case SensorId::BME688: return humBme;
    default: return humSht;
  }
}

const char* sensorName(SensorId id) {
  switch (id) {
    case SensorId::PMSA003: return "PMSA003";
    case SensorId::SCD41: return "SCD41";
    case SensorId::BME688: return "BME688";
    case SensorId::SHT30: return "SHT30";
    default: return "?";
  }
}

const char* healthName(Health h) {
  switch (h) {
    case Health::Missing: return "not found";
    case Health::Ok: return "OK";
    case Health::Error: return "no data";
    case Health::Warming: return "warming up";
    case Health::Calibrating: return "calibrating";
    case Health::Sleeping: return "sleeping";
    default: return "?";
  }
}
